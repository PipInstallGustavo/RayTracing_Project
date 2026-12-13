#pragma once
// ------------------------------------------------------------------------------
// ACORDO COM QUEM FIZERA PARTE 1: interface que esfera, cilindro, cone e malha
// precisam implementar. O renderizador so conhece esta interface.
// ------------------------------------------------------------------------------
#include <string>
#include <string>
#include "ray.h"
#include "material.h"

class Hittable;

struct HitRecord {
    float t = 0;
    Vec3 point{0.0f};
    Vec3 normal{0.0f};                  // unitaria, voltada contra o raio
    float u = 0, v = 0;                // coordenadas de textura
    const Material* material = nullptr;
    const void* object = nullptr;      // identifica o objeto atingido 
    Hittable* pickedObject = nullptr;
};

class Hittable {
public:
    std::string name = "Objeto";
    bool visible = true;
    virtual ~Hittable() = default;
    // Retorna true se houver interseccao com t em (tmin, tmax). Preenche rec.
    virtual bool intersect(const Ray& r, float tmin, float tmax, HitRecord& rec) const = 0;
};
