#include "Player.h"
#include "../physics.h"
#include <cmath>

void Player::update(float dt) {
    if (!keys) return;

    // Input
    Vec2 dir = {0.0f, 0.0f};
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])    dir.y -= 1.0f;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])  dir.y += 1.0f;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  dir.x -= 1.0f;
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) dir.x += 1.0f;

    // Diagonalbewegung normalisieren
    if (dir.x != 0.0f || dir.y != 0.0f) {
        float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
        dir.x /= len;
        dir.y /= len;
    }

    // Kollision via PhysicsBody-Wrapper
    PhysicsBody body;
    body.x = position.x; body.y = position.y;
    body.vx = 0.0f;      body.vy = 0.0f;
    body.w = size.x;     body.h = size.y;
    body.speed = speed;
    move_and_slide(&body, dir.x * speed * dt, dir.y * speed * dt);
    position.x = body.x;
    position.y = body.y;

    if (iFrames > 0.0f) iFrames -= dt;
}

void Player::render(Renderer& renderer) {
    RenderCommand cmd;
    cmd.type     = RenderType::Rect;
    cmd.position = position;
    cmd.size     = size;
    cmd.layer    = 2;
    cmd.color    = iFrames > 0.0f
        ? SDL_Color{ 255, 80,  80,  255 }
        : SDL_Color{  80, 200, 120, 255 };
    renderer.submit(cmd);

    // Outline
    RenderCommand outline = cmd;
    outline.type  = RenderType::OutlineRect;
    outline.color = { 40, 120, 60, 255 };
    renderer.submit(outline);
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