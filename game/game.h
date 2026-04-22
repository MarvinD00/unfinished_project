#pragma once
#include <SDL3/SDL.h>
#include "Math.h"
#include "physics.h"

constexpr int LOGICAL_W = MAP_W * TILE_SIZE;
constexpr int LOGICAL_H = MAP_H * TILE_SIZE;

#include "camera/Camera.h"
#include "camera/CameraEventQueue.h"
#include "renderer/Renderer.h"
#include "entities/Player.h"
#include "entities/Enemy.h"
#include "entities/EntityManager.h"

typedef struct {
    SDL_Window   *window;
    SDL_Renderer *renderer;
    Renderer      ren;

    EntityManager entities;
    Player*       player       = nullptr;  // owned by entities
    Vec2          player_target = {};      // Kamera-Anker (Spielermitte)

    Camera           cam;
    CameraEventQueue cam_queue;

    bool   keys[SDL_SCANCODE_COUNT];
    Uint64 last_tick;

    float fps         = 0.0f;
    int   frame_count = 0;
    float fps_timer   = 0.0f;

    bool stress_test  = false;
} Game;

SDL_AppResult game_init        (Game *g);
void          game_update      (Game *g);
void          game_render      (Game *g);
SDL_AppResult game_handle_event(Game *g, SDL_Event *e);
void          game_destroy     (Game *g);
