#pragma once
#include <SDL3/SDL.h>

#define TILE_SIZE  32
#define MAP_W      30
#define MAP_H      20

extern const int TILE_MAP[MAP_H][MAP_W];

typedef struct {
    float x, y;    // world position (pixels)
    float vx, vy;  // velocity
    float speed;   // pixels/second
    float w, h;    // hitbox size
} PhysicsBody;

bool tile_solid(int tx, int ty);
void move_and_slide(PhysicsBody *p, float dx, float dy);
