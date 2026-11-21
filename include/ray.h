#pragma once
#include "math_utils.h"

struct Ray {
    glm::vec3 origin;
    glm::vec3 dir; // sempre normalizada
    glm::vec3 at(float t) const { return origin + dir * t; }
};
