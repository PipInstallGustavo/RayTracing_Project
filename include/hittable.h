#pragma once
// ------------------------------------------------------------------------------
// ACORDO COM QUEM FIZERA PARTE 1: interface que esfera, cilindro, cone e malha
// precisam implementar. O renderizador so conhece esta interface.
// ------------------------------------------------------------------------------
#include "ray.h"
#include "material.h"

struct HitRecord {
    float t = 0;
    glm::vec3 point{0.0f};
    glm::vec3 normal{0.0f};                       // unitaria, voltada contra o raio
    float u = 0, v = 0;                // coordenadas de textura
    const Material* material = nullptr;
    const void* object = nullptr;      // identifica o objeto atingido (util para o PICK)
};

class Hittable {
public:
    virtual ~Hittable() = default;
    // Retorna true se houver interseccao com t em (tmin, tmax). Preenche rec.
    virtual bool intersect(const Ray& r, float tmin, float tmax, HitRecord& rec) const = 0;
};
