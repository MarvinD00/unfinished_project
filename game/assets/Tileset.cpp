#include "Tileset.h"

void Tileset::init(SDL_Texture* tex, int tw, int th) {
    texture = tex;
    tileW   = tw;
    tileH   = th;

    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);

    float w = 0, h = 0;
    SDL_GetTextureSize(tex, &w, &h);
    cols = (int)(w / tw);
    int rows = (int)(h / th);

    infos.resize(cols * rows);
    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            int id         = row * cols + col;
            infos[id].src  = { (float)(col * tw), (float)(row * th), (float)tw, (float)th };
            infos[id].solid = false;
        }
    }
}

void Tileset::markSolid(int id, bool solid) {
    if (id >= 0 && id < (int)infos.size())
        infos[id].solid = solid;
}

const TileInfo& Tileset::get(int id) const {
    static TileInfo empty;
    if (id < 0 || id >= (int)infos.size()) return empty;
    return infos[id];
}
