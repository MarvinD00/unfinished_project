#include "game.h"

// ─── Kamera-Demopunkte (Weltkoordinaten) ─────────────────────────────────────
static const Vec2 POI_CENTER    = { MAP_W * TILE_SIZE / 2.0f, MAP_H * TILE_SIZE / 2.0f };
static const Vec2 POI_TOPLEFT   = { TILE_SIZE * 2.0f,         TILE_SIZE * 2.0f         };
static const Vec2 POI_BOTRIGHT  = { MAP_W * TILE_SIZE - 96.0f, MAP_H * TILE_SIZE - 64.0f };

// ─── game_init ────────────────────────────────────────────────────────────────
SDL_AppResult game_init(Game *g) {
    if (!SDL_CreateWindowAndRenderer("TopDown", LOGICAL_W, LOGICAL_H, 0,
                                     &g->window, &g->renderer))
        return SDL_APP_FAILURE;

    SDL_SetRenderLogicalPresentation(g->renderer, LOGICAL_W, LOGICAL_H,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    g->ren.init(g->renderer);
    g->assets.init(g->renderer);

    // ── Assets laden ─────────────────────────────────────────────────────────
    const char* base = SDL_GetBasePath();
    std::string resPath = base ? std::string(base) + "res\\" : "res\\";
    SDL_Log("Asset path: %s", resPath.c_str());

    SDL_Texture* groundTex   = g->assets.load(resPath + "Ground.png");
    SDL_Texture* vamp1Walk   = g->assets.load(resPath + "Vampire1_Walk.png");
    SDL_Texture* vamp1Idle   = g->assets.load(resPath + "Vampire1_Idle.png");
    SDL_Texture* vamp2Walk   = g->assets.load(resPath + "Vampire2_Walk.png");
    SDL_Texture* vamp2Idle   = g->assets.load(resPath + "Vampire2_Idle.png");

    SDL_Log("groundTex=%p  vamp1Walk=%p  vamp1Idle=%p",
            (void*)groundTex, (void*)vamp1Walk, (void*)vamp1Idle);

    // ── Tileset: Ground.png, 16x16 Tiles ────────────────────────────────────────
    // Tileset-Tile-IDs (aus Ground.png, 45 cols x 35 rows, je 16x16 px):
    // Boden: ID 33  (row=0, col=33) rgb≈(197,135,104) – hellbraun/sand
    // Wand:  ID 455 (row=10, col=5) rgb≈(117,47,43)   – dunkelrot/stein
    static constexpr int TILE_FLOOR = 33;
    static constexpr int TILE_WALL  = 455;

    if (groundTex) {
        g->tileset.init(groundTex, 16, 16);
        g->tileset.markSolid(TILE_WALL);
    }

    // ── Tilemap befüllen ────────────────────────────────────────────────────────
    g->tilemap.create(MAP_W, MAP_H, TILE_SIZE);
    g->tilemap.setTileset(&g->tileset);
    for (int ty = 0; ty < MAP_H; ty++) {
        for (int tx = 0; tx < MAP_W; tx++) {
            g->tilemap.setTile(tx, ty, TILE_MAP[ty][tx] == 1 ? TILE_WALL : TILE_FLOOR);
        }
    }

    // ── Player erstellen ────────────────────────────────────────────────────────
    Player* player = new Player();
    player->position = Vec2(TILE_SIZE * 2.0f, TILE_SIZE * 2.0f);
    player->size     = Vec2(22.0f, 22.0f);
    player->hp       = 5;
    player->setKeys(g->keys);
    player->setMap(&g->tilemap);
    player->initSprites(vamp1Walk, vamp1Idle);
    g->player = player;
    g->entities.add(player);

    // ── Ein paar Enemies spawnen ───────────────────────────────────────────
    auto spawn_enemy = [&](float wx, float wy) {
        Enemy* e = new Enemy();
        e->position = Vec2(wx, wy);
        e->size     = Vec2(20.0f, 20.0f);
        e->hp       = 3;
        e->setTarget(player);
        e->initSprites(vamp2Walk, vamp2Idle);
        g->entities.add(e);
    };
    spawn_enemy(MAP_W * TILE_SIZE * 0.5f,  MAP_H * TILE_SIZE * 0.5f);
    spawn_enemy(MAP_W * TILE_SIZE * 0.75f, MAP_H * TILE_SIZE * 0.3f);
    spawn_enemy(MAP_W * TILE_SIZE * 0.2f,  MAP_H * TILE_SIZE * 0.7f);

    // ── Kamera auf Spieler starten ─────────────────────────────────────────
    g->player_target = Vec2(
        player->position.x + player->size.x / 2.0f,
        player->position.y + player->size.y / 2.0f
    );
    g->cam.setPosition(g->player_target);
    g->cam.setFollowTarget(&g->player_target);

    g->last_tick = SDL_GetTicks();
    return SDL_APP_CONTINUE;
}

// ─── game_update ──────────────────────────────────────────────────────────────
void game_update(Game *g) {
    Uint64 now = SDL_GetTicks();
    float dt = (now - g->last_tick) / 1000.0f;
    g->last_tick = now;
    if (dt > 0.05f) dt = 0.05f;

    // Entities updaten (Player + Enemies)
    g->entities.update(dt);

    // Kamera-Anker auf Spielermitte
    if (g->player && g->player->alive) {
        g->player_target = Vec2(
            g->player->position.x + g->player->size.x / 2.0f,
            g->player->position.y + g->player->size.y / 2.0f
        );
    }

    // FPS
    g->frame_count++;
    g->fps_timer += dt;
    if (g->fps_timer >= 0.5f) {
        g->fps        = g->frame_count / g->fps_timer;
        g->frame_count = 0;
        g->fps_timer   = 0.0f;
    }

    // Events abarbeiten und Kamera updaten
    g->cam_queue.dispatch(g->cam);
    g->cam.update(dt);
}

void game_render(Game *g) {
    Vec2  camPos = g->cam.getPosition();
    float zoom   = g->cam.getZoom();

    ViewContext vc;
    vc.offset   = camPos;
    vc.zoom     = zoom;
    vc.screenCX = LOGICAL_W / 2.0f;
    vc.screenCY = LOGICAL_H / 2.0f;
    g->ren.setView(vc);
    g->ren.beginFrame();

    // Tilemap
    g->tilemap.render(g->ren);

    // POIs
    auto submit_poi = [&](const Vec2& p, Uint8 r, Uint8 gr, Uint8 b) {
        g->ren.submit({
            .type     = RenderType::Rect,
            .position = { p.x - 8, p.y - 8 },
            .size     = { 16.0f, 16.0f },
            .layer    = 1,
            .color    = { r, gr, b, 180 }
        });
    };
    submit_poi(POI_CENTER,   255, 220,  60);
    submit_poi(POI_TOPLEFT,   60, 180, 255);
    submit_poi(POI_BOTRIGHT, 255,  80,  80);

    // Entities rendern (Player + Enemies)
    g->entities.render(g->ren);

    g->ren.setHUD(g->fps, (int)g->entities.count());
    g->ren.endFrame();
}


// ─── game_handle_event ────────────────────────────────────────────────────────
SDL_AppResult game_handle_event(Game *g, SDL_Event *e) {
    switch (e->type) {
        case SDL_EVENT_QUIT:
            return SDL_APP_SUCCESS;
        case SDL_EVENT_KEY_DOWN:
            if (e->key.scancode == SDL_SCANCODE_ESCAPE) return SDL_APP_SUCCESS;
            if (e->key.scancode < SDL_SCANCODE_COUNT)
                g->keys[e->key.scancode] = true;

            // ── Kamera-Demo-Shortcuts ──────────────────────────────────────
            // 0 → Stress-Test ein/aus
            if (e->key.scancode == SDL_SCANCODE_0) {
                g->stress_test = !g->stress_test;
            }
            // 1 → EaseInOut zur Kartenmitte (2s), danach Idle
            if (e->key.scancode == SDL_SCANCODE_1) {
                g->cam.setFollowTarget(nullptr);
                g->cam_queue.push({ POI_CENTER,   2.0f, EasingType::EaseInOut, true });
            }
            // 2 → EaseOut oben-links (1s), danach Idle
            if (e->key.scancode == SDL_SCANCODE_2) {
                g->cam.setFollowTarget(nullptr);
                g->cam_queue.push({ POI_TOPLEFT,  1.0f, EasingType::EaseOut,   true });
            }
            // 3 → EaseIn unten-rechts (1.5s), danach Idle
            if (e->key.scancode == SDL_SCANCODE_3) {
                g->cam.setFollowTarget(nullptr);
                g->cam_queue.push({ POI_BOTRIGHT, 1.5f, EasingType::EaseIn,    true });
            }
            // 4 → starker Shake (15.0f), langsam (1.2s), grobe Körnung (8.0f) Erdbeben
            if (e->key.scancode == SDL_SCANCODE_4) {
                g->cam_queue.push(CameraShakeEvent{ 15.0f, 1.2f, 8.0f  });
            }
            // 5 → mittlerer Shake (10.0f), schnell (0.4s), feine Körnung (25.0f) Explosion
            if (e->key.scancode == SDL_SCANCODE_5) {
                g->cam_queue.push(CameraShakeEvent{ 10.0f, 0.4f, 25.0f });
            }
            // 6 → schwacher Shake (3.0f), lang (2.0f), sehr feine Körnung (40.0f) Motorvibrieren
            if (e->key.scancode == SDL_SCANCODE_6) {
                g->cam_queue.push(CameraShakeEvent{  3.0f, 2.0f, 40.0f });
            }
            // 7 → Zoom rein (2x, EaseInOut)
            if (e->key.scancode == SDL_SCANCODE_7) {
                g->cam_queue.push(CameraZoomEvent{ 2.0f, 0.8f, EasingType::EaseInOut });
            }
            // 8 → Zoom raus (0.5x, EaseOut)
            if (e->key.scancode == SDL_SCANCODE_8) {
                g->cam_queue.push(CameraZoomEvent{ 0.5f, 0.8f, EasingType::EaseOut });
            }
            // 9 → Zoom zurück auf normal (1x, EaseInOut)
            if (e->key.scancode == SDL_SCANCODE_9) {
                g->cam_queue.push(CameraZoomEvent{ 1.0f, 0.5f, EasingType::EaseInOut });
            }
            // F → sofort zurück zum Spieler folgen (Linear, kurz)
            if (e->key.scancode == SDL_SCANCODE_F) {
                g->cam_queue.push({ g->player_target, 0.4f, EasingType::Linear, true });
                g->cam.setFollowTarget(&g->player_target);
            }
            break;
        case SDL_EVENT_KEY_UP:
            if (e->key.scancode < SDL_SCANCODE_COUNT)
                g->keys[e->key.scancode] = false;
            break;
    }
    return SDL_APP_CONTINUE;
}

// ─── game_destroy ─────────────────────────────────────────────────────────────
void game_destroy(Game *g) {
    g->entities.clear();
    g->assets.shutdown();
    g->ren.shutdown();
    if (g->renderer) SDL_DestroyRenderer(g->renderer);
    if (g->window)   SDL_DestroyWindow(g->window);
}
