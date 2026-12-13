#pragma once
// -------------------------------------------------------------------------------
// OBJETOS DE DEMONSTRACAO (placeholders). Servem apenas para testar o
// renderizador sem depender do codigo de quem fizer a parte 1. No projeto final,
// substitua por esfera/cilindro/cone/malha reais que implementem Hittable.
// -------------------------------------------------------------------------------
#include <cmath>
#include "hittable.h"
#include <vector>
#include <fstream>
#include <iostream>
#include <string>
#include "my_math.h"


struct CheckerMaterial : Material {
    Vec3 c1{0.9f, 0.9f, 0.9f}, c2{0.15f, 0.15f, 0.2f};
    float size = 1.0f;
    Vec3 diffuseAt(float u, float v) const override {
        int s = int(std::floor(u / size)) + int(std::floor(v / size));
        return (s & 1) ? c1 : c2;
    }
};

struct SandMaterial : Material {
    Vec3 diffuseAt(float u, float v) const override {
        // Cria uma textura granulosa simples com senos e cossenos
        float noise = std::sin(u * 50.0f) * std::cos(v * 50.0f) * 0.1f;
        noise += std::sin(u * 150.0f) * std::cos(v * 150.0f) * 0.05f;
        
        // Cor base da areia (bege/dourado claro)
        Vec3 sandColor{0.85f, 0.75f, 0.55f}; 
        return sandColor + Vec3(noise);
    }
};

struct DemoSphere : Hittable {
    Vec3 c; float r; const Material* mat;
    DemoSphere(Vec3 c, float r, const Material* m) : c(c), r(r), mat(m) {}
    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        Vec3 oc = ray.origin - c;
        float b = dot(oc, ray.dir), cc = dot(oc, oc) - r * r;
        float disc = b * b - cc;
        if (disc < 0) return false;
        float sq = std::sqrt(disc);
        float t = -b - sq;
        if (t < tmin || t > tmax) { t = -b + sq; if (t < tmin || t > tmax) return false; }
        rec.t = t; rec.point = ray.at(t);
        Vec3 n = (rec.point - c) / r;
        rec.normal = dot(n, ray.dir) < 0 ? n : -n;
        rec.u = 0.5f + std::atan2(n.z, n.x) / (2 * 3.14159265f);
        rec.v = 0.5f - std::asin(n.y) / 3.14159265f;
        rec.material = mat; rec.object = this;
        return true;
    }
};

// Quadrado horizontal em y = h, cobrindo [0,size] x [0,size] (primeiro octante).
struct DemoFloor : Hittable {
    float h, size; const Material* mat;
    DemoFloor(float h, float size, const Material* m) : h(h), size(size), mat(m) {}
    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        if (std::fabs(ray.dir.y) < 1e-8f) return false;
        float t = (h - ray.origin.y) / ray.dir.y;
        if (t < tmin || t > tmax) return false;
        Vec3 p = ray.at(t);
        if (p.x < 0 || p.x > size || p.z < 0 || p.z > size) return false;
        rec.t = t; rec.point = p; rec.normal = Vec3(0, 1, 0);
        rec.u = p.x; 
        rec.v = p.z; 
        rec.material = mat; rec.object = this;
        return true;
    }
};

// --- CILINDRO ---
struct Cylinder : Hittable {
    Vec3 center; 
    float radius, height; 
    const Material* mat;

    Cylinder(Vec3 c, float r, float h, const Material* m) 
        : center(c), radius(r), height(h), mat(m) {}

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        bool hitAnything = false;
        float closestT = tmax;

        // 1. Corpo do cilindro
        float a = ray.dir.x * ray.dir.x + ray.dir.z * ray.dir.z;
        float b = 2.0f * (ray.dir.x * (ray.origin.x - center.x) + ray.dir.z * (ray.origin.z - center.z));
        float c = (ray.origin.x - center.x) * (ray.origin.x - center.x) + 
                  (ray.origin.z - center.z) * (ray.origin.z - center.z) - radius * radius;
        
