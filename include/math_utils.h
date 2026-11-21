#pragma once
// ---------------------------------------------------------------------------
// Matematica 3D via GLM (https://github.com/g-truc/glm), biblioteca header-only.
// Todo o projeto usa glm::vec3 diretamente: glm::dot, glm::cross,
// glm::normalize, glm::length, glm::reflect...
// ---------------------------------------------------------------------------
#include <glm/glm.hpp>

inline float clamp01(float v) { return glm::clamp(v, 0.0f, 1.0f); }
