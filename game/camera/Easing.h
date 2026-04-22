#pragma once

enum class EasingType {
    Linear,
    EaseIn,
    EaseOut,
    EaseInOut
};

float applyEasing(EasingType type, float t);