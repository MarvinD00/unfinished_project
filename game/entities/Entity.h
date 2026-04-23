#pragma once

#include "../core/Math.h"
#include "../renderer/Renderer.h"

class Entity {
public:
    virtual ~Entity() = default;

    virtual void update(float dt) = 0;

    virtual void render(Renderer& renderer) = 0;

    virtual void onDeath() {}

    void kill();

public:
    Vec2  position  = { 0.0f, 0.0f };
    Vec2  size      = { 0.0f, 0.0f };
    Vec2  velocity  = { 0.0f, 0.0f };

    int   hp        = 1;
    bool  alive     = true;
};