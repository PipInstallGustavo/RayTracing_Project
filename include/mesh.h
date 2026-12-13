#pragma once
#include <cmath>
#include <vector>
#include "hittable.h"
#include "linear_algebra.h"

// ============================================================================
// MODULO DE MALHAS POLIGONAIS DE TRIANGULOS (Item 1.3.1)
// ============================================================================
struct Triangle : Hittable {
    Vec3 v0, v1, v2;
    const Material* mat;

    Triangle(Vec3 a, Vec3 b, Vec3 c, const Material* m) : v0(a), v1(b), v2(c), mat(m) {}

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        Vec3 edge1 = v1 - v0;
        Vec3 edge2 = v2 - v0;
        Vec3 h = cross(ray.dir, edge2);
        float a = dot(edge1, h);
        if (a > -1e-8f && a < 1e-8f) return false;

        float f = 1.0f / a;
        Vec3 s = ray.origin - v0;
        float u = f * dot(s, h);
        if (u < 0.0f || u > 1.0f) return false;

        Vec3 q = cross(s, edge1);
        float v = f * dot(ray.dir, q);
        if (v < 0.0f || u + v > 1.0f) return false;

        float t = f * dot(edge2, q);
        if (t > tmin && t < tmax) {
            rec.t = t;
            rec.point = ray.at(t);
            rec.normal = normalize(cross(edge1, edge2));
            if (dot(rec.normal, ray.dir) > 0.0f) rec.normal = -rec.normal;
            rec.u = u;
            rec.v = v;
            rec.material = mat;
            rec.object = this;
            return true;
        }
        return false;
    }
};

struct Mesh : Hittable {
    std::vector<Triangle> triangles;
    const Material* mat;

    Mesh(const Material* m) : mat(m) {}

    void addTriangle(Vec3 a, Vec3 b, Vec3 c) {
        triangles.emplace_back(a, b, c, mat);
    }

    void makePyramid(Vec3 baseCenter, float size, float height) {
        Vec3 v0 = baseCenter + Vec3(-size, 0.0f, -size);
        Vec3 v1 = baseCenter + Vec3( size, 0.0f, -size);
        Vec3 v2 = baseCenter + Vec3( size, 0.0f,  size);
        Vec3 v3 = baseCenter + Vec3(-size, 0.0f,  size);
        Vec3 top = baseCenter + Vec3(0.0f, height, 0.0f);

        addTriangle(v0, v2, v1);
        addTriangle(v0, v3, v2);
        addTriangle(v0, v1, top);
        addTriangle(v1, v2, top);
        addTriangle(v2, v3, top);
        addTriangle(v3, v0, top);
    }

    void makeBox(Vec3 pmin, Vec3 pmax) {
        Vec3 v000(pmin.x, pmin.y, pmin.z), v100(pmax.x, pmin.y, pmin.z);
        Vec3 v010(pmin.x, pmax.y, pmin.z), v110(pmax.x, pmax.y, pmin.z);
        Vec3 v001(pmin.x, pmin.y, pmax.z), v101(pmax.x, pmin.y, pmax.z);
        Vec3 v011(pmin.x, pmax.y, pmax.z), v111(pmax.x, pmax.y, pmax.z);
        // Frente (+Z) e Tras (-Z)
        addTriangle(v001, v101, v111); addTriangle(v001, v111, v011);
        addTriangle(v100, v000, v010); addTriangle(v100, v010, v110);
        // Direita (+X) e Esquerda (-X)
        addTriangle(v101, v100, v110); addTriangle(v101, v110, v111);
        addTriangle(v000, v001, v011); addTriangle(v000, v011, v010);
        // Topo (+Y) e Base (-Y)
        addTriangle(v011, v111, v110); addTriangle(v011, v110, v010);
        addTriangle(v000, v100, v101); addTriangle(v000, v101, v001);
    }

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        bool hitAnything = false;
        float closestT = tmax;
        HitRecord tempRec;
        for (const auto& tri : triangles) {
            if (tri.intersect(ray, tmin, closestT, tempRec)) {
                hitAnything = true;
                closestT = tempRec.t;
                rec = tempRec;
            }
        }
        return hitAnything;
    }
};
