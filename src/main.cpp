#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "renderer.h"
#include "beach_scene.h"

#ifdef USE_GUI
#include "gui.h"
#endif
#ifdef USE_SDL
#include <SDL2/SDL.h>
#endif

static void writePPM(const std::string& path, const std::vector<uint8_t>& img, int W, int H) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) { std::perror("fopen"); return; }
    std::fprintf(f, "P6\n%d %d\n255\n", W, H);
    std::fwrite(img.data(), 1, img.size(), f);
    std::fclose(f);
}

int main(int argc, char** argv) {
    RenderSettings cfg;
    std::string out = "saida.ppm";
    bool useSDL = false;
    bool useGUI = true;

    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-w") && i + 1 < argc) cfg.width = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-h") && i + 1 < argc) cfg.height = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-aa") && i + 1 < argc) cfg.aa = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-o") && i + 1 < argc) out = argv[++i];
        else if (!std::strcmp(argv[i], "--no-shadows")) cfg.shadows = false;
        else if (!std::strcmp(argv[i], "--no-gui")) useGUI = false;
        else if (!std::strcmp(argv[i], "--sdl")) useSDL = true;
    }

    // 1. Monta o cenario completo da praia no 1o octante (objetos, materiais, luzes e camera)
    Scene scene;
    Camera cam;
    buildBeachScene(scene, cam, cfg);

    // 2. Renderiza imagem inicial em PPM e valida o Pick no terminal
    Renderer renderer(scene, cfg);
    auto img = renderer.render(cam);
    writePPM(out, img, cfg.width, cfg.height);
    std::printf("Imagem %dx%d (aa=%dx%d, sombras=%s) salva em %s\n", cfg.width, cfg.height,
                cfg.aa, cfg.aa, cfg.shadows ? "on" : "off", out.c_str());

    HitRecord pickHit;
    if (renderer.pickInfo(cam, cfg.width / 2, cfg.height / 2, pickHit) && pickHit.pickedObject) {
        std::printf("Teste PICK no centro (%d, %d) -> Objeto: '%s' | t=%.2f | Ponto=(%.2f, %.2f, %.2f)\n",
                    cfg.width / 2, cfg.height / 2, pickHit.pickedObject->name.c_str(),
                    pickHit.t, pickHit.point.x, pickHit.point.y, pickHit.point.z);
    }

    // 3. Abre a interface grafica interativa (Dear ImGui + OpenGL)
#ifdef USE_GUI
    if (useGUI && !useSDL) {
        return runGUI(scene, cam, renderer, out);
    }
#endif

#ifdef USE_SDL
    if (useSDL) {
        SDL_Init(SDL_INIT_VIDEO);
        SDL_Window* win = SDL_CreateWindow("Ray Casting", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                           cfg.width, cfg.height, 0);
        SDL_Renderer* sr = SDL_CreateRenderer(win, -1, 0);
        SDL_Texture* tex = SDL_CreateTexture(sr, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STATIC,
                                             cfg.width, cfg.height);
        SDL_UpdateTexture(tex, nullptr, img.data(), cfg.width * 3);
        SDL_RenderCopy(sr, tex, nullptr, nullptr); SDL_RenderPresent(sr);
        bool run = true;
        SDL_Event e;
        while (run && SDL_WaitEvent(&e)) {
            if (e.type == SDL_QUIT) run = false;
            else if (e.type == SDL_MOUSEBUTTONDOWN) {
                const void* o = renderer.pick(cam, e.button.x, e.button.y);
                std::printf("pick (%d,%d) -> %p\n", e.button.x, e.button.y, o);
            }
            SDL_RenderCopy(sr, tex, nullptr, nullptr); SDL_RenderPresent(sr);
        }
        SDL_DestroyWindow(win);
        SDL_Quit();
    }
#else
    if (useSDL) std::fprintf(stderr, "Compilado sem SDL2; use -DUSE_SDL=ON no CMake.\n");
#endif
    return 0;
}
