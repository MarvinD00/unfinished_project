#pragma once

#include <SDL3/SDL.h>
#include "Entity.h"
#include "../renderer/Animator.h"
#include "../world/Tilemap.h"

class Player : public Entity {
public:
    void update(float dt) override;
    void render(Renderer& renderer) override;
    void onDeath() override;

    bool takeDamage(int amount);

    void setKeys(const bool* k)   { keys = k; }
    void setMap(const Tilemap* m) { map  = m; }

    void initSprites(SDL_Texture* walkTex, SDL_Texture* idleTex);

private:
    const bool*    keys     = nullptr;
    const Tilemap* map      = nullptr;

    float     speed         = 150.0f;
    int       maxHp         = 5;
    float     iFrames       = 0.0f;
    float     iFramesDur    = 0.8f;

    Direction facing        = Direction::Down;

    Animator  walkAnim;
    Animator  idleAnim;
    bool      isMoving      = false;

    SDL_Texture* walkTex    = nullptr;
    SDL_Texture* idleTex    = nullptr;
};