        float disc = b * b - 4 * a * c;
        if (disc > 0 && std::fabs(a) > 1e-8f) {
            float t = (-b - std::sqrt(disc)) / (2.0f * a);
            if (t < tmin) t = (-b + std::sqrt(disc)) / (2.0f * a);
            
            if (t > tmin && t < closestT) {
                float y = ray.origin.y + t * ray.dir.y;
                if (y >= center.y && y <= center.y + height) {
                    closestT = t; hitAnything = true;
                    rec.t = t; rec.point = ray.at(t);
                    Vec3 n((rec.point.x - center.x) / radius, 0, (rec.point.z - center.z) / radius);
                    rec.normal = dot(n, ray.dir) < 0 ? n : -n;
                    rec.u = std::atan2(n.z, n.x) / (2 * 3.14159f);
                    rec.v = (y - center.y) / height;
                    rec.material = mat; rec.object = this;
                }
            }
        }

        // 2. Tampas
        if (std::fabs(ray.dir.y) > 1e-8f) {
            for (int i = 0; i < 2; ++i) {
                float yPlane = center.y + i * height;
                float t = (yPlane - ray.origin.y) / ray.dir.y;
                if (t > tmin && t < closestT) {
                    Vec3 p = ray.at(t);
                    float dx = p.x - center.x, dz = p.z - center.z;
                    if (dx * dx + dz * dz <= radius * radius) {
                        closestT = t; hitAnything = true;
                        rec.t = t; rec.point = p;
                        rec.normal = Vec3(0, i == 0 ? -1.0f : 1.0f, 0);
                        rec.u = dx / (2 * radius); rec.v = dz / (2 * radius);
                        rec.material = mat; rec.object = this;
                    }
                }
            }
        }
        return hitAnything;
    }
};

// --- CONE ---
// Base em (cx, cy, cz), apontando para BAIXO no eixo Y.
struct Cone : Hittable {
    Vec3 baseCenter; 
    float radius, height; 
    const Material* mat;

    Cone(Vec3 base, float r, float h, const Material* m) 
        : baseCenter(base), radius(r), height(h), mat(m) {}

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        bool hitAnything = false;
        float closestT = tmax;

        // 1. Corpo do cone (agora apontando para baixo: y diminui)
        Vec3 co = ray.origin - baseCenter;
        float k = radius / height;
        // O sinal de k*k*dir.y*dir.y muda para positivo para inverter
        float a = ray.dir.x * ray.dir.x + ray.dir.z * ray.dir.z - k * k * ray.dir.y * ray.dir.y;
        float b = 2.0f * (co.x * ray.dir.x + co.z * ray.dir.z - k * k * co.y * ray.dir.y);
        float c = co.x * co.x + co.z * co.z - k * k * co.y * co.y;

        float disc = b * b - 4 * a * c;
        if (disc > 0 && std::fabs(a) > 1e-8f) {
            float t = (-b - std::sqrt(disc)) / (2.0f * a);
            if (t < tmin) t = (-b + std::sqrt(disc)) / (2.0f * a);
            
            if (t > tmin && t < closestT) {
                float y = co.y + t * ray.dir.y;
                // Como o cone aponta para baixo, ele vai de 0 até -height
                if (y <= 0 && y >= -height) {
                    closestT = t; hitAnything = true;
                    rec.t = t; rec.point = ray.at(t);
                    Vec3 p = rec.point - baseCenter;
                    // A normal muda de sinal no y para apontar para fora
                    Vec3 n = normalize(Vec3(p.x, -radius, p.z));
                    rec.normal = dot(n, ray.dir) < 0 ? n : -n;
                    rec.u = std::atan2(n.z, n.x) / (2 * 3.14159f);
                    rec.v = -y / height;
                    rec.material = mat; rec.object = this;
                }
            }
        }

        // 2. Tampa da base (agora no topo, y = 0)
        if (std::fabs(ray.dir.y) > 1e-8f) {
            float t = (baseCenter.y - ray.origin.y) / ray.dir.y;
            if (t > tmin && t < closestT) {
                Vec3 p = ray.at(t);
                float dx = p.x - baseCenter.x, dz = p.z - baseCenter.z;
                if (dx * dx + dz * dz <= radius * radius) {
                    closestT = t; hitAnything = true;
                    rec.t = t; rec.point = p; 
                    // A tampa agora aponta para cima (normal positiva no y)
                    rec.normal = Vec3(0, 1, 0);
                    rec.u = dx / (2 * radius); rec.v = dz / (2 * radius);
                    rec.material = mat; rec.object = this;
                }
            }
        }
        return hitAnything;
    }
};

