#include "Tilemap.h"

void Tilemap::create(int w, int h, int tSize) {
    width    = w;
    height   = h;
    tileSize = tSize;
    tiles.resize(width * height);
}

int Tilemap::index(int x, int y) const {
    return y * width + x;
}

void Tilemap::setTile(int x, int y, int id) {
    if (x < 0 || y < 0 || x >= width || y >= height) return;
    tiles[index(x, y)].id = id;
    if (tileset) tiles[index(x, y)].solid = tileset->get(id).solid;
}

int Tilemap::getTile(int x, int y) const {
    if (x < 0 || y < 0 || x >= width || y >= height) return 0;
    return tiles[index(x, y)].id;
}

void Tilemap::render(Renderer& renderer) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int id = getTile(x, y);

            RenderCommand cmd;
            cmd.layer    = 0;
            cmd.position = Vec2((float)(x * tileSize), (float)(y * tileSize));
            cmd.size     = Vec2((float)tileSize, (float)tileSize);

            if (tileset && tileset->getTexture()) {
                // Sprite aus Tileset
                cmd.type    = RenderType::Sprite;
                cmd.texture = tileset->getTexture();
                cmd.src     = tileset->get(id).src;
            } else {
                // Fallback: einfarbiges Rect
                cmd.type  = RenderType::Rect;
                cmd.color = tiles[index(x, y)].solid
                    ? SDL_Color{ 80,  80, 100, 255 }
                    : SDL_Color{ 60,  55,  50, 255 };
            }

            renderer.submit(cmd);
        }
    }
}

bool Tilemap::isSolid(int x, int y) const {
    if (x < 0 || y < 0 || x >= width || y >= height) return true;
    return tiles[index(x, y)].solid;
}
