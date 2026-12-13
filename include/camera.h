#pragma once
#include "ray.h"
#include "linear_algebra.h"

enum class ProjectionType {
    Perspective,   // 3.1: Raios partem de Eye e abrem passando por P_LC
    Orthographic,
    ObliqueCabinet,
    ObliqueCavalier      
};

struct Camera {
    Vec3 eye{0, 0, 10};
    Vec3 at{0, 0, 0};

    //Orientacao por Up Point/vetor auxiliar up
    Vec3 up{0, 1, 0};
    Vec3 upPoint{0, 1, 10};
    bool useUpPoint = false;

    // Distancia focal (d) e janela (campo de visao)
    float d = 2.0f;
    float xmin = -1.0f, xmax = 1.0f, ymin = -1.0f, ymax = 1.0f;

    ProjectionType projection = ProjectionType::Perspective;
    float obliqueAngleDeg = 45.0f;

    void setUpPoint(const Vec3& pt) {
        upPoint = pt;
        useUpPoint = true;
    }

    // Zoom In -> diminui o campo de visao
    void zoomIn(float factor = 0.7f) {
        scaleWindow(factor);
    }

    // Zoom Out -> aumenta o campo de visao
    void zoomOut(float factor = 1.4f) {
        scaleWindow(factor);
    }

    // Escala a janela em torno do centro dela 
    void scaleWindow(float factor) {
        float cx = 0.5f * (xmin + xmax);
        float cy = 0.5f * (ymin + ymax);
        float halfW = 0.5f * (xmax - xmin) * factor;
        float halfH = 0.5f * (ymax - ymin) * factor;
        xmin = cx - halfW; xmax = cx + halfW;
        ymin = cy - halfH; ymax = cy + halfH;
    }

    // Deslocamento global para manter toda a praia e horizonte do mar folgados no 1o Octante (x,y,z >= 0)
    static Vec3 octantCenterOffset() { return {500.0f, 0.0f, 800.0f}; }

    // Visao geral padrao da praia em perspectiva
    void setBeachOverview() {
        Vec3 off = octantCenterOffset();
        projection = ProjectionType::Perspective;
        eye = Vec3{8.0f, 4.0f, 20.0f} + off;
        at  = Vec3{8.0f, 2.0f, 8.0f}  + off;
        setUpPoint(Vec3{8.0f, 5.0f, 20.0f} + off);
        d = 2.0f; xmin = -1.3f; xmax = 1.3f; ymin = -1.3f; ymax = 1.3f;
    }

    void setVanishingPoints1() {
        Vec3 off = octantCenterOffset();
        projection = ProjectionType::Perspective;
        at  = Vec3{6.1f, 1.55f, 12.8f} + off;
        eye = Vec3{6.1f, 1.55f, 18.5f} + off;
        setUpPoint(Vec3{6.1f, 2.55f, 18.5f} + off);
        d = 2.0f; xmin = -1.3f; xmax = 1.3f; ymin = -1.3f; ymax = 1.3f;
    }

    void setVanishingPoints2() {
        Vec3 off = octantCenterOffset();
        projection = ProjectionType::Perspective;
        at  = Vec3{6.8f, 1.55f, 12.8f} + off;
        eye = Vec3{2.8f, 1.55f, 17.5f} + off;
        setUpPoint(Vec3{2.8f, 2.55f, 17.5f} + off);
        d = 2.0f; xmin = -1.3f; xmax = 1.3f; ymin = -1.3f; ymax = 1.3f;
    }

    void setVanishingPoints3() {
        Vec3 off = octantCenterOffset();
        projection = ProjectionType::Perspective;
        at  = Vec3{6.5f, 0.8f, 12.8f} + off;
        eye = Vec3{3.2f, 5.2f, 16.5f} + off;
        setUpPoint(Vec3{3.2f, 6.2f, 16.5f} + off);
        d = 2.0f; xmin = -1.3f; xmax = 1.3f; ymin = -1.3f; ymax = 1.3f;
    }

    // Monta a base ortonormal (u, v, w) da camera (Secao 4.1 do PDF)
    void computeBasis(Vec3& u, Vec3& v, Vec3& w) const {
        Vec3 vup = useUpPoint ? (upPoint - eye) : up;
        w = normalize(eye - at);        
        u = normalize(cross(vup, w));     
        v = cross(w, u);                  
    }

    Ray generateRay(float px, float py, int W, int H) const {
        Vec3 u, v, w;
        computeBasis(u, v, w);

        
        float xc = xmin + (px / W) * (xmax - xmin);
        float yc = ymax - (py / H) * (ymax - ymin); // linha 0 no topo

        // Ponto P_LC na janela de projecao (plano z_cam = -d no mundo)
        Vec3 P_LC = eye + u * xc + v * yc - w * d;

        if (projection == ProjectionType::Orthographic) {
            return {P_LC, -w};
        }

        if (projection == ProjectionType::ObliqueCabinet || projection == ProjectionType::ObliqueCavalier) {
            float alpha = (projection == ProjectionType::ObliqueCabinet) ? 0.5f : 1.0f;
            float phi = radians(obliqueAngleDeg);
            Vec3 dir = normalize(u * (-alpha * std::cos(phi)) + v * (-alpha * std::sin(phi)) - w);
            return {P_LC, dir};
        }

        // Projecao Perspectiva: raio parte de Eye e passa por P_LC
        Vec3 dir = normalize(P_LC - eye);
        return {eye, dir};
    }
};