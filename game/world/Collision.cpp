#include "Collision.h"
#include "Tilemap.h"

bool Collision::isColliding(
    const Vec2& pos,
    const Vec2& size,
    const Tilemap& map
) {
    int ts = map.getTileSize();

    int left   = (int)(pos.x / ts);
    int right  = (int)((pos.x + size.x) / ts);
    int top    = (int)(pos.y / ts);
    int bottom = (int)((pos.y + size.y) / ts);

    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            if (map.isSolid(x, y)) {
                return true;
            }
        }
    }

    return false;
}

Vec2 Collision::moveAndSlide(
    const Vec2& position,
    const Vec2& size,
    const Vec2& velocity,
    const Tilemap& map,
    float dt
) {
    Vec2 newPos = position;

    newPos.x += velocity.x * dt;

    if (isColliding(newPos, size, map)) {
        newPos.x = position.x;
    }

    newPos.y += velocity.y * dt;

    if (isColliding(newPos, size, map)) {
        newPos.y = position.y;
    }

    return newPos;
}