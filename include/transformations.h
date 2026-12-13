#pragma once
#include <cmath>
#include <memory>
#include "hittable.h"
#include "linear_algebra.h"

namespace Transform {

    //Translacao
    inline Mat4 translate(float tx, float ty, float tz) {
        Mat4 res;
        res(3, 0) = tx;
        res(3, 1) = ty;
        res(3, 2) = tz;
        return res;
    }

    inline Mat4 translate(const Vec3& t) {
        return translate(t.x, t.y, t.z);
    }

    //Escala (na diagonal principal!)
    inline Mat4 scale(float sx, float sy, float sz) {
        Mat4 res;
        res(0, 0) = sx;
        res(1, 1) = sy;
        res(2, 2) = sz;
        return res;
    }

    inline Mat4 scale(const Vec3& s) {
        return scale(s.x, s.y, s.z);
    }

    //Rotacoes Canonicas em torno de X, Y e Z (Secao 3.1 do PDF)
    inline Mat4 rotateX(float thetaRad) {
        float c = std::cos(thetaRad), s = std::sin(thetaRad);
        Mat4 res;
        res(1, 1) = c;  res(2, 1) = -s;
        res(1, 2) = s;  res(2, 2) =  c;
        return res;
    }

    inline Mat4 rotateY(float thetaRad) {
        float c = std::cos(thetaRad), s = std::sin(thetaRad);
        Mat4 res;
        res(0, 0) =  c; res(2, 0) = s;
        res(0, 2) = -s; res(2, 2) = c;
        return res;
    }

    inline Mat4 rotateZ(float thetaRad) {
        float c = std::cos(thetaRad), s = std::sin(thetaRad);
        Mat4 res;
        res(0, 0) = c;  res(1, 0) = -s;
        res(0, 1) = s;  res(1, 1) =  c;
        return res;
    }

    inline Mat4 rotateArbitraryAxis(float thetaRad, const Vec3& P0, const Vec3& axisDir) {
        Vec3 w = normalize(axisDir);
        // Vetor auxiliar nao-colinear a w para montar a base ortonormal {u', v', w}
        Vec3 vAux = (std::fabs(w.x) < 0.9f) ? Vec3(1.0f, 0.0f, 0.0f) : Vec3(0.0f, 1.0f, 0.0f);
        Vec3 u = normalize(cross(vAux, w));
        Vec3 v = cross(w, u);
        // R_align  alinha w com o eixo Z
        Mat4 R_align;
        R_align(0, 0) = u.x; R_align(1, 0) = u.y; R_align(2, 0) = u.z;
        R_align(0, 1) = v.x; R_align(1, 1) = v.y; R_align(2, 1) = v.z;
        R_align(0, 2) = w.x; R_align(1, 2) = w.y; R_align(2, 2) = w.z;
        Mat4 R_align_T = transpose(R_align);
        return translate(P0) * R_align_T * rotateZ(thetaRad) * R_align * translate(-P0);
    }

    //Cisalhamento
    inline Mat4 shear(float sxy, float sxz, float syx, float syz, float szx, float szy) {
        Mat4 res;
        res(1, 0) = sxy; res(2, 0) = sxz;
        res(0, 1) = syx; res(2, 1) = syz;
        res(0, 2) = szx; res(1, 2) = szy;
        return res;
    }

    //Espelho em relacao a um Plano Arbitrario
    inline Mat4 reflectPlane(const Vec3& Q0, const Vec3& planeNormal) {
        Vec3 n = normalize(planeNormal);
        Mat4 H;
        H(0, 0) = 1.0f - 2.0f * n.x * n.x;
        H(1, 0) =       -2.0f * n.x * n.y;
        H(2, 0) =       -2.0f * n.x * n.z;
        H(0, 1) =       -2.0f * n.y * n.x;
        H(1, 1) = 1.0f - 2.0f * n.y * n.y;
        H(2, 1) =       -2.0f * n.y * n.z;
        H(0, 2) =       -2.0f * n.z * n.x;
        H(1, 2) =       -2.0f * n.z * n.y;
        H(2, 2) = 1.0f - 2.0f * n.z * n.z;
        return translate(Q0) * H * translate(-Q0);
    }

} // namespace Transform

// Wrapper que aplica uma matriz de transformacao afim 4x4 a qualquer objeto Hittable
// (transforma normais pela transposta da inversa (M^-1)^T conforme Secao 3.4 do PDF)
struct TransformedObject : Hittable {
    std::unique_ptr<Hittable> object;
    Mat4 transform;
    Mat4 inverseTransform;
    Mat4 normalMatrix;

    TransformedObject(std::unique_ptr<Hittable> obj, const Mat4& t)
        : object(std::move(obj)), transform(t) {
        inverseTransform = inverse(transform);
        normalMatrix = transpose(inverseTransform);
    }

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        Vec3 localOrigin = transformPoint(inverseTransform, ray.origin);
        Vec3 localDir = transformDirection(inverseTransform, ray.dir);
        float len = length(localDir);
        localDir = localDir / len;

        Ray localRay{localOrigin, localDir};
        HitRecord localRec;

        if (object->intersect(localRay, tmin * len, tmax * len, localRec)) {
            rec.point = transformPoint(transform, localRec.point);

            Vec3 n = transformDirection(normalMatrix, localRec.normal);
            if (length(n) > 1e-6f) {
                rec.normal = normalize(n);
                if (dot(rec.normal, ray.dir) > 0.0f) rec.normal = -rec.normal;
            } else {
                rec.normal = Vec3(0.0f, 1.0f, 0.0f);
            }

            rec.t = localRec.t / len;
            rec.u = localRec.u;
            rec.v = localRec.v;
            rec.material = localRec.material;
            rec.object = object.get();
            return true;
        }
        return false;
    }
};