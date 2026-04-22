#include "Camera.h"
#include <cmath>

#define CAMERA_FOLLOW_SPEED 5.0f

// public methods
void Camera::update(float dt) {
    switch (this->state) {
        case CameraState::Transition: updateTransition(dt); break;
        case CameraState::Following:  updateFollow(dt);     break;
        case CameraState::Idle:                             break;
    }
    updateShake(dt);
    updateZoom(dt);
}

void Camera::onEvent(const CameraMoveEvent& event) {
    if (event.interruptCurrent || state != CameraState::Transition) {
        startTransition(event.target, event.duration, event.easing);
    }
}

void Camera::onEvent(const CameraFollowEvent& event) {
    followTarget = event.target;
    if (state != CameraState::Transition)
        state = event.target ? CameraState::Following : CameraState::Idle;
}

void Camera::onEvent(const CameraShakeEvent& event) {
    shake_intensity = event.intensity;
    shake_duration  = event.duration;
    shake_frequency = event.frequency;
    shake_elapsed   = 0.0f;
}

void Camera::onEvent(const CameraZoomEvent& event) {
    zoomStart    = zoom;
    zoomTarget   = event.targetZoom;
    zoomDuration = event.duration;
    zoomElapsed  = 0.0f;
    zoomEasing   = event.easing;
}

void Camera::updateTransition(float dt) {
    if (this->state != CameraState::Transition) return;

    this->elapsed += dt;

    if (duration <= 0.0f) {
        position = targetPos;
        state = CameraState::Idle;
        return;
    }

    float t = elapsed / duration;
    if (t > 1.0f) {
        t = 1.0f;
        state = followTarget ? CameraState::Following : CameraState::Idle;
    }
    float easedT = applyEasing(this->easingType, t);

    this->position = lerp(this->startPos, this->targetPos, easedT);
}

void Camera::updateZoom(float dt) {
    if (zoomElapsed >= zoomDuration) return;

    zoomElapsed += dt;
    float t = zoomElapsed / zoomDuration;
    if (t > 1.0f) t = 1.0f;

    zoom = zoomStart + (zoomTarget - zoomStart) * applyEasing(zoomEasing, t);
}

Vec2 Camera::getPosition() const {
    return { position.x + shake_offset.x, position.y + shake_offset.y };
}

float Camera::getZoom() const {
    return zoom;
}

// private methods
void Camera::updateFollow(float dt) {
    if (followTarget) {
        float factor = 1.0f - std::powf(0.0001f, dt * CAMERA_FOLLOW_SPEED);
        position += (*followTarget - position) * factor;
    }
}

void Camera::startTransition(const Vec2& target, float duration, EasingType easing) {
    this->startPos = this->position;
    this->targetPos = target;
    this->duration = duration;
    this->elapsed = 0.0f;
    this->easingType = easing;
    this->state = CameraState::Transition;
}

float Camera::applyEasing(EasingType type, float t) {
    switch(type) {
        case EasingType::Linear:
            return t;
        case EasingType::EaseIn:
            return t * t;
        case EasingType::EaseOut:
            return t * (2 - t);
        case EasingType::EaseInOut:
            if (t < 0.5f) {
                return 2 * t * t;
            } else {
                return -1 + (4 - 2 * t) * t;
            }
        default:
            return t;
    }
}

void Camera::updateShake(float dt) {
    if (shake_elapsed >= shake_duration) {
        shake_offset = {0.0f, 0.0f};
        return;
    }
    shake_elapsed += dt;
    shake_time    += dt;

    float falloff  = 1.0f - (shake_elapsed / shake_duration);
    falloff *= falloff;

    float f = shake_frequency;
    shake_offset.x = OpenSimplex::noise2(shake_time * f,  0.0f) * shake_intensity * falloff;
    shake_offset.y = OpenSimplex::noise2(shake_time * f, 97.3f) * shake_intensity * falloff;
}

void Camera::setFollowTarget(const Vec2* target) {
    followTarget = target;
    state = target ? CameraState::Following : CameraState::Idle;
}

void Camera::setPosition(const Vec2& pos) {
    position = pos;
}