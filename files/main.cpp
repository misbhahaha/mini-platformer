#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
#include "raylib.h"
#include "physics.h"

// # ground   o coin   ^ spike   G goal
const std::vector<std::string> LEVELS[] = {{
    "........................................................................................................................",
    "........................................................................................................................",
    "........................................................................................................................",
    "........................................................................................................................",
    "........................................................................................................................",
    "...................ooo.....................................oo...........................................................",
    "..................#####...................................####..........................................................",
    "......ooo....................ooo..............ooo....oo............ooo...................................o...ooo........",
    ".....#####...###............#####...................####...................................ooo....ooo........###........",
    "...........^.........^...................................................^...............................^...........G..",
    "##############...#########...#################...##################...###############..####...####...###################",
    "##############...#########...#################...##################...###############..####...####...###################",
}, {
    "........................................................................................................................",
    "........................................................................................................................",
    "........................................................................................................................",
    "........................................................................................................................",
    "........................................................................................................................",
    "...........................................................ooo.....................................oo...................",
    "..........................................................#####...................................####..................",
    ".........................o...ooo..............ooo....................ooo..............ooo....oo............ooo..........",
    "...........ooo....ooo........###.............#####...###............#####...................####........................",
    ".........................^.........................^.........^...................................................^...G..",
    "#####..####...####...#################################...#########...#################...##################...##########",
    "#####..####...####...#################################...#########...#################...##################...##########",
}};
const std::vector<int> ENEMY_COLS[] = {{34, 57, 77, 112}, {33, 63, 74, 97, 110}};
const int LEVEL_COUNT = 2;

// A short beep that slides from one pitch to another, so no sound files are needed
Sound makeTone(float from, float to, float seconds) {
    const int rate = 22050;
    std::vector<short> data(int(rate * seconds));
    float phase = 0;
    for (size_t i = 0; i < data.size(); i++) {
        float t = float(i) / data.size();
        phase += (from + (to - from) * t) / rate;
        data[i] = short((fmodf(phase, 1.0f) < 0.5f ? 5000 : -5000) * (1 - t));
    }
    Wave wave = {(unsigned int)data.size(), rate, 16, 1, data.data()};
    return LoadSoundFromWave(wave);
}

struct Game {
    std::vector<std::string> map;
    std::vector<Body> enemies;
    Body player{};
    Sound jump = makeTone(300, 700, 0.15f), coin = makeTone(900, 1500, 0.1f),
          stomp = makeTone(400, 100, 0.15f), hurt = makeTone(250, 60, 0.4f),
          goal = makeTone(400, 1200, 0.5f);
    int level = 0, score = 0, lives = 3, facing = 1;
    float coyote = 0, spawnX = 60, banner = 0;
    bool won = false, over = false, started = false, paused = false;
    int best = 0;  // saved in highscore.txt

    Game() { std::ifstream("highscore.txt") >> best; restart(); }

    void saveBest() {
        if (score > best) { best = score; std::ofstream("highscore.txt") << best; }
    }

    void respawn() {
        player = {spawnX, 360, 28, 32, 0, 0, 0};
        coyote = 0;
        enemies.clear();
        float speed = level == 0 ? -70.0f : -95.0f;
        for (int c : ENEMY_COLS[level]) enemies.push_back({float(c * TILE), 370, 30, 30, speed, 0, 0});
    }
    void loadLevel(int n) { level = n; map = LEVELS[n]; spawnX = 60; banner = 2; respawn(); }
    void restart() { score = 0; lives = 3; won = over = paused = false; loadLevel(0); }

