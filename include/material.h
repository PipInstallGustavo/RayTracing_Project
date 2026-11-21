#pragma once
// --------------------------------------------------------------------------------
// ACORDO COM QUEM FIZER A PARTE 1: o renderizador so precisa disso para sombrear.
// A parte 1 pode estender Material (ex.: TexturedMaterial) sobrescrevendo
// diffuseAt(u,v) para devolver a cor da textura naquele ponto.
// --------------------------------------------------------------------------------
#include "math_utils.h"

struct Material {
    glm::vec3  kd{0.8f, 0.8f, 0.8f};  // cor difusa
    glm::vec3  ks{0.5f, 0.5f, 0.5f};  // cor especular
    float ka = 0.2f;             // fracao da cor difusa usada no termo ambiente
    float shininess = 32.0f;     // expoente de Phong
    virtual ~Material() = default;
    virtual glm::vec3 diffuseAt(float /*u*/, float /*v*/) const { return kd; }
};
