#pragma once
#include <cmath>
#include "hittable.h"
#include "linear_algebra.h"

// ============================================================================
// MODULO DE PRIMITIVAS ANALITICAS: ESFERA E CILINDRO (Item 1.3.1)
// ============================================================================
struct Sphere : Hittable {
    Vec3 c;
    float r;
    const Material* mat;

    Sphere(Vec3 c, float r, const Material* m) : c(c), r(r), mat(m) {}

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        Vec3 oc = ray.origin - c;
        float b = dot(oc, ray.dir), cc = dot(oc, oc) - r * r;
        float disc = b * b - cc;
        if (disc < 0.0f) return false;
        float sq = std::sqrt(disc);
        float t = -b - sq;
        if (t < tmin || t > tmax) {
            t = -b + sq;
            if (t < tmin || t > tmax) return false;
        }
        rec.t = t;
        rec.point = ray.at(t);
        Vec3 n = (rec.point - c) / r;
        rec.normal = dot(n, ray.dir) < 0.0f ? n : -n;
        rec.u = 0.5f + std::atan2(n.z, n.x) / (2.0f * 3.14159265f);
        rec.v = 0.5f - std::asin(n.y) / 3.14159265f;
        rec.material = mat;
        rec.object = this;
        return true;
    }
};

struct Cylinder : Hittable {
    Vec3 center;
    float radius, height;
    const Material* mat;

    Cylinder(Vec3 c, float r, float h, const Material* m)
        : center(c), radius(r), height(h), mat(m) {}

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        bool hitAnything = false;
        float closestT = tmax;

        // 1. Superficie lateral do cilindro
        float a = ray.dir.x * ray.dir.x + ray.dir.z * ray.dir.z;
        float b = 2.0f * (ray.dir.x * (ray.origin.x - center.x) + ray.dir.z * (ray.origin.z - center.z));
        float c = (ray.origin.x - center.x) * (ray.origin.x - center.x) +
                  (ray.origin.z - center.z) * (ray.origin.z - center.z) - radius * radius;

        float disc = b * b - 4.0f * a * c;
        if (disc > 0.0f && std::fabs(a) > 1e-8f) {
            float t = (-b - std::sqrt(disc)) / (2.0f * a);
            if (t < tmin) t = (-b + std::sqrt(disc)) / (2.0f * a);

            if (t > tmin && t < closestT) {
                float y = ray.origin.y + t * ray.dir.y;
                if (y >= center.y && y <= center.y + height) {
                    closestT = t;
                    hitAnything = true;
                    rec.t = t;
                    rec.point = ray.at(t);
                    Vec3 n((rec.point.x - center.x) / radius, 0.0f, (rec.point.z - center.z) / radius);
                    rec.normal = dot(n, ray.dir) < 0.0f ? n : -n;
                    rec.u = std::atan2(n.z, n.x) / (2.0f * 3.14159265f);
                    rec.v = (y - center.y) / height;
                    rec.material = mat;
                    rec.object = this;
                }
            }
        }

        // 2. Tampas circulares superior e inferior
        if (std::fabs(ray.dir.y) > 1e-8f) {
            for (int i = 0; i < 2; ++i) {
                float yPlane = center.y + i * height;
                float t = (yPlane - ray.origin.y) / ray.dir.y;
                if (t > tmin && t < closestT) {
                    Vec3 p = ray.at(t);
                    float dx = p.x - center.x, dz = p.z - center.z;
                    if (dx * dx + dz * dz <= radius * radius) {
                        closestT = t;
                        hitAnything = true;
                        rec.t = t;
                        rec.point = p;
                        Vec3 nCap(0.0f, i == 0 ? -1.0f : 1.0f, 0.0f);
                        rec.normal = dot(nCap, ray.dir) < 0.0f ? nCap : -nCap;
                        rec.u = dx / (2.0f * radius);
                        rec.v = dz / (2.0f * radius);
                        rec.material = mat;
                        rec.object = this;
                    }
                }
            }
        }
        return hitAnything;
    }
};
