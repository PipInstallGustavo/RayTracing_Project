#pragma once
#include <cmath>
#include "hittable.h"
#include "linear_algebra.h"

// ============================================================================
// MODULO DO CONE RETO ANALITICO 
// Definido por: Centro da Base (C_base), eixo unitario (axis), Raio R e Altura H
// Vertice (apice): V = C_base + H * axis
// ============================================================================


struct AnalyticCone : Hittable {
    Vec3 baseCenter;
    Vec3 axis;          
    float radius;
    float height;
    const Material* mat;
    bool closedBase;

    AnalyticCone(Vec3 base, Vec3 axisDir, float r, float h, const Material* m, bool closed = true)
        : baseCenter(base), axis(normalize(axisDir)), radius(r), height(h), mat(m), closedBase(closed) {}

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        bool hitAnything = false;
        float closestT = tmax;

        // Vertice V e cos^2(theta) do semi-angulo de abertura do cone
        Vec3 V = baseCenter + axis * height;
        float cos2 = (height * height) / (height * height + radius * radius);

        // Formula oficial  a*t^2 + 2*b*t + c = 0, com v = V - P0
        Vec3 v = V - ray.origin;
        float dn = dot(ray.dir, axis);
        float dd = dot(ray.dir, ray.dir);
        float vn = dot(v, axis);
        float vd = dot(v, ray.dir);
        float vv = dot(v, v);

        float a = dn * dn - dd * cos2;
        float b = vd * cos2 - vn * dn;
        float c = vn * vn - vv * cos2;

        auto tryLateralHit = [&](float tCand) {
            if (tCand <= tmin || tCand >= closestT) return;
            Vec3 P = ray.at(tCand);
            // Condicao de validade da altura: 0 <= (V - P) .
            float hProj = dot(V - P, axis);
            if (hProj < 0.0f || hProj > height) return;

            closestT = tCand;
            hitAnything = true;
            rec.t = tCand;
            rec.point = P;

            // Normal lateral oficial 
            Vec3 VminusP = V - P;
            Vec3 w = cross(P - baseCenter, VminusP);
            Vec3 nOut = cross(VminusP, w);
            if (length(nOut) > 1e-6f) nOut = normalize(nOut);
            else                      nOut = axis;

            rec.normal = (dot(nOut, ray.dir) < 0.0f) ? nOut : -nOut;
            rec.u = 0.5f + std::atan2(nOut.z, nOut.x) / (2.0f * 3.14159265f);
            rec.v = 1.0f - (hProj / height);
            rec.material = mat;
            rec.object = this;
        };

        // 1. Superficie lateral 
        if (std::fabs(a) > 1e-7f) {
            float delta = b * b - a * c;
            if (delta >= 0.0f) {
                float sq = std::sqrt(delta);
                tryLateralHit((-b - sq) / a);
                tryLateralHit((-b + sq) / a);
            }
        } else if (std::fabs(b) > 1e-7f) {
            tryLateralHit(-c / (2.0f * b));
        }

        // 2. Tampa circular da base (se fechada)
        if (closedBase) {
            float denom = dot(axis, ray.dir);
            if (std::fabs(denom) > 1e-7f) {
                float tCap = dot(baseCenter - ray.origin, axis) / denom;
                if (tCap > tmin && tCap < closestT) {
                    Vec3 P = ray.at(tCap);
                    Vec3 dBase = P - baseCenter;
                    if (dot(dBase, dBase) <= radius * radius) {
                        closestT = tCap;
                        hitAnything = true;
                        rec.t = tCap;
                        rec.point = P;
                        Vec3 nCap = -axis;
                        rec.normal = (dot(nCap, ray.dir) < 0.0f) ? nCap : -nCap;
                        rec.u = 0.5f; rec.v = 0.5f;
                        rec.material = mat;
                        rec.object = this;
                    }
                }
            }
        }

        return hitAnything;
    }
};