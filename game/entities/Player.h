#pragma once

#include <SDL3/SDL.h>
#include "Entity.h"

class Player : public Entity {
public:
    void update(float dt) override;
    void render(Renderer& renderer) override;
    void onDeath() override;

    bool takeDamage(int amount);

    void setKeys(const bool* k) { keys = k; }

private:
    const bool* keys    = nullptr;
    float speed         = 150.0f;
    int   maxHp         = 5;
    float iFrames       = 0.0f;
    float iFramesDur    = 0.8f;
};