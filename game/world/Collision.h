#pragma once
#include "../core/Math.h"
#include "Tilemap.h"

namespace Collision {

// AABB vs Tilemap – löst X und Y-Achse getrennt auf
inline Vec2 moveAndSlide(Vec2 pos, Vec2 size, Vec2 vel, const Tilemap& map, float dt) {
    int ts = map.getTileSize();

    // ── X-Achse ──────────────────────────────────────────────────
    pos.x += vel.x * dt;
    {
        int x0 = (int)(pos.x / ts);
        int x1 = (int)((pos.x + size.x - 1) / ts);
        int y0 = (int)(pos.y / ts);
        int y1 = (int)((pos.y + size.y - 1) / ts);
        for (int ty = y0; ty <= y1; ty++) {
            for (int tx = x0; tx <= x1; tx++) {
                if (map.isSolid(tx, ty)) {
                    if (vel.x > 0) pos.x = (float)(tx * ts) - size.x;
                    else           pos.x = (float)((tx + 1) * ts);
                    vel.x = 0;
                }
            }
        }
    }

    // ── Y-Achse ──────────────────────────────────────────────────
    pos.y += vel.y * dt;
    {
        int x0 = (int)(pos.x / ts);
        int x1 = (int)((pos.x + size.x - 1) / ts);
        int y0 = (int)(pos.y / ts);
        int y1 = (int)((pos.y + size.y - 1) / ts);
        for (int ty = y0; ty <= y1; ty++) {
            for (int tx = x0; tx <= x1; tx++) {
                if (map.isSolid(tx, ty)) {
                    if (vel.y > 0) pos.y = (float)(ty * ts) - size.y;
                    else           pos.y = (float)((ty + 1) * ts);
                    vel.y = 0;
                }
            }
        }
    }

    return pos;
}

} // namespace Collision
