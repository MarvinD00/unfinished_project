#pragma once

#include <vector>
#include "Tile.h"
#include "../Math.h"
#include "../renderer/Renderer.h"

// ------------------------------------------------------------
// Tilemap:
// - verwaltet Grid von Tiles
// - rendert sichtbare Tiles
// ------------------------------------------------------------
class Tilemap {
public:
    // Map erstellen
    void create(int width, int height, int tileSize);

    // Zugriff auf Tiles
    void setTile(int x, int y, int id);
    int  getTile(int x, int y) const;

    // Rendering
    void render(Renderer& renderer);

    // optional: Debug
    int getWidth() const;
    int getHeight() const;

private:
    int width = 0;
    int height = 0;
    int tileSize = 32;

    std::vector<Tile> tiles;

private:
    // Hilfsfunktion
    int index(int x, int y) const;
};