// --- MALHA (TRIÂNGULOS) ---
struct Triangle : Hittable {
    Vec3 v0, v1, v2;
    const Material* mat;

    Triangle(Vec3 a, Vec3 b, Vec3 c, const Material* m) 
        : v0(a), v1(b), v2(c), mat(m) {}

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        // Algoritmo de Möller–Trumbore para intersecção raio-triângulo
        Vec3 edge1 = v1 - v0;
        Vec3 edge2 = v2 - v0;
        Vec3 h = cross(ray.dir, edge2);
        float a = dot(edge1, h);
        
        if (a > -1e-8f && a < 1e-8f) return false; // Raio paralelo ao triângulo
        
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
            // Garante que a normal aponte contra o raio
            if (dot(rec.normal, ray.dir) > 0) rec.normal = -rec.normal;
            
            // Coordenadas de textura simples baseadas na posição
            rec.u = u; rec.v = v;
            rec.material = mat; rec.object = this;
            return true;
        }
        return false;
    }
};

// --- MALHA (Agrupamento de Triângulos) ---
struct Mesh : Hittable {
    std::vector<Triangle> triangles;
    const Material* mat;

    Mesh(const Material* m) : mat(m) {}

    // Método auxiliar para adicionar faces
    void addTriangle(Vec3 a, Vec3 b, Vec3 c) {
        triangles.emplace_back(a, b, c, mat);
    }

    // Método para criar uma pirâmide (útil para o castelo!)
    void makePyramid(Vec3 baseCenter, float size, float height) {
        Vec3 v0 = baseCenter + Vec3(-size, 0, -size);
        Vec3 v1 = baseCenter + Vec3( size, 0, -size);
        Vec3 v2 = baseCenter + Vec3( size, 0,  size);
        Vec3 v3 = baseCenter + Vec3(-size, 0,  size);
        Vec3 top = baseCenter + Vec3(0, height, 0);

        // Base
        addTriangle(v0, v2, v1);
        addTriangle(v0, v3, v2);
        // Lados
        addTriangle(v0, v1, top);
        addTriangle(v1, v2, top);
        addTriangle(v2, v3, top);
        addTriangle(v3, v0, top);
    }
    
    // Cria um cone perfeito feito de triângulos (sem tampas bugadas)
    void makeCone(Vec3 baseCenter, float radius, float height, int segments = 20) {
        Vec3 top = baseCenter + Vec3(0, height, 0);
        for (int i = 0; i < segments; ++i) {
            float theta1 = (float)i / segments * 2.0f * 3.14159265f;
            float theta2 = (float)(i + 1) / segments * 2.0f * 3.14159265f;
            
            Vec3 p1 = baseCenter + Vec3(radius * std::cos(theta1), 0, radius * std::sin(theta1));
            Vec3 p2 = baseCenter + Vec3(radius * std::cos(theta2), 0, radius * std::sin(theta2));
            
            // Adiciona o triângulo lateral (p1, p2, top)
            // A ordem dos vértices define a normal
            addTriangle(p2, p1, top); 
            
            // Opcional: Adicionar a base (se quiser que o chapéu seja fechado embaixo)
            // addTriangle(baseCenter, p1, p2); 
        }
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

// --- OBJETO TRANSFORMADO ---
struct TransformedObject : Hittable {
    std::unique_ptr<Hittable> object;
    Mat4 transform;
    Mat4 inverseTransform;
    Mat4 normalMatrix;

    TransformedObject(std::unique_ptr<Hittable> obj, const Mat4& t) 
        : object(std::move(obj)), transform(t) {
        // Usa a nossa função de inversa
        inverseTransform = my_inverse(transform);
        
        // A matriz de normais é a transposta da inversa
        // Como a nossa Mat4 já serve para as normais, não precisamos converter para mat3
        normalMatrix = my_transpose(inverseTransform);
    }

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        // Transforma o raio para o espaço local do objeto
        // Usamos a nossa matriz Mat4 multiplicada pelo Vec3 (que já assume w=1.0 internamente)
        /*
        Vec3 localOrigin = inverseTransform * ray.origin;
        Vec3 localDir = inverseTransform * ray.dir; // Para direções, o w é 0, mas a nossa Mat4 já lida com isso na multiplicação padrão (ou podemos normalizar depois)
        */
        Vec3 localOrigin = transformPoint(inverseTransform, ray.origin);
        Vec3 localDir = transformDirection(inverseTransform, ray.dir);
        // Normaliza o raio local (necessário para a distância 't' ficar certa)
        float len = length(localDir);
        localDir = localDir / len;

        Ray localRay{localOrigin, localDir};
        HitRecord localRec;

        if (object->intersect(localRay, tmin * len, tmax * len, localRec)) {
            // Transforma o ponto de volta para o espaço do mundo

            //rec.point = transform * localRec.point;
            rec.point = transformPoint(transform, localRec.point);
            
            // Transforma a normal e normaliza
            //Vec3 n = normalMatrix * localRec.normal;
            Vec3 n = transformDirection(normalMatrix, localRec.normal);
            if (length(n) > 1e-6f) {
                rec.normal = normalize(n);
            } else {
                rec.normal = Vec3(0, 1, 0);
            }
            
            rec.t = localRec.t / len; 
            
            rec.u = localRec.u; rec.v = localRec.v;
            rec.material = localRec.material;
            rec.object = object.get();
            return true;
        }
        return false;
    }
};

// --- PLANO INFINITO (Perfeito para o mar) ---
struct InfinitePlane : Hittable {
    Vec3 normal;
    float d; // distância da origem
    const Material* mat;

