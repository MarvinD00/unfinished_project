#pragma once

#include "../core/Math.h"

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
    SDL_FRect src = { 0.0f, 0.0f, 0.0f, 0.0f };  // {0,0,0,0} = ganzes Texture

    float layer = 0.0f;
    SDL_Color color = { 255, 255, 255, 255 };
};