#include "Enemy.h"
#include <cmath>

void Enemy::update(float dt) {
    // Cooldown runterzählen
    if (attackCooldown > 0.0f) attackCooldown -= dt;

    if (!target) return;

    Vec2  diff = { target->position.x - position.x, target->position.y - position.y };
    float dist = std::sqrtf(diff.x * diff.x + diff.y * diff.y);

    if (dist < aggroRange && dist > attackRange && dist > 0.0f) {
        Vec2 dir = { diff.x / dist, diff.y / dist };

        position.x += dir.x * speed * dt;
        position.y += dir.y * speed * dt;
    }

    if (dist <= attackRange && attackCooldown <= 0.0f) {
        if (target) {
            target->takeDamage(damage);
        }

        attackCooldown = attackRate;
    }
}

void Enemy::render(Renderer& renderer) {
    // TODO: Sprite oder Rect einreichen
    RenderCommand cmd;
    cmd.type     = RenderType::Rect;
    cmd.position = position;
    cmd.size     = size;
    cmd.layer    = 2;
    cmd.color    = { 200, 60, 60, 255 };
    renderer.submit(cmd);
}

void Enemy::onDeath() {
    // TODO: Drop-Logik, Partikel, Sound
}

void Enemy::setTarget(Player* p) {
    target = p;
}

bool Enemy::takeDamage(int amount) {
    hp -= amount;
    if (hp <= 0) {
        kill();
        return true;
    }
    return false;
}
