#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include <set>

struct TileInfo {
    SDL_FRect src   = { 0, 0, 0, 0 };
    bool      solid = false;
};

class Tileset {
public:
    void init(SDL_Texture* tex, int tileW, int tileH);

    void markSolid(int id, bool solid = true);

    const TileInfo& get(int id) const;

    SDL_Texture* getTexture() const { return texture; }
    int getTileW() const { return tileW; }
    int getTileH() const { return tileH; }

private:
    SDL_Texture*        texture = nullptr;
    int                 tileW   = 16;
    int                 tileH   = 16;
    int                 cols    = 1;
    std::vector<TileInfo> infos;
    std::set<int> solidTiles;
};
