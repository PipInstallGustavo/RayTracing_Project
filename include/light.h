#pragma once
#include <cmath>
#include <limits>
#include "math_utils.h"

enum class LightType { Ambient, Point, Directional, Spot };

struct Light {
    LightType type = LightType::Point;
    glm::vec3  color{1, 1, 1};
    float intensity = 1.0f;
    glm::vec3  position{0.0f, 0.0f, 0.0f};               // Point, Spot
    glm::vec3  direction{0, -1, 0};      // Directional: sentido de propagacao; Spot: eixo do cone
    float innerCos = 1.0f;          // Spot: cos do angulo interno (intensidade total)
    float outerCos = 0.0f;          // Spot: cos do angulo externo (intensidade zero)
    float kc = 1.0f, kl = 0.0f, kq = 0.0f; // atenuacao: 1/(kc + kl*d + kq*d^2)
    bool  enabled = true;

    static Light Ambient(glm::vec3 c, float i = 1.0f) {
        Light l; l.type = LightType::Ambient; l.color = c; l.intensity = i; return l;
    }
    static Light Point(glm::vec3 pos, glm::vec3 c, float i = 1.0f, float kl = 0.0f, float kq = 0.0f) {
        Light l; l.type = LightType::Point; l.position = pos; l.color = c; l.intensity = i;
        l.kl = kl; l.kq = kq; return l;
    }
    static Light Directional(glm::vec3 dir, glm::vec3 c, float i = 1.0f) {
        Light l; l.type = LightType::Directional; l.direction = glm::normalize(dir);
        l.color = c; l.intensity = i; return l;
    }
    static Light Spot(glm::vec3 pos, glm::vec3 dir, float innerDeg, float outerDeg, glm::vec3 c, float i = 1.0f,
                      float kl = 0.0f, float kq = 0.0f) {
        const float rad = 3.14159265358979f / 180.0f;
        Light l; l.type = LightType::Spot; l.position = pos; l.direction = glm::normalize(dir);
        l.innerCos = std::cos(innerDeg * rad); l.outerCos = std::cos(outerDeg * rad);
        l.color = c; l.intensity = i; l.kl = kl; l.kq = kq; return l;
    }

    // Calcula, para o ponto P: direcao unitaria L (de P para a luz), distancia ate a luz
    // (infinita se direcional) e a radiancia incidente. Retorna false se P nao e iluminado.
    bool sample(const glm::vec3& P, glm::vec3& L, float& dist, glm::vec3& radiance) const {
        constexpr float INF = std::numeric_limits<float>::infinity();
        switch (type) {
        case LightType::Ambient: return false; // tratada a parte no shading
        case LightType::Directional:
            L = -direction; dist = INF; radiance = color * intensity; return true;
        case LightType::Point:
        case LightType::Spot: {
            glm::vec3 toLight = position - P;
            dist = glm::length(toLight);
            if (dist <= 1e-6f) return false;
            L = toLight / dist;
            float att = 1.0f / (kc + kl * dist + kq * dist * dist);
            float spot = 1.0f;
            if (type == LightType::Spot) {
                float cosA = glm::dot(-L, direction);            // angulo entre eixo e raio P->luz
                if (cosA <= outerCos) return false;         // fora do cone
                float t = clamp01((cosA - outerCos) / (innerCos - outerCos));
                spot = t * t * (3.0f - 2.0f * t);           // borda suave (smoothstep)
            }
            radiance = color * (intensity * att * spot);
            return true;
        }
        }
        return false;
    }
};
