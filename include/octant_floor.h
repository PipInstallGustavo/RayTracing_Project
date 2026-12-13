#pragma once
#include <cmath>
#include <algorithm>
#include "hittable.h"
#include "linear_algebra.h"

// ============================================================================
// MODULO DE PLANO RETANGULAR LIMITADO AO 1o OCTANTE ( x, y, z >= 0)
// ============================================================================
struct BoundedFloor : Hittable {
    float xmin, xmax, zmin, zmax, y;
    float uvScale;
    const Material* mat;

    BoundedFloor(float x0, float x1, float z0, float z1, float heightY,
                 const Material* m, float texScale = 0.5f)
        : xmin(std::max(0.0f, x0)), xmax(x1),
          zmin(std::max(0.0f, z0)), zmax(z1),
          y(std::max(0.0f, heightY)), uvScale(texScale), mat(m) {}

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        if (std::fabs(ray.dir.y) < 1e-8f) return false;
        float t = (y - ray.origin.y) / ray.dir.y;
        if (t <= tmin || t >= tmax) return false;

        Vec3 p = ray.at(t);
        if (p.x < xmin || p.x > xmax || p.z < zmin || p.z > zmax) return false;

        rec.t = t;
        rec.point = p;
        rec.normal = (ray.dir.y < 0.0f) ? Vec3(0, 1, 0) : Vec3(0, -1, 0);
        rec.u = p.x * uvScale;
        rec.v = p.z * uvScale;
        rec.material = mat;
        rec.object = this;
        return true;
    }
};