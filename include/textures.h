#pragma once
#include <cmath>
#include <vector>
#include <fstream>
#include <iostream>
#include <string>
#include <algorithm>
#include "material.h"
#include "linear_algebra.h"

// ============================================================================
// MODULO DE TEXTURAS DE IMAGEM PPM (Item 1.3.3)
// ============================================================================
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

    Vec3 diffuseAt(float u, float v) const override {
        if (pixels.empty()) return Vec3(0.5f);
        float u_repeat = std::fmod(u * scale, 1.0f);
        float v_repeat = std::fmod(v * scale, 1.0f);
        if (u_repeat < 0.0f) u_repeat += 1.0f;
        if (v_repeat < 0.0f) v_repeat += 1.0f;

        int x = std::max(0, std::min(width - 1, int(u_repeat * width)));
        int y = std::max(0, std::min(height - 1, int(v_repeat * height)));
        return pixels[y * width + x];
    }
};
