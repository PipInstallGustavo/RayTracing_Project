#pragma once
#include <vector>
#include <cstdint>
#include "scene.h"
#include "camera.h"

struct RenderSettings {
    int   width = 500, height = 500;
    int   aa = 1;                 // subamostras por eixo (aa*aa raios por pixel)
    bool  shadows = true;
    bool  gamma = true;
    float shadowBias = 1e-3f;
    glm::vec3  background{0.05f, 0.06f, 0.10f};
    const Material* backgroundTexture = nullptr;
};

class Renderer {
public:
    Renderer(const Scene& s, RenderSettings cfg) : scene(s), cfg(cfg) {}

    // Gera a imagem: buffer RGB (3 bytes/pixel), linha 0 no topo.
    std::vector<uint8_t> render(const Camera& cam) const;

    // Cor de um raio (ray casting: UM raio primario + raios de sombra).
    glm::vec3 trace(const Ray& ray) const;

    // Util para o PICK (Parte 3): objeto atingido pelo pixel (px,py), ou nullptr.
    const void* pick(const Camera& cam, int px, int py) const;
    bool pickInfo(const Camera& cam, int px, int py, HitRecord& outHit) const;

    RenderSettings& settings() { return cfg; }

private:
    glm::vec3 shade(const HitRecord& hit, const Ray& ray) const;
    bool inShadow(const glm::vec3& P, const glm::vec3& N, const glm::vec3& L, float dist) const;

    const Scene& scene;
    RenderSettings cfg;
};
