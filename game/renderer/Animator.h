#pragma once
#include <SDL3/SDL.h>

enum class Direction { Down = 0, Up = 1, Left = 2, Right = 3 };

struct AnimState {
    int   row;
    int   frameCount;
    float fps = 8.0f;
};

class Animator {
public:
    void init(SDL_Texture* tex, int fw, int fh);

    void setState(const AnimState& s);

    void setDirection(Direction dir);

    void update(float dt);

    SDL_FRect getSourceRect() const;

    SDL_Texture* getTexture() const { return texture; }
    int getFrameW() const { return frameW; }
    int getFrameH() const { return frameH; }

private:
    SDL_Texture* texture      = nullptr;
    int          frameW       = 64;
    int          frameH       = 64;
    AnimState    current      = { 0, 1, 8.0f };
    int          currentFrame = 0;
    float        timer        = 0.0f;
};
