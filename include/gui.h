#pragma once
#include <string>
#include "scene.h"
#include "camera.h"
#include "renderer.h"

// Abre a interface grafica interativa (GLFW + OpenGL + Dear ImGui)
// permitindo controlar Camera, Projecoes, Pontos de Fuga, Luzes, Sombras e PICK ao vivo.
int runGUI(Scene& scene, Camera& cam, Renderer& renderer, const std::string& outputPPMPath = "saida.ppm");
