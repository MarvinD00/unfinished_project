#pragma once

#include "../Math.h"
#include "Easing.h"

struct CameraMoveEvent {
    Vec2 target;
    float duration;
    EasingType easing;
    bool interruptCurrent;
};

struct CameraShakeEvent {
    float intensity;
    float duration;
    float frequency;
};

struct CameraFollowEvent {
    const Vec2* target;
};

struct CameraZoomEvent {
    float targetZoom;
    float duration;
    EasingType easing;
};
