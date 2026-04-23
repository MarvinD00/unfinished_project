#include "AssetManager.h"

void AssetManager::init(SDL_Renderer* r) {
    renderer = r;
}

void AssetManager::shutdown() {
    for (auto& kv : cache)
        SDL_DestroyTexture(kv.second);
    cache.clear();
}

SDL_Texture* AssetManager::load(const std::string& path) {
    auto it = cache.find(path);
    if (it != cache.end()) return it->second;

    SDL_Texture* tex = IMG_LoadTexture(renderer, path.c_str());
    if (!tex)
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "AssetManager: failed to load '%s': %s",
                     path.c_str(), SDL_GetError());
    cache[path] = tex;
    return tex;
}
