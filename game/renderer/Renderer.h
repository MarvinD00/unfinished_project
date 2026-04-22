#pragma once
#include <vector>
#include <SDL3/SDL.h>
#include "../camera/Camera.h"
#include "RenderCommand.h"

// ─── View ─────────────────────────────────────────────────────────────────────
struct ViewContext {
    Vec2  offset;
    float zoom;
    float screenCX;
    float screenCY;
};

struct RenderBatch {
    RenderType type;
    SDL_Texture* texture; // nullptr für Rects

    std::vector<RenderCommand> commands;
};

// ─── Renderer ─────────────────────────────────────────────────────────────────
class Renderer {
public:
    void init(SDL_Renderer* r);
    void shutdown();

    void beginFrame();
    void endFrame();

    void submit(const RenderCommand& cmd);

    void setView(const ViewContext& view);
    ViewContext getView() const;

    void setHUD(float fps, int stressCount);

private:
    SDL_Renderer* sdlRenderer = nullptr;
    std::vector<RenderCommand> queue;
    ViewContext view;
    std::vector<RenderBatch> batches;

    void sortQueue();
    void flush();

    void drawRect(const RenderCommand& cmd, const Vec2& screenPos, const Vec2& screenSize);
    void drawOutline(const RenderCommand& cmd, const Vec2& screenPos, const Vec2& screenSize);
    void drawSprite(const RenderCommand& cmd, const Vec2& screenPos, const Vec2& screenSize);
    void drawLine(const RenderCommand& cmd, const Vec2& screenPos, const Vec2& screenSize);
    void drawRectBatch(const RenderBatch& batch);
    void drawSpriteBatch(const RenderBatch& batch);
    void buildBatches();
    
    Vec2 worldToScreen(const Vec2& worldPos) const;
    bool isVisible(const Vec2& screenPos, const Vec2& size) const;

    bool dirty = false;

    float hud_fps         = 0.0f;
    int   hud_stressCount = 0;
    void  drawHUD();
};