#pragma once
#include "math_utils.h"

struct Ray {
    Vec3 origin;
    Vec3 dir; // sempre normalizada
    Vec3 at(float t) const { return origin + dir * t; }
};