    void update(float dt) {
        if (!started) { started = IsKeyPressed(KEY_ENTER); return; }
        if (IsKeyPressed(KEY_R)) { saveBest(); restart(); }
        if (won || over) return;
        if (IsKeyPressed(KEY_P)) paused = !paused;
        if (paused) return;
        banner -= dt;

        int dir = (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D))
                - (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A));
        if (dir) facing = dir;
        player.vx = dir * 240.0f;

        coyote = player.onGround ? 0.1f : coyote - dt;
        if (IsKeyPressed(KEY_SPACE) && coyote > 0) { player.vy = -620; coyote = 0; PlaySound(jump); }

        const char *rows[ROWS];
        for (int i = 0; i < ROWS; i++) rows[i] = map[i].c_str();
        body_update(&player, rows, dt);

        // A checkpoint every 40 tiles
        float next = spawnX + 40 * TILE;
        if (player.onGround && player.x >= next && next < map[0].size() * TILE) spawnX = next;

        bool dead = player.y > ROWS * TILE, finished = false;
        Rectangle me = {player.x, player.y, player.w, player.h};

        for (size_t i = 0; i < enemies.size();) {
            Body &e = enemies[i];
            body_update(&e, rows, dt);
            int ahead = int((e.vx < 0 ? e.x - 1 : e.x + e.w + 1) / TILE);
            bool blocked = ahead < 0 || ahead >= (int)map[0].size() || map[9][ahead] == '#'
                        || map[9][ahead] == '^' || map[10][ahead] != '#';
            if (e.onGround && blocked) e.vx = -e.vx;
            if (CheckCollisionRecs(me, {e.x, e.y, e.w, e.h})) {
                if (player.vy > 0 && player.y + player.h - e.y < 20) {
                    player.vy = -400;
                    PlaySound(stomp);
                    enemies.erase(enemies.begin() + i);
                    continue;
                }
                dead = true;
            }
            i++;
        }

        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < (int)map[r].size(); c++) {
                Rectangle t = {float(c * TILE), float(r * TILE), TILE, TILE};
                if (map[r][c] == '^') t = {t.x + 8, t.y + 20, 24, 20};
                if (!CheckCollisionRecs(me, t)) continue;
                if (map[r][c] == 'o') { map[r][c] = '.'; score++; PlaySound(coin); }
                if (map[r][c] == '^') dead = true;
                if (map[r][c] == 'G') finished = true;
            }

        if (dead) {
            PlaySound(hurt);
            if (--lives <= 0) over = true;
            else respawn();
        } else if (finished) {
            PlaySound(goal);
            if (level + 1 < LEVEL_COUNT) loadLevel(level + 1);
            else won = true;
        }
        if (won || over) saveBest();
    }

    void drawHero() const {
        int x = (int)player.x, y = (int)player.y;
        int step = player.onGround && player.vx != 0 ? int(sinf(GetTime() * 18) * 5) : 0;
        if (!player.onGround) step = 4;
        DrawRectangle(x + 5 + step, y + 24, 7, 8, DARKBLUE);        // legs
        DrawRectangle(x + 16 - step, y + 24, 7, 8, DARKBLUE);
        DrawRectangle(x + 4, y + 14, 20, 12, RED);                  // shirt
        DrawCircle(x + 14, y + 9, 10, BEIGE);                       // head
        DrawRectangle(x + 4, y - 2, 20, 6, MAROON);                 // cap
        DrawRectangle(x + 14 + facing * 8 - 4, y + 2, 8, 3, MAROON);
        DrawCircle(x + 14 + facing * 4, y + 8, 2, BLACK);           // eye
    }

    void draw() const {
        Camera2D cam{};
        float maxX = float(map[0].size() * TILE - GetScreenWidth());
        cam.target = {std::clamp(player.x - GetScreenWidth() / 2.0f, 0.0f, maxX), 0};
        cam.zoom = 1;

        ClearBackground(level == 0 ? SKYBLUE : Color{255, 190, 140, 255});
        for (int i = 0; i < 5; i++) {  // drifting clouds
            float x = fmodf(i * 230 - cam.target.x * 0.3f + 100000, 1100) - 150;
            DrawEllipse((int)x, 70 + (i % 3) * 35, 55, 20, Fade(WHITE, 0.8f));
        }

        BeginMode2D(cam);
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < (int)map[r].size(); c++) {
                int x = c * TILE, y = r * TILE;
                switch (map[r][c]) {
                    case '#':
                        DrawRectangle(x, y, TILE, TILE, BROWN);
                        if (r == 0 || map[r - 1][c] != '#') DrawRectangle(x, y, TILE, 10, LIME);
                        DrawRectangle(x + 10, y + 20, 5, 5, DARKBROWN);
                        break;
                    case 'o':
                        DrawEllipse(x + 20, y + 20, 3 + 8 * fabsf(sinf(GetTime() * 4 + c)), 11, GOLD);
                        break;
                    case '^': DrawTriangle({x + 20.f, y + 12.f}, {x + 4.f, y + 40.f},
                                           {x + 36.f, y + 40.f}, DARKGRAY); break;
                    case 'G':
                        DrawRectangle(x + 16, y, 4, TILE, BLACK);
                        DrawTriangle({x + 20.f, y + 2.f}, {x + 20.f, y + 20.f},
                                     {x + 38.f, y + 11.f}, PURPLE);
                        break;
                }
            }
        for (const Body &e : enemies) {
            int x = (int)e.x, y = (int)e.y, step = int(sinf(GetTime() * 10) * 3);
            DrawEllipse(x + 15, y + 15, 15, 13, DARKPURPLE);
            DrawCircle(x + 9, y + 12, 4, WHITE);
            DrawCircle(x + 21, y + 12, 4, WHITE);
            DrawCircle(x + 9, y + 13, 2, BLACK);
            DrawCircle(x + 21, y + 13, 2, BLACK);
            DrawEllipse(x + 8 + step, y + 27, 6, 3, BLACK);
            DrawEllipse(x + 22 - step, y + 27, 6, 3, BLACK);
        }
        drawHero();
        EndMode2D();

        DrawText(TextFormat("Level %d   Coins %d   Lives %d", level + 1, score, lives), 16, 16, 22, BLACK);
        DrawText(TextFormat("Best %d", best), 680, 16, 22, BLACK);
        if (banner > 0 && !over) DrawText(TextFormat("LEVEL %d", level + 1), 330, 160, 36, BLACK);
        if (!started || paused) {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.75f));
            DrawText(started ? "PAUSED" : "MINI PLATFORMER", started ? 310 : 215, 140, 40, WHITE);
            DrawText(started ? "Press P to resume" : "Press ENTER to start", 285, 225, 22, GOLD);
            DrawText("Move: A/D or arrows   Jump: Space   Pause: P", 165, 300, 20, WHITE);
        }
        if (won || over) {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.7f));
            DrawText(won ? "YOU WIN!" : "GAME OVER", 280, 170, 46, WHITE);
            DrawText(TextFormat("Coins: %d   Press R to play again", score), 210, 250, 22, WHITE);
        }
    }
};

int main() {
    InitWindow(800, ROWS * TILE, "Mini Platformer");
    InitAudioDevice();
    SetTargetFPS(60);
    Game game;
    while (!WindowShouldClose()) {
        game.update(std::min(GetFrameTime(), 1.0f / 30));
        BeginDrawing();
        game.draw();
        EndDrawing();
    }
    CloseAudioDevice();
    CloseWindow();
}
