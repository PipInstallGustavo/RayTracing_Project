#pragma once
#include "linear_algebra.h"
#include <algorithm>
// ---------------------------------------------------------------------------
// Matematica 3D via GLM (https://github.com/g-truc/glm), biblioteca header-only.
// Todo o projeto usa glm::vec3 diretamente: glm::dot, glm::cross,
// glm::normalize, glm::length, glm::reflect...
// ---------------------------------------------------------------------------
//#include <glm/glm.hpp>

// Apelidos para o resto do projeto não quebrar (transição suave)
namespace glm {
    typedef Vec3 vec3;
    typedef Mat4 mat4;
    
    using ::dot;
    using ::length;
    using ::normalize;
    using ::cross;
}



inline float clamp01(float v) { return std::max(0.0f, std::min(1.0f, v)); }
