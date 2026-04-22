#pragma once
#include "../Math.h"

#include "Easing.h"
#include "CameraEvents.h"
#include "OpenSimplex.h"

enum class CameraState {
    Idle,
    Following,
    Transition
};

class Camera {
public:
    void update(float deltaTime);

    void onEvent(const CameraMoveEvent& event);
    void onEvent(const CameraFollowEvent& event);
    void onEvent(const CameraShakeEvent& event);
    void onEvent(const CameraZoomEvent& event);

    void setFollowTarget(const Vec2* target);
    void setPosition(const Vec2& pos);
    Vec2 getPosition() const;
    float getZoom() const;
    void updateZoom(float dt);

private:
    void updateTransition(float dt);
    void updateFollow(float dt);

    void startTransition(const Vec2& target,
                         float duration,
                         EasingType easing);

    float applyEasing(EasingType type, float t);
    void updateShake(float dt);

private:
    Vec2 position;

    float zoom         = 1.0f;
    float zoomStart    = 1.0f;
    float zoomTarget   = 1.0f;
    float zoomElapsed  = 0.0f;
    float zoomDuration = 0.0f;
    EasingType zoomEasing = EasingType::Linear;

    CameraState state;

    const Vec2* followTarget;

    Vec2 startPos;
    Vec2 targetPos;

    float duration;
    float elapsed;

    EasingType easingType;

    float shake_intensity = 0.0f;
    float shake_duration  = 0.0f;
    float shake_elapsed   = 0.0f;
    float shake_frequency = 0.0f;
    float shake_time      = 0.0f;
    Vec2  shake_offset    = {0.0f, 0.0f};
};