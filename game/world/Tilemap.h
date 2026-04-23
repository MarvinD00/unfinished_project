#pragma once

#include <vector>
#include "Tile.h"
#include "../Math.h"
#include "../renderer/Renderer.h"
#include "../assets/Tileset.h"

class Tilemap {
public:
    void create(int width, int height, int tileSize);

    void setTile(int x, int y, int id);
    int  getTile(int x, int y) const;

    void render(Renderer& renderer);

    void setTileset(Tileset* ts) { tileset = ts; }

    int getWidth()    const { return width; }
    int getHeight()   const { return height; }
    int getTileSize() const { return tileSize; }
    bool isSolid(int x, int y) const;

private:
    int width    = 0;
    int height   = 0;
    int tileSize = 32;

    std::vector<Tile> tiles;
    Tileset*          tileset = nullptr;

    int index(int x, int y) const;
};
