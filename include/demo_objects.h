#pragma once
// -------------------------------------------------------------------------------
// OBJETOS DE DEMONSTRACAO (placeholders). Servem apenas para testar o
// renderizador sem depender do codigo de quem fizer a parte 1. No projeto final,
// substitua por esfera/cilindro/cone/malha reais que implementem Hittable.
// -------------------------------------------------------------------------------
#include <cmath>
#include "hittable.h"

struct CheckerMaterial : Material {
    glm::vec3 c1{0.9f, 0.9f, 0.9f}, c2{0.15f, 0.15f, 0.2f};
    float size = 1.0f;
    glm::vec3 diffuseAt(float u, float v) const override {
        int s = int(std::floor(u / size)) + int(std::floor(v / size));
        return (s & 1) ? c1 : c2;
    }
};

struct DemoSphere : Hittable {
    glm::vec3 c; float r; const Material* mat;
    DemoSphere(glm::vec3 c, float r, const Material* m) : c(c), r(r), mat(m) {}
    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        glm::vec3 oc = ray.origin - c;
        float b = glm::dot(oc, ray.dir), cc = glm::dot(oc, oc) - r * r;
        float disc = b * b - cc;
        if (disc < 0) return false;
        float sq = std::sqrt(disc);
        float t = -b - sq;
        if (t < tmin || t > tmax) { t = -b + sq; if (t < tmin || t > tmax) return false; }
        rec.t = t; rec.point = ray.at(t);
        glm::vec3 n = (rec.point - c) / r;
        rec.normal = glm::dot(n, ray.dir) < 0 ? n : -n;
        rec.u = 0.5f + std::atan2(n.z, n.x) / (2 * 3.14159265f);
        rec.v = 0.5f - std::asin(n.y) / 3.14159265f;
        rec.material = mat; rec.object = this;
        return true;
    }
};

// Quadrado horizontal em y = h, cobrindo [0,size] x [0,size] (primeiro octante).
struct DemoFloor : Hittable {
    float h, size; const Material* mat;
    DemoFloor(float h, float size, const Material* m) : h(h), size(size), mat(m) {}
    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        if (std::fabs(ray.dir.y) < 1e-8f) return false;
        float t = (h - ray.origin.y) / ray.dir.y;
        if (t < tmin || t > tmax) return false;
        glm::vec3 p = ray.at(t);
        if (p.x < 0 || p.x > size || p.z < 0 || p.z > size) return false;
        rec.t = t; rec.point = p; rec.normal = glm::vec3(0, 1, 0);
        rec.u = p.x; rec.v = p.z; rec.material = mat; rec.object = this;
        return true;
    }
};
