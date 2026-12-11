#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <memory>
#include "renderer.h"
#include "demo_objects.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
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
    cfg.background = glm::vec3(0.4f, 0.7f, 1.0f);
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-w") && i + 1 < argc) cfg.width = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-h") && i + 1 < argc) cfg.height = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-aa") && i + 1 < argc) cfg.aa = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-o") && i + 1 < argc) out = argv[++i];
        else if (!std::strcmp(argv[i], "--no-shadows")) cfg.shadows = false;
        else if (!std::strcmp(argv[i], "--sdl")) useSDL = true;
    }

    // ---- Materiais (>= 4 distintos) ----
    auto mk = [](glm::vec3 kd, glm::vec3 ks, float ka, float sh) {
    auto m = std::make_unique<Material>(); m->kd = kd; m->ks = ks; m->ka = ka; m->shininess = sh; return m; };
    auto red   = mk({0.85f, 0.15f, 0.12f}, {0.8f, 0.8f, 0.8f}, 0.25f, 64);     // plastico brilhante
    auto blue  = mk({0.15f, 0.30f, 0.85f}, {0.9f, 0.9f, 0.9f}, 0.20f, 200);    // muito polido
    auto green = mk({0.20f, 0.65f, 0.25f}, {0.05f, 0.05f, 0.05f}, 0.25f, 4);   // fosco
    auto gold  = mk({0.90f, 0.70f, 0.20f}, {1.0f, 0.9f, 0.5f}, 0.20f, 100);    // metalico
    auto checker = std::make_unique<CheckerMaterial>(); checker->ks = {0.1f, 0.1f, 0.1f}; checker->ka = 0.25f;
    auto sandMat = std::make_unique<SandMaterial>();
    auto wetSand = mk({0.65f, 0.55f, 0.35f}, {0.1f, 0.1f, 0.1f}, 0.3f, 10);
    sandMat->ks = {0.0f, 0.0f, 0.0f}; // Areia não tem brilho (especular zero)
    sandMat->ka = 0.3f; 
    // Material do Coco (Marrom escuro e fosco)
    auto cocoMat = mk({0.35f, 0.2f, 0.1f}, {0.1f, 0.1f, 0.1f}, 0.2f, 10);
    // 1. Material para o Chão
    auto sandFloorMat = std::make_unique<ImageTextureMaterial>("areia.ppm");
    sandFloorMat->scale = 0.1f; 
    sandFloorMat->ks = {0.0f, 0.0f, 0.0f};
    sandFloorMat->ka = 0.3f;
    
    
    // 2. Material para o Boneco
    auto sandBodyMat = std::make_unique<ImageTextureMaterial>("areia.ppm");
    sandBodyMat->scale = 1.5f; // Antes era 1.5
    sandBodyMat->ks = {0.0f, 0.0f, 0.0f};
    sandBodyMat->ka = 0.3f;
    

    // ---- Cena (tudo no primeiro octante) ----
    Scene scene;

        
    // 1. Chão de areia
    /*
    //scene.add(std::make_unique<DemoFloor>(0.0f, 10.0f, checker.get()));
    //scene.add(std::make_unique<DemoFloor>(0.0f, 100.0f, sandMat.get()));
        // Areia (Movida para a esquerda para cobrir o canto e não aparecer a água)
    auto sandFloor = std::make_unique<DemoFloor>(0.0f, 100.0f, sandMat.get());
    // Move a areia 30 unidades para a esquerda (X=-30) e 30 para trás (Z=-30) para cobrir a quina
    glm::mat4 transformAreia = glm::translate(glm::mat4(1.0f), glm::vec3(-30.0f, 0.0f, -30.0f)); 
    scene.add(std::make_unique<TransformedObject>(std::move(sandFloor), transformAreia));
    */
        // 1. Chão de areia com textura de imagem
    auto sandImgMat = std::make_unique<ImageTextureMaterial>("areia.ppm");
    sandImgMat->ks = {0.0f, 0.0f, 0.0f}; 
    sandImgMat->ka = 0.3f;

    auto sandFloor = std::make_unique<DemoFloor>(0.0f, 100.0f, sandImgMat.get());
    // Move a areia 30 unidades para a esquerda (X=-30) e 30 para trás (Z=-30) para cobrir a quina
    glm::mat4 transformAreia = glm::translate(glm::mat4(1.0f), glm::vec3(-30.0f, 0.0f, -30.0f)); 
    scene.add(std::make_unique<TransformedObject>(std::move(sandFloor), transformAreia));

    //2. Cabeça do boneco
    //scene.add(std::make_unique<DemoSphere>(glm::vec3(10.0f, 4.0f, 10.0f), 1.0f, red.get()));
    // 3. Cabeça do Boneco (Esfera normal, só transladada)
    scene.add(std::make_unique<DemoSphere>(glm::vec3(10.0f, 3.5f, 10.0f), 1.0f, sandBodyMat.get()));
    

    // 3. Tronco do boneco (Cilindro)
    // Center em (10, 1, 10), raio 1.0, altura 2.0
    //scene.add(std::make_unique<Cylinder>(glm::vec3(10.0f, 1.0f, 10.0f), 1.0f, 2.0f, sandMat.get()));
    scene.add(std::make_unique<Cylinder>(glm::vec3(10.0f, 0.0f, 10.0f), 1.2f, 2.5f, sandBodyMat.get()));
    


    // 4. Chapéu do boneco (Cone)
    // BaseCenter em (10, 5, 10), raio 1.5, altura 2.0
    // (A base fica no topo da cabeça, que está em y=5.0)
    //scene.add(std::make_unique<Cone>(glm::vec3(10.0f, 5.5f, 10.0f), 1.2f, 2.0f, red.get()));

    auto chapeuMalha = std::make_unique<Mesh>(red.get());
    // Cria o cone na origem local (0,0,0) com altura 1.5
    chapeuMalha->makeCone(glm::vec3(0,0,0), 1.0f, 1.8f, 24); 

    // Posiciona e inclina
    glm::mat4 transformHat = glm::translate(glm::mat4(1.0f), glm::vec3(10.0f, 4.4f, 10.0f));
    
    // --- ROTAÇÃO EM EIXO ARBITRÁRIO (Quatérnios) ---
    glm::vec3 eixoArbitrario = glm::normalize(glm::vec3(1.0f, 1.0f, 0.0f)); // Eixo diagonal
    glm::quat q = glm::angleAxis(glm::radians(25.0f), eixoArbitrario);
    glm::mat4 rotationMatrix = glm::mat4_cast(q);
    
    transformHat = transformHat * rotationMatrix;

    scene.add(std::make_unique<TransformedObject>(std::move(chapeuMalha), transformHat));

    // 5. Castelo (Malha)
    auto casteloBase = std::make_unique<Mesh>(wetSand.get());
    casteloBase->makePyramid(glm::vec3(0,0,0), 1.0f, 2.0f); // Base na origem
    glm::mat4 transformCastle = glm::translate(glm::mat4(1.0f), glm::vec3(3.0f, 0.0f, 8.0f));

    // --- CISALHAMENTO ---
    glm::mat4 shearMatrix(1.0f);
    shearMatrix[1][0] = 0.5f; // Puxa o topo (Y) para o lado (X)
    transformCastle = transformCastle * shearMatrix;

    scene.add(std::make_unique<TransformedObject>(std::move(casteloBase), transformCastle));
    

    // Bola de Praia Azul (na frente e à direita do boneco)
    scene.add(std::make_unique<DemoSphere>(glm::vec3(11.5f, 0.8f, 13.0f), 0.8f, blue.get()));

    // Balde Verde
    auto baldeBase = std::make_unique<Cylinder>(glm::vec3(0,0,0), 0.6f, 0.9f, green.get());
    glm::mat4 transformBalde = glm::translate(glm::mat4(1.0f), glm::vec3(5.0f, 0.0f, 6.0f));
    // Escala: alarga no X e Z (1.5) e achata no Y (0.4)
    transformBalde = glm::scale(transformBalde, glm::vec3(1.0f, 1.0f, 1.0f)); 
    scene.add(std::make_unique<TransformedObject>(std::move(baldeBase), transformBalde));

    // Coco na Praia
    // Uma esfera simples, deitada no chão (y = raio = 0.4)
    scene.add(std::make_unique<DemoSphere>(glm::vec3(4.0f, 0.4f, 12.0f), 0.4f, cocoMat.get()));
    
    // Se quiser dar um charme, coloque um "canudo" (cilindro bem fininho) saindo dele:
    scene.add(std::make_unique<Cylinder>(glm::vec3(4.0f, 0.7f, 12.0f), 0.05f, 0.5f, red.get()));

    // Sol (Esfera amarela brilhante no céu)
    auto sunMat = mk({1.0f, 0.8f, 0.2f}, {1.0f, 1.0f, 1.0f}, 1.0f, 10);
    // Colocando em x=15, y=10, z=5 (Visível para a câmera)
    scene.add(std::make_unique<DemoSphere>(glm::vec3(5.0f, 10.0f, 5.0f), 2.0f, sunMat.get()));

    
    //Mar (Plano Infinito azul)
    auto waterMat = mk({0.1f, 0.4f, 0.7f}, {0.9f, 0.9f, 0.9f}, 0.2f, 100);
    // Normal apontando para cima (0,1,0), distância y = -0.05 (um pouquinho abaixo da areia)
    scene.add(std::make_unique<InfinitePlane>(glm::vec3(0, 1, 0), -0.05f, waterMat.get()));




    
    //scene.add(std::make_unique<DemoSphere>(glm::vec3(5.5f, 1.5f, 5.0f), 1.5f, blue.get()));
    //scene.add(std::make_unique<DemoSphere>(glm::vec3(7.8f, 0.8f, 3.0f), 0.8f, green.get()));
    //scene.add(std::make_unique<DemoSphere>(glm::vec3(4.2f, 0.5f, 7.5f), 0.5f, gold.get()));

    

    // ---- Luzes: ambiente, pontual, direcional e spot ----
    scene.lights.push_back(Light::Ambient({1, 1, 1}, 0.35f));
    scene.lights.push_back(Light::Point({1.5f, 6.0f, 8.0f}, {1.0f, 0.95f, 0.85f}, 0.75f));
    scene.lights.push_back(Light::Directional({-0.4f, -1.0f, -0.6f}, {0.55f, 0.65f, 1.0f}, 0.25f));
    /*
    scene.lights.push_back(Light::Spot({9.0f, 7.0f, 9.0f}, glm::vec3(5.5f, 0.5f, 4.5f) - glm::vec3(9.0f, 7.0f, 9.0f),
                                       10.0f, 22.0f, {1.0f, 0.9f, 0.7f}, 1.2f));
    */

    // Spot Light (Holofote apontando para o boneco)
    // Posição: (10.0, 8.0, 5.0) - Na frente e no alto
    // Alvo: (10.0, 2.0, 10.0) - O meio do boneco
    scene.lights.push_back(Light::Spot(
        glm::vec3(10.0f, 8.0f, 5.0f),                   // Posição da luz
        glm::vec3(10.0f, 2.0f, 10.0f) - glm::vec3(10.0f, 8.0f, 5.0f), // Direção (Alvo - Posição)
        15.0f, 25.0f,                                   // Ângulos (Inner e Outer em graus)
        {0.8f, 0.8f, 1.0f},                             // Cor (um azul clarinho para dar contraste)
        2.0f                                            // Intensidade
    ));

    // ---- Camera ----
    Camera cam;
    cam.eye = {8.0f, 3.0f, 20.0f};
    cam.at  = {8.0f, 2.0f, 8.0f};
    cam.up  = {0, 1, 0};
    cam.d   = 2.0f;
    cam.xmin = -1.2f; cam.xmax = 1.3f; cam.ymin = -1.3f; cam.ymax = 1.3f;

    Renderer renderer(scene, cfg);
    auto img = renderer.render(cam);
    writePPM(out, img, cfg.width, cfg.height);
    std::printf("Imagem %dx%d (aa=%dx%d, sombras=%s) salva em %s\n", cfg.width, cfg.height,
                cfg.aa, cfg.aa, cfg.shadows ? "on" : "off", out.c_str());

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
            else if (e.type == SDL_MOUSEBUTTONDOWN) {   // demonstra o gancho de PICK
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
