#include "Enemy.h"
#include "../core/Math.h"
#include <cmath>

static constexpr int   SPRITE_W    = 64;
static constexpr int   SPRITE_H    = 64;
static constexpr int   WALK_FRAMES = 6;
static constexpr int   IDLE_FRAMES = 4;
static constexpr float WALK_FPS    = 8.0f;
static constexpr float IDLE_FPS    = 5.0f;

void Enemy::initSprites(SDL_Texture* walk, SDL_Texture* idle) {
    walkTex = walk;
    idleTex = idle;
    if (walk) walkAnim.init(walk, SPRITE_W, SPRITE_H);
    if (idle) idleAnim.init(idle, SPRITE_W, SPRITE_H);
}

void Enemy::update(float dt) {
    if (attackCooldown > 0.0f) attackCooldown -= dt;

    isMoving = false;

    if (!target) return;

    Vec2  diff = Vec2(target->position.x - position.x, target->position.y - position.y);
    float dist = sqrtf(diff.x * diff.x + diff.y * diff.y);

    if (dist < aggroRange && dist > attackRange && dist > 0.0f) {
        Vec2 dir = Vec2(diff.x / dist, diff.y / dist);
        position.x += dir.x * speed * dt;
        position.y += dir.y * speed * dt;
        isMoving = true;

        if (fabsf(dir.x) >= fabsf(dir.y))
            facing = dir.x > 0 ? Direction::Right : Direction::Left;
        else
            facing = dir.y > 0 ? Direction::Down : Direction::Up;
    }

    if (dist <= attackRange && attackCooldown <= 0.0f) {
        target->takeDamage((int)damage);
        attackCooldown = attackRate;
    }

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
}

void Enemy::render(Renderer& renderer) {
    Animator* anim   = (isMoving && walkTex) ? &walkAnim : &idleAnim;
    SDL_Texture* tex = anim->getTexture();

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
        cmd.color    = { 255, 255, 255, 255 };
        renderer.submit(cmd);
    } else {
        RenderCommand cmd;
        cmd.type     = RenderType::Rect;
        cmd.position = position;
        cmd.size     = size;
        cmd.layer    = 2;
        cmd.color    = { 200, 60, 60, 255 };
        renderer.submit(cmd);
    }
}

void Enemy::onDeath() {
    // TODO: Drop-Logik, Partikel, Sound
}

void Enemy::setTarget(Player* p) {
    target = p;
}

bool Enemy::takeDamage(int amount) {
    hp -= amount;
    if (hp <= 0) { kill(); return true; }
    return false;
}
