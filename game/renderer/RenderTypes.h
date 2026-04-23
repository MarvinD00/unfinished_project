#pragma once
#include <SDL3/SDL.h>
#include "../core/Math.h"

struct RenderTransform {
    float camX, camY;
    float zoom;
    float screenCX;
    float screenCY;

    // Welt → Screen
    float screenX(float worldX) const { return (worldX - camX) * zoom + screenCX; }
    float screenY(float worldY) const { return (worldY - camY) * zoom + screenCY; }
    float scaled(float size)    const { return size * zoom; }

    SDL_FRect rect(float wx, float wy, float w, float h) const {
        return { screenX(wx), screenY(wy), scaled(w), scaled(h) };
    }
};
