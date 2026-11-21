#pragma once
#include <vector>
#include <memory>
#include <limits>
#include "hittable.h"
#include "light.h"

struct Scene {
    std::vector<std::unique_ptr<Hittable>> objects;
    std::vector<Light> lights;

    void add(std::unique_ptr<Hittable> o) { objects.push_back(std::move(o)); }

    // Objeto mais proximo ao longo do raio.
    bool closestHit(const Ray& r, float tmin, float tmax, HitRecord& rec) const {
        bool hit = false;
        for (const auto& o : objects) {
            HitRecord tmp;
            if (o->intersect(r, tmin, tmax, tmp)) { hit = true; tmax = tmp.t; rec = tmp; }
        }
        return hit;
    }
    // Qualquer interseccao (suficiente para raios de sombra; sai no primeiro acerto).
    bool anyHit(const Ray& r, float tmin, float tmax) const {
        HitRecord tmp;
        for (const auto& o : objects) if (o->intersect(r, tmin, tmax, tmp)) return true;
        return false;
    }
};
