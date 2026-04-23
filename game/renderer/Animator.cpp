#include "Animator.h"

void Animator::init(SDL_Texture* tex, int fw, int fh) {
    texture = tex;
    frameW  = fw;
    frameH  = fh;
}

void Animator::setState(const AnimState& s) {
    if (s.row == current.row && s.frameCount == current.frameCount) return;
    current      = s;
    currentFrame = 0;
    timer        = 0.0f;
}

void Animator::setDirection(Direction dir) {
    current.row = (int)dir;
}

void Animator::update(float dt) {
    if (current.frameCount <= 1) return;
    timer += dt;
    float dur = 1.0f / current.fps;
    while (timer >= dur) {
        timer        -= dur;
        currentFrame  = (currentFrame + 1) % current.frameCount;
    }
}

SDL_FRect Animator::getSourceRect() const {
    return {
        (float)(currentFrame * frameW),
        (float)(current.row  * frameH),
        (float)frameW,
        (float)frameH
    };
}
