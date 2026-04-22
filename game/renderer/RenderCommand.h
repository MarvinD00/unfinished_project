#pragma once

#include "../Math.h"

enum class RenderType {
    Sprite,
    Rect,
    OutlineRect,
    Line
};

struct RenderCommand {
    RenderType type;

    Vec2 position;
    Vec2 size;

    void* texture = nullptr;

    float layer = 0.0f;
    SDL_Color color;
};