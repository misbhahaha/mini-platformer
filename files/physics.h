#ifndef PHYSICS_H
#define PHYSICS_H

#define TILE 40
#define ROWS 12

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { float x, y, w, h, vx, vy; int onGround; } Body;

void body_update(Body *b, const char *const map[ROWS], float dt);

#ifdef __cplusplus
}
#endif
#endif
