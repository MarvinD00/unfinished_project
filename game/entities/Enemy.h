#pragma once

#include "Entity.h"
#include "Player.h"
#include "../renderer/Animator.h"

class Enemy : public Entity {
public:
    void update(float dt) override;
    void render(Renderer& renderer) override;
    void onDeath() override;

    void setTarget(Player* player);
    bool takeDamage(int amount);

    void initSprites(SDL_Texture* walkTex, SDL_Texture* idleTex);

private:
    Player* target         = nullptr;
    float   damage         = 1.0f;
    float   speed          = 80.0f;
    float   aggroRange     = 200.0f;
    float   attackRange    =  24.0f;
    float   attackCooldown =  0.0f;
    float   attackRate     =  1.5f;

    Direction facing       = Direction::Down;
    bool      isMoving     = false;

    Animator  walkAnim;
    Animator  idleAnim;
    SDL_Texture* walkTex   = nullptr;
    SDL_Texture* idleTex   = nullptr;
};
