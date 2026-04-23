#include "Renderer.h"
#include <algorithm>
#include <SDL3/SDL.h>

void Renderer::init(SDL_Renderer* r) {
    if(r == nullptr) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Renderer::init called with nullptr");
        return;
    }
    sdlRenderer = r;
}

void Renderer::shutdown() {
    queue.clear();
    sdlRenderer = nullptr;
}

void Renderer::beginFrame() {
    queue.clear();
    SDL_SetRenderDrawColor(sdlRenderer, 0, 0, 0, 255);
    SDL_RenderClear(sdlRenderer);
}

void Renderer::setHUD(float fps, int stressCount) {
    hud_fps         = fps;
    hud_stressCount = stressCount;
}

void Renderer::drawHUD() {
    if (!sdlRenderer) return;
    char buf[128];

    // Hintergrundbalken
    SDL_SetRenderDrawColor(sdlRenderer, 0, 0, 0, 160);
    SDL_FRect bg = { 4.0f, 4.0f, 220.0f, 30.0f };
    SDL_SetRenderDrawBlendMode(sdlRenderer, SDL_BLENDMODE_BLEND);
    SDL_RenderFillRect(sdlRenderer, &bg);
    SDL_SetRenderDrawBlendMode(sdlRenderer, SDL_BLENDMODE_NONE);

    SDL_SetRenderDrawColor(sdlRenderer, 220, 220, 80, 255);
    SDL_snprintf(buf, sizeof(buf), "FPS: %.1f  Draws: %d",
                 (double)hud_fps, (int)queue.size());
    SDL_RenderDebugText(sdlRenderer, 8.0f, 8.0f, buf);

    if (hud_stressCount > 0) {
        SDL_SetRenderDrawColor(sdlRenderer, 255, 80, 80, 255);
        SDL_snprintf(buf, sizeof(buf), "STRESS: %d rects", hud_stressCount);
        SDL_RenderDebugText(sdlRenderer, 8.0f, 20.0f, buf);
    }
}

void Renderer::endFrame() {
    sortQueue();
    flush();
    drawHUD();
    SDL_RenderPresent(sdlRenderer);
}

void Renderer::submit(const RenderCommand& cmd) {
    queue.push_back(cmd);
    dirty = true;
}

void Renderer::setView(const ViewContext& v) {
    view = v;
}

ViewContext Renderer::getView() const {
    return view;
}

// ─── Private ──────────────────────────────────────────────────────────────────

Vec2 Renderer::worldToScreen(const Vec2& worldPos) const {
    return {
        (worldPos.x - view.offset.x) * view.zoom + view.screenCX,
        (worldPos.y - view.offset.y) * view.zoom + view.screenCY
    };
}

bool Renderer::isVisible(const Vec2& screenPos, const Vec2& size) const {
    return screenPos.x + size.x > 0.0f &&
           screenPos.y + size.y > 0.0f &&
           screenPos.x < view.screenCX * 2.0f &&
           screenPos.y < view.screenCY * 2.0f;
}

void Renderer::sortQueue() {
    if(dirty) {
        std::sort(queue.begin(), queue.end(), [](const RenderCommand& a, const RenderCommand& b) {
            return a.layer < b.layer;
        });
        dirty = false;
    }
}

void Renderer::buildBatches() {
    batches.clear();

    for (const RenderCommand& cmd : queue) {
        Vec2 sp = worldToScreen(cmd.position);
        Vec2 ss = { cmd.size.x * view.zoom, cmd.size.y * view.zoom };
        if (!isVisible(sp, ss)) continue;

        if (!batches.empty()) {
            auto& last = batches.back();
            if (last.type == cmd.type &&
                last.texture == (SDL_Texture*)cmd.texture) {
                last.commands.push_back(cmd);
                continue;
            }
        }
        batches.push_back({ cmd.type, (SDL_Texture*)cmd.texture, { cmd } });
    }
}

void Renderer::drawRectBatch(const RenderBatch& batch) {

    std::vector<SDL_Vertex> verts;
    verts.reserve(batch.commands.size() * 6);

    for (const RenderCommand& cmd : batch.commands) {
        Vec2 sp = worldToScreen(cmd.position);
        Vec2 ss = { cmd.size.x * view.zoom, cmd.size.y * view.zoom };

        SDL_FColor c = {
            cmd.color.r / 255.0f,
            cmd.color.g / 255.0f,
            cmd.color.b / 255.0f,
            cmd.color.a / 255.0f
        };

        float x0 = sp.x,        y0 = sp.y;
        float x1 = sp.x + ss.x, y1 = sp.y + ss.y;

        verts.push_back({{ x0, y0 }, c, { 0.0f, 0.0f }});
        verts.push_back({{ x1, y0 }, c, { 1.0f, 0.0f }});
        verts.push_back({{ x0, y1 }, c, { 0.0f, 1.0f }});
        verts.push_back({{ x1, y0 }, c, { 1.0f, 0.0f }});
        verts.push_back({{ x1, y1 }, c, { 1.0f, 1.0f }});
        verts.push_back({{ x0, y1 }, c, { 0.0f, 1.0f }});
    }

    SDL_RenderGeometry(sdlRenderer, nullptr,
                       verts.data(), (int)verts.size(),
                       nullptr, 0);
}

void Renderer::drawSpriteBatch(const RenderBatch& batch) {
    for (const RenderCommand& cmd : batch.commands) {
        Vec2 sp = worldToScreen(cmd.position);
        Vec2 ss = { cmd.size.x * view.zoom, cmd.size.y * view.zoom };
        SDL_FRect dst = { sp.x, sp.y, ss.x, ss.y };
        const SDL_FRect* src = (cmd.src.w > 0.0f) ? &cmd.src : nullptr;

        SDL_SetTextureColorMod(batch.texture, cmd.color.r, cmd.color.g, cmd.color.b);
        SDL_SetTextureAlphaMod(batch.texture, cmd.color.a);
        SDL_SetTextureBlendMode(batch.texture, SDL_BLENDMODE_BLEND);

        SDL_RenderTexture(sdlRenderer, batch.texture, src, &dst);
    }

    SDL_SetTextureColorMod(batch.texture, 255, 255, 255);
    SDL_SetTextureAlphaMod(batch.texture, 255);
}

void Renderer::flush() {
    buildBatches();
    for (const RenderBatch& batch : batches) {
        switch (batch.type) {
            case RenderType::Rect:
                drawRectBatch(batch);
                break;
            case RenderType::Sprite:
                drawSpriteBatch(batch);
                break;
            case RenderType::OutlineRect:
                for (const RenderCommand& cmd : batch.commands) {
                    Vec2 sp = worldToScreen(cmd.position);
                    Vec2 ss = { cmd.size.x * view.zoom, cmd.size.y * view.zoom };
                    drawOutline(cmd, sp, ss);
                }
                break;
            case RenderType::Line:
                for (const RenderCommand& cmd : batch.commands) {
                    Vec2 sp = worldToScreen(cmd.position);
                    Vec2 ss = { cmd.size.x * view.zoom, cmd.size.y * view.zoom };
                    drawLine(cmd, sp, ss);
                }
                break;
        }
    }
}

void Renderer::drawRect(const RenderCommand& cmd, const Vec2& screenPos, const Vec2& screenSize) {
    SDL_SetRenderDrawColor(sdlRenderer, cmd.color.r, cmd.color.g, cmd.color.b, cmd.color.a);
    SDL_FRect rect = { screenPos.x, screenPos.y, screenSize.x, screenSize.y };
    SDL_RenderFillRect(sdlRenderer, &rect);
}

void Renderer::drawOutline(const RenderCommand& cmd, const Vec2& screenPos, const Vec2& screenSize) {
    SDL_SetRenderDrawColor(sdlRenderer, cmd.color.r, cmd.color.g, cmd.color.b, cmd.color.a);
    SDL_FRect rect = { screenPos.x, screenPos.y, screenSize.x, screenSize.y };
    SDL_RenderRect(sdlRenderer, &rect);
}

void Renderer::drawSprite(const RenderCommand& cmd, const Vec2& screenPos, const Vec2& screenSize) {
    SDL_Texture* tex = (SDL_Texture*)cmd.texture;
    if (tex) {
        SDL_FRect dst = { screenPos.x, screenPos.y, screenSize.x, screenSize.y };
        const SDL_FRect* src = (cmd.src.w > 0.0f) ? &cmd.src : nullptr;
        SDL_RenderTexture(sdlRenderer, tex, src, &dst);
    }
}

void Renderer::drawLine(const RenderCommand& cmd, const Vec2& screenPos, const Vec2& screenSize) {
    SDL_SetRenderDrawColor(sdlRenderer, cmd.color.r, cmd.color.g, cmd.color.b, cmd.color.a);
    SDL_RenderLine(sdlRenderer, screenPos.x, screenPos.y, screenPos.x + screenSize.x, screenPos.y + screenSize.y);
}