    InfinitePlane(Vec3 n, float d, const Material* m) : normal(n), d(d), mat(m) {}

    bool intersect(const Ray& ray, float tmin, float tmax, HitRecord& rec) const override {
        float denom = dot(normal, ray.dir);
        if (std::fabs(denom) < 1e-8f) return false; // Raio paralelo ao plano
        
        float t = (d - dot(normal, ray.origin)) / denom;
        if (t < tmin || t > tmax) return false;
        
        rec.t = t;
        rec.point = ray.at(t);
        rec.normal = normal;
        rec.material = mat;
        rec.object = this;
        // Coordenadas de textura simples (baseadas na posição no mundo)
        rec.u = rec.point.x * 0.1f;
        rec.v = rec.point.z * 0.1f;
        return true;
    }
};

struct ImageTextureMaterial : Material {
    std::vector<Vec3> pixels;
    int width = 0, height = 0;
    float scale = 1.0f; 

    ImageTextureMaterial(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Erro: Nao foi possivel abrir a textura " << filename << std::endl;
            return;
        }
        std::string format;
        file >> format;
        if (format != "P3") {
            std::cerr << "Erro: Apenas formato P3 (ASCII PPM) suportado." << std::endl;
            return;
        }
        int maxVal;
        file >> width >> height >> maxVal;
        pixels.resize(width * height);
        for (int i = 0; i < width * height; ++i) {
            float r, g, b;
            file >> r >> g >> b;
            pixels[i] = Vec3(r / maxVal, g / maxVal, b / maxVal);
        }
        file.close();
        std::cout << "Textura carregada: " << filename << " (" << width << "x" << height << ")" << std::endl;
    }
    /*
    Vec3 diffuseAt(float u, float v) const override {
        if (pixels.empty()) return Vec3(0.5f);
        int x = std::max(0, std::min(width - 1, int(u * width)));
        int y = std::max(0, std::min(height - 1, int(v * height)));
        return pixels[y * width + x];
    }
    */
    Vec3 diffuseAt(float u, float v) const override {
        if (pixels.empty()) return Vec3(0.5f);
        
        // Escala a textura: 0.1 significa que 10 unidades do mundo = 1 imagem inteira
        
        // Pega apenas a parte fracionária (ex: 2.35 vira 0.35)
        float u_repeat = std::fmod(u * scale, 1.0f);
        float v_repeat = std::fmod(v * scale, 1.0f);
        
        // Garante que não fique negativo (por causa da areia movida para -30)
        if (u_repeat < 0) u_repeat += 1.0f;
        if (v_repeat < 0) v_repeat += 1.0f;

        int x = std::max(0, std::min(width - 1, int(u_repeat * width)));
        int y = std::max(0, std::min(height - 1, int(v_repeat * height)));
        return pixels[y * width + x];
    }
};