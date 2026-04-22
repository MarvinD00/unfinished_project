#include "Easing.h"

#define _USE_MATH_DEFINES
#include <math.h>

float applyEasing(EasingType type, float t) {
    switch(type) {
        case EasingType::Linear:
            return t;
        case EasingType::EaseIn:
            return 1 - cos((t * M_PI) / 2);
        case EasingType::EaseOut:
            return sin((t * M_PI) / 2);
        case EasingType::EaseInOut:
            return -(cos(M_PI * t) - 1) / 2;
        default:
            return t;
    }
}