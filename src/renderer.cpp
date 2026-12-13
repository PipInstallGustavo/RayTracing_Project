#include "renderer.h"
#include <cmath>

bool Renderer::inShadow(const Vec3& P, const Vec3& N, const Vec3& L, float dist) const {
    // Shadow ray: sai do ponto (deslocado pela normal para evitar "shadow acne") em direcao a luz; qualquer objeto antes da luz => ponto na sombra.
    Ray s{P + N * cfg.shadowBias, L};
    return scene.anyHit(s, 1e-4f, dist - cfg.shadowBias);
}

Vec3 Renderer::shade(const HitRecord& h, const Ray& ray) const {
    const Material& m = *h.material;
    const Vec3 kd = m.diffuseAt(h.u, h.v);
    const Vec3 V = -ray.dir;
    const Vec3 N = h.normal;
    Vec3 color{0, 0, 0};

    for (const Light& l : scene.lights) {
        if (!l.enabled) continue;

        // Ambiente: independe de posicao, direcao e sombras.
        if (l.type == LightType::Ambient) {
            color += (l.color * l.intensity) * kd * m.ka;
            continue;
        }

        Vec3 L, radiance; float dist;
        if (!l.sample(h.point, L, dist, radiance)) continue;

        float ndl = glm::dot(N, L);
        if (ndl <= 0.0f) continue;                       // face de costas para a luz
        if (cfg.shadows && inShadow(h.point, N, L, dist)) continue;

        // Phong: difusa (Lambert) + especular
        Vec3 diffuse = kd * ndl;
        Vec3 R = reflect(-L, N);
        float rv = std::max(glm::dot(R, V), 0.0f);
        Vec3 specular = m.ks * std::pow(rv, m.shininess);

        color += (diffuse + specular) * radiance;
    }
    return color;
}

// Vec3 Renderer::trace(const Ray& ray) const {
//     HitRecord hit;
//     if (!scene.closestHit(ray, 1e-4f, std::numeric_limits<float>::infinity(), hit))
//         return cfg.background;
//     return shade(hit, ray);
// }

Vec3 Renderer::trace(const Ray& ray) const {
    HitRecord hit;
    if (!scene.closestHit(ray, 1e-4f, std::numeric_limits<float>::infinity(), hit)) {
        if (cfg.backgroundTexture) {
            Vec3 d = glm::normalize(ray.dir);
            // Mapeia a direção do raio (hemisfério superior) para coordenadas (u, v) de 0 a 1
            float u = 0.5f + std::atan2(d.z, d.x) / (2.0f * 3.14159265f);
            float dy = std::max(0.0f, std::min(1.0f, d.y));
            float v = 1.0f - (std::asin(dy) / (3.14159265f * 0.5f));
            return cfg.backgroundTexture->diffuseAt(u, v);
        }
        return cfg.background;
    }
    return shade(hit, ray);
}

const void* Renderer::pick(const Camera& cam, int px, int py) const {
    Ray r = cam.generateRay(px + 0.5f, py + 0.5f, cfg.width, cfg.height);
    HitRecord hit;
    if (scene.closestHit(r, 1e-4f, std::numeric_limits<float>::infinity(), hit)) return hit.object;
    return nullptr;
}

bool Renderer::pickInfo(const Camera& cam, int px, int py, HitRecord& outHit) const {
    Ray r = cam.generateRay(px + 0.5f, py + 0.5f, cfg.width, cfg.height);
    return scene.closestHit(r, 1e-4f, std::numeric_limits<float>::infinity(), outHit);
}

std::vector<uint8_t> Renderer::render(const Camera& cam) const {
    const int W = cfg.width, H = cfg.height, n = std::max(1, cfg.aa);
    std::vector<uint8_t> img(size_t(W) * H * 3);

    #pragma omp parallel for schedule(dynamic, 4)
    for (int j = 0; j < H; ++j) {
        for (int i = 0; i < W; ++i) {
            Vec3 acc{0, 0, 0};
            for (int sy = 0; sy < n; ++sy)
                for (int sx = 0; sx < n; ++sx) {
                    float px = i + (sx + 0.5f) / n;   // supersampling em grade regular
                    float py = j + (sy + 0.5f) / n;
                    acc += trace(cam.generateRay(px, py, W, H));
                }
            Vec3 c = acc / float(n * n);
            float r = clamp01(c.x), g = clamp01(c.y), b = clamp01(c.z);
            if (cfg.gamma) { r = std::pow(r, 1 / 2.2f); g = std::pow(g, 1 / 2.2f); b = std::pow(b, 1 / 2.2f); }
            size_t k = (size_t(j) * W + i) * 3;
            img[k] = uint8_t(r * 255.0f + 0.5f);
            img[k + 1] = uint8_t(g * 255.0f + 0.5f);
            img[k + 2] = uint8_t(b * 255.0f + 0.5f);
        }
    }
    return img;
}
