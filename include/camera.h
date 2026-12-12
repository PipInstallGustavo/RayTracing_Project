#pragma once
// ---------------------------------------------------------------------------
// ACORDO COM QUEM VAI FAZER A PARTE 3: camera minima (Eye, At, Up, d, janela).
// Quem fizer a parte 3 pode trocar a implementacao (zoom, ortografica, obliqua...)
// desde que mantenha o metodo generateRay().
// ---------------------------------------------------------------------------
#include "ray.h"
#include "my_math.h"

/*
struct Camera {
    glm::vec3 eye{0, 0, 10}, at{0, 0, 0}, up{0, 1, 0};
    float d = 2.0f;                                          // distancia focal
    float xmin = -1, xmax = 1, ymin = -1, ymax = 1;          // janela em coords. de camera

    // px, py: posicao continua em pixels (0..W, 0..H); permite subamostragem.
    Ray generateRay(float px, float py, int W, int H) const {
        glm::vec3 w = glm::normalize(eye - at);          // eixo z da camera (aponta para tras)
        glm::vec3 u = glm::normalize(cross(up, w));      // eixo x
        glm::vec3 v = glm::cross(w, u);                  // eixo y
        float x = xmin + (px / W) * (xmax - xmin);
        float y = ymax - (py / H) * (ymax - ymin);   // linha 0 = topo
        glm::vec3 dir = glm::normalize(u * x + v * y - w * d);
        return {eye, dir};
    }
};

*/

struct Camera {
    Vec3 eye{0, 0, 10}, at{0, 0, 0}, up{0, 1, 0};
    float d = 2.0f;
    float xmin = -1, xmax = 1, ymin = -1, ymax = 1;

    Ray generateRay(float px, float py, int W, int H) const {
        Vec3 w = normalize(eye - at);          // eixo z da camera
        Vec3 u = normalize(cross(up, w));      // eixo x
        Vec3 v = cross(w, u);                  // eixo y
        float x = xmin + (px / W) * (xmax - xmin);
        float y = ymax - (py / H) * (ymax - ymin);   // linha 0 = topo
        Vec3 dir = normalize(u * x + v * y - w * d);
        return {eye, dir};
    }
};
