#pragma once

#include <vector>
#include <memory>
#include "Entity.h"

class EntityManager {
public:
    ~EntityManager();

    void update(float dt);

    void render(Renderer& renderer);

    void add(Entity* entity);

    void removeDead();

    void clear();

    int  count() const;

private:
    std::vector<Entity*> entities;
};