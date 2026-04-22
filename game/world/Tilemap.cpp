#include "Tilemap.h"

void Tilemap::create(int w, int h, int tSize)
{
    width = w;
    height = h;
    tileSize = tSize;

    tiles.resize(width * height);
}

int Tilemap::index(int x, int y) const
{
    return y * width + x;
}

// ------------------------------------------------------------
// Tile setzen
// ------------------------------------------------------------
void Tilemap::setTile(int x, int y, int id)
{
    if (x < 0 || y < 0 || x >= width || y >= height) return;

    tiles[index(x, y)].id = id;
}

// ------------------------------------------------------------
// Tile lesen
// ------------------------------------------------------------
int Tilemap::getTile(int x, int y) const
{
    if (x < 0 || y < 0 || x >= width || y >= height) return 0;

    return tiles[index(x, y)].id;
}

void Tilemap::render(Renderer& renderer)
{
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            int id = getTile(x, y);
            if (id == 0) continue;

            RenderCommand cmd;
            cmd.type = RenderType::Rect;

            cmd.position = {
                x * (float)tileSize,
                y * (float)tileSize
            };

            cmd.size = {
                (float)tileSize,
                (float)tileSize
            };

            cmd.layer = 0;

            // einfache Farben je nach Tile
            switch (id)
            {
                case 1: cmd.color = { 100, 200, 100, 255 }; break; // grass
                case 2: cmd.color = { 120, 120, 120, 255 }; break; // wall
                default: cmd.color = { 255, 255, 255, 255 }; break;
            }

            renderer.submit(cmd);
        }
    }
}