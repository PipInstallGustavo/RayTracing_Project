#include "gui.h"
#include <algorithm>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

static const char* nomeLuz(LightType t) {
    switch (t) {
        case LightType::Ambient:     return "Luz Ambiente";
        case LightType::Point:       return "Luz Pontual";
        case LightType::Directional: return "Luz Direcional";
        case LightType::Spot:        return "Luz Spot";
    }
    return "Luz";
}

int runGUI(Scene& scene, Camera& cam, Renderer& renderer, const std::string& /*outputPPMPath*/) {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(920, 560, "Ray Casting - CG I (UFC)", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    // Cria textura OpenGL para exibir os pixels do Ray Caster
    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    RenderSettings& cfg = renderer.settings();
    bool needsRender = true;
    bool hasPick = false;
    int pickX = 0, pickY = 0;
    HitRecord pickHit;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // Re-renderiza a imagem somente quando algum controle muda
        if (needsRender) {
            auto img = renderer.render(cam);
            glBindTexture(GL_TEXTURE_2D, texId);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, cfg.width, cfg.height, 0, GL_RGB, GL_UNSIGNED_BYTE, img.data());
            needsRender = false;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // --- ESQUERDA: Imagem 500x500 + Clique de PICK ---
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(520, 540), ImGuiCond_Always);
        ImGui::Begin("Cena (Clique para Pick)", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

        ImGui::Image((ImTextureID)(uintptr_t)texId, ImVec2(500, 500));
        ImVec2 imgMin = ImGui::GetItemRectMin();

        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            ImVec2 mp = ImGui::GetMousePos();
            pickX = std::clamp(int(((mp.x - imgMin.x) / 500.0f) * cfg.width),  0, cfg.width - 1);
            pickY = std::clamp(int(((mp.y - imgMin.y) / 500.0f) * cfg.height), 0, cfg.height - 1);
            hasPick = renderer.pickInfo(cam, pickX, pickY, pickHit);
        }

        if (hasPick && pickHit.pickedObject) {
            float sx = imgMin.x + (pickX / float(cfg.width)) * 500.0f;
            float sy = imgMin.y + (pickY / float(cfg.height)) * 500.0f;
            ImGui::GetWindowDrawList()->AddCircle(ImVec2(sx, sy), 7.0f, IM_COL32(255, 230, 0, 255), 16, 2.0f);
        }
        ImGui::End();

        // --- DIREITA: Painel enxuto so com os requisitos do trabalho ---
        ImGui::SetNextWindowPos(ImVec2(540, 10), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(370, 540), ImGuiCond_Always);
        ImGui::Begin("Controles", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

        bool changed = false;

        // 1. Pick
        ImGui::SeparatorText("Pick (Clique na imagem)");
        if (hasPick && pickHit.pickedObject) {
            ImGui::TextColored(ImVec4(1, 0.9f, 0.2f, 1), "Objeto: %s", pickHit.pickedObject->name.c_str());
            ImGui::Text("Ponto: (%.2f, %.2f, %.2f) | t=%.2f", pickHit.point.x, pickHit.point.y, pickHit.point.z, pickHit.t);
            changed |= ImGui::Checkbox("Visivel", &pickHit.pickedObject->visible);
        } else {
            ImGui::TextDisabled("Nenhum objeto selecionado.");
        }

        // 2. Projecoes e Pontos de Fuga
        ImGui::SeparatorText("Projecoes");
        int p = static_cast<int>(cam.projection);
        auto setProj = [&](ProjectionType novo, float jan) {
            cam.projection = novo;
            cam.xmin = -jan; cam.xmax = jan; cam.ymin = -jan; cam.ymax = jan;
            changed = true;
        };
        if (ImGui::RadioButton("Perspectiva",      &p, 0)) setProj(ProjectionType::Perspective, 1.3f);
        ImGui::SameLine();
        if (ImGui::RadioButton("Ortografica",      &p, 1)) setProj(ProjectionType::Orthographic, 6.5f);
        if (ImGui::RadioButton("Obliqua Cabinet",  &p, 2)) setProj(ProjectionType::ObliqueCabinet, 6.5f);
        ImGui::SameLine();
        if (ImGui::RadioButton("Obliqua Cavalier", &p, 3)) setProj(ProjectionType::ObliqueCavalier, 6.5f);

        if (cam.projection == ProjectionType::ObliqueCabinet || cam.projection == ProjectionType::ObliqueCavalier) {
            changed |= ImGui::SliderFloat("Angulo phi", &cam.obliqueAngleDeg, 0.0f, 360.0f);
        }

        if (ImGui::Button("Praia"))    { cam.setBeachOverview();    changed = true; } ImGui::SameLine();
        if (ImGui::Button("1 Fuga"))   { cam.setVanishingPoints1(); changed = true; } ImGui::SameLine();
        if (ImGui::Button("2 Fugas"))  { cam.setVanishingPoints2(); changed = true; } ImGui::SameLine();
        if (ImGui::Button("3+ Fugas")) { cam.setVanishingPoints3(); changed = true; }

        // 3. Camera e Zoom
        ImGui::SeparatorText("Camera e Zoom");
        if (ImGui::Button("Zoom +")) { cam.zoomIn(0.75f);  changed = true; }
        ImGui::SameLine();
        if (ImGui::Button("Zoom -")) { cam.zoomOut(1.33f); changed = true; }

        changed |= ImGui::DragFloat3("Eye",      &cam.eye.x, 0.1f);
        changed |= ImGui::DragFloat3("At",       &cam.at.x, 0.1f);
        changed |= ImGui::DragFloat3("Up Point", &cam.upPoint.x, 0.1f);
        changed |= ImGui::SliderFloat("Dist. d", &cam.d, 0.3f, 8.0f);
        changed |= ImGui::DragFloat2("xmin/xmax", &cam.xmin, 0.05f);
        changed |= ImGui::DragFloat2("ymin/ymax", &cam.ymin, 0.05f);

        // 4. Luzes e Sombras
        ImGui::SeparatorText("Luzes e Sombras");
        changed |= ImGui::Checkbox("Sombras", &cfg.shadows);
        ImGui::SameLine();
        changed |= ImGui::SliderInt("AA", &cfg.aa, 1, 3);

        for (size_t i = 0; i < scene.lights.size(); ++i) {
            ImGui::PushID(int(i));
            changed |= ImGui::Checkbox(nomeLuz(scene.lights[i].type), &scene.lights[i].enabled);
            if (i % 2 == 0 && i + 1 < scene.lights.size()) ImGui::SameLine();
            ImGui::PopID();
        }

        if (changed) needsRender = true;
        ImGui::End();

        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.12f, 0.13f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    glDeleteTextures(1, &texId);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
