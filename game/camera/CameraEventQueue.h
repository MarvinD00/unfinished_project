#pragma once

#include <vector>
#include "CameraEvents.h"

class Camera;

class CameraEventQueue {
public:
    void push(const CameraMoveEvent& event);
    void push(const CameraShakeEvent& event);
    void push(const CameraFollowEvent& event);
    void push(const CameraZoomEvent&  event);
    void dispatch(Camera& camera);
    void clear();

private:
    std::vector<CameraMoveEvent>  moveEvents;
    std::vector<CameraShakeEvent> shakeEvents;
    std::vector<CameraFollowEvent> followEvents;
    std::vector<CameraZoomEvent>  zoomEvents;

};