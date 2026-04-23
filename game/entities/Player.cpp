#include "Player.h"
#include "../core/Math.h"
#include "../world/Collision.h"
#include "../world/Tilemap.h"
#include <cmath>

static constexpr int SPRITE_W      = 64;
static constexpr int SPRITE_H      = 64;
static constexpr int WALK_FRAMES   = 6;
static constexpr int IDLE_FRAMES   = 4;
static constexpr float WALK_FPS    = 8.0f;
static constexpr float IDLE_FPS    = 5.0f;

void Player::initSprites(SDL_Texture* walk, SDL_Texture* idle) {
    walkTex = walk;
    idleTex = idle;
    if (walk) walkAnim.init(walk, SPRITE_W, SPRITE_H);
    if (idle) idleAnim.init(idle, SPRITE_W, SPRITE_H);
}

void Player::update(float dt) {
    if (!keys) return;

    Vec2 dir = Vec2(0.0f, 0.0f);
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])    dir.y -= 1.0f;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])  dir.y += 1.0f;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  dir.x -= 1.0f;
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) dir.x += 1.0f;

    // Normalisieren
    float len = sqrtf(dir.x*dir.x + dir.y*dir.y);
    if (len > 0.0f) { dir.x /= len; dir.y /= len; }

    isMoving = (len > 0.0f);
    velocity = Vec2(dir.x * speed, dir.y * speed);

    // Richtung bestimmen
    if (isMoving) {
        if (fabsf(dir.x) >= fabsf(dir.y))
            facing = dir.x > 0 ? Direction::Right : Direction::Left;
        else
            facing = dir.y > 0 ? Direction::Down : Direction::Up;
    }

    // Bewegung + Kollision
    if (map) {
        position = Collision::moveAndSlide(position, size, velocity, *map, dt);
    } else {
        position.x += velocity.x * dt;
        position.y += velocity.y * dt;
    }

    // Animation updaten
    AnimState state = { (int)facing,
                        isMoving ? WALK_FRAMES : IDLE_FRAMES,
                        isMoving ? WALK_FPS    : IDLE_FPS };
    if (isMoving && walkTex) {
        walkAnim.setState(state);
        walkAnim.update(dt);
    } else if (idleTex) {
        idleAnim.setState(state);
        idleAnim.update(dt);
    }

    if (iFrames > 0.0f) iFrames -= dt;
}

void Player::render(Renderer& renderer) {
    Animator* anim    = (isMoving && walkTex) ? &walkAnim : &idleAnim;
    SDL_Texture* tex  = anim->getTexture();

    float rw = (float)(anim->getFrameW());
    float rh = (float)(anim->getFrameH());
    Vec2 renderPos = Vec2(
        position.x + size.x / 2.0f - rw / 2.0f,
        position.y + size.y / 2.0f - rh / 2.0f
    );

    if (tex) {
        RenderCommand cmd;
        cmd.type     = RenderType::Sprite;
        cmd.position = renderPos;
        cmd.size     = Vec2(rw, rh);
        cmd.texture  = tex;
        cmd.src      = anim->getSourceRect();
        cmd.layer    = 2;
        // i-Frames: halbe Transparenz als Blink
        cmd.color    = { 255, 255, 255, (Uint8)(iFrames > 0.0f ? 140 : 255) };
        renderer.submit(cmd);
    } else {
        // Fallback Rect
        RenderCommand cmd;
        cmd.type     = RenderType::Rect;
        cmd.position = position;
        cmd.size     = size;
        cmd.layer    = 2;
        cmd.color    = iFrames > 0.0f ? SDL_Color{255,80,80,255} : SDL_Color{80,200,120,255};
        renderer.submit(cmd);
    }
}

void Player::onDeath() {
    // TODO: Sterbe-Animation / Sound
}

bool Player::takeDamage(int amount) {
    if (iFrames > 0.0f) return false;
    hp -= amount;
    if (hp <= 0) { kill(); return true; }
    iFrames = iFramesDur;
    return false;
}
