#pragma once
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <string>
#include <map>

class AssetManager {
public:
    void init(SDL_Renderer* r);
    void shutdown();

    SDL_Texture* load(const std::string& path);

private:
    SDL_Renderer* renderer = nullptr;
    std::map<std::string, SDL_Texture*> cache;
};
