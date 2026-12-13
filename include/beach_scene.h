#pragma once
#include "scene.h"
#include "camera.h"
#include "renderer.h"

// Monta o cenario tematico completo da praia (materiais, texturas, objetos no 1o octante, luzes e camera)
void buildBeachScene(Scene& scene, Camera& cam, RenderSettings& cfg);
