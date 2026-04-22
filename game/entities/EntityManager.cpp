#include "EntityManager.h"
#include <algorithm>

EntityManager::~EntityManager() {
    clear();
}

void EntityManager::update(float dt)
{
    for (auto* e : entities)
    {
        if (e)
            e->update(dt);
    }

    removeDead();
}

void EntityManager::render(Renderer& renderer)
{
    for (auto* e : entities)
    {
        if (e)
            e->render(renderer);
    }
}

void EntityManager::add(Entity* entity)
{
    entities.push_back(entity);
}

void EntityManager::removeDead()
{
    entities.erase(
        std::remove_if(entities.begin(), entities.end(),
            [](Entity* e)
            {
                if (!e->alive)
                {
                    delete e;
                    return true;
                }
                return false;
            }),
        entities.end()
    );
}

void EntityManager::clear() {
    for (auto* e : entities) delete e;
    entities.clear();
}

int EntityManager::count() const {
    return (int)entities.size();
}