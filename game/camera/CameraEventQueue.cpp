#include "CameraEventQueue.h"
#include "Camera.h"

void CameraEventQueue::push(const CameraMoveEvent& event) {
    moveEvents.push_back(event);
}

void CameraEventQueue::push(const CameraShakeEvent& event) {
    shakeEvents.push_back(event);
}

void CameraEventQueue::push(const CameraFollowEvent& event) {
    followEvents.push_back(event);
}

void CameraEventQueue::push(const CameraZoomEvent& event) {
    zoomEvents.push_back(event);
}

void CameraEventQueue::dispatch(Camera& camera) {
    for (const auto& e : moveEvents)   camera.onEvent(e);
    for (const auto& e : shakeEvents)  camera.onEvent(e);
    for (const auto& e : followEvents) camera.onEvent(e);
    for (const auto& e : zoomEvents)   camera.onEvent(e);
    moveEvents.clear();
    shakeEvents.clear();
    followEvents.clear();
    zoomEvents.clear();
}

void CameraEventQueue::clear() {
    moveEvents.clear();
    shakeEvents.clear();
    followEvents.clear();
    zoomEvents.clear();
}