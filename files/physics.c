#include <math.h>
#include <string.h>
#include "physics.h"

#define GRAVITY 1600.0f
#define MAX_FALL 900.0f

static int solid(const char *const map[ROWS], int col, int row) {
    if (col < 0 || col >= (int)strlen(map[0])) return 1;  /* side walls */
    if (row < 0 || row >= ROWS) return 0;
    return map[row][col] == '#';
}

/* Returns 1 and reports the tile if the body overlaps a solid one */
static int hit(const Body *b, const char *const map[ROWS], int *col, int *row) {
    for (int r = (int)floorf(b->y / TILE); r <= (int)floorf((b->y + b->h - 0.01f) / TILE); r++)
        for (int c = (int)floorf(b->x / TILE); c <= (int)floorf((b->x + b->w - 0.01f) / TILE); c++)
            if (solid(map, c, r)) { *col = c; *row = r; return 1; }
    return 0;
}

void body_update(Body *b, const char *const map[ROWS], float dt) {
    int c, r;

    /* Move one axis at a time so collisions are easy to resolve */
    b->x += b->vx * dt;
    if (hit(b, map, &c, &r))
        b->x = b->vx > 0 ? c * TILE - b->w : (c + 1) * TILE;

    b->vy += GRAVITY * dt;
    if (b->vy > MAX_FALL) b->vy = MAX_FALL;
    b->y += b->vy * dt;
    b->onGround = 0;
    if (hit(b, map, &c, &r)) {
        if (b->vy > 0) { b->y = r * TILE - b->h; b->onGround = 1; }
        else b->y = (r + 1) * TILE;
        b->vy = 0;
    }
}
