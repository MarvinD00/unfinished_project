#include "Entity.h"

void Entity::kill() {
    if (!alive) return;
    alive = false;
    onDeath();
}
