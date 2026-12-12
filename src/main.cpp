#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <memory>
#include "renderer.h"
#include "demo_objects.h"
//#include <glm/gtc/matrix_transform.hpp>
//#include <glm/gtc/quaternion.hpp>
#include "my_math.h"
#ifdef USE_SDL
#include <SDL2/SDL.h>
#endif


// Como a função translate do GLM recebe uma matriz e um vetor, vamos criar uma versão nossa
inline Mat4 translate(const Mat4& m, const Vec3& v) {
    return m * my_translate(v.x, v.y, v.z);
}
inline Mat4 scale(const Mat4& m, const Vec3& v) {
    return m * my_scale(v.x, v.y, v.z);
}
inline Mat4 rotate(const Mat4& m, float angle, const Vec3& axis) {
    return m * my_rotate(angle, axis.x, axis.y, axis.z);
}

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
    cfg.background = Vec3(0.4f, 0.7f, 1.0f);
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-w") && i + 1 < argc) cfg.width = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-h") && i + 1 < argc) cfg.height = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-aa") && i + 1 < argc) cfg.aa = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-o") && i + 1 < argc) out = argv[++i];
        else if (!std::strcmp(argv[i], "--no-shadows")) cfg.shadows = false;
        else if (!std::strcmp(argv[i], "--sdl")) useSDL = true;
    }

    // ---- Materiais (>= 4 distintos) ----
    auto mk = [](Vec3 kd, Vec3 ks, float ka, float sh) {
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
    // Material do Coco com textura
    auto cocoMat = std::make_unique<ImageTextureMaterial>("texturas/coco.ppm");
    cocoMat->scale = 1.0f;                 // 1.0f envolve a esfera inteira uma vez
    cocoMat->ks = {0.1f, 0.1f, 0.1f};      // Brilho bem suave (casca fosca)
    cocoMat->ka = 0.3f;
    cocoMat->shininess = 10.0f;
    // 1. Material para o Chão
    auto sandFloorMat = std::make_unique<ImageTextureMaterial>("texturas/areia2.ppm");
    sandFloorMat->scale = 0.1f; 
    sandFloorMat->ks = {0.0f, 0.0f, 0.0f};
    sandFloorMat->ka = 0.3f;
    
    
    // 2. Material para o Boneco
    auto sandBodyMat = std::make_unique<ImageTextureMaterial>("texturas/areia.ppm");
    sandBodyMat->scale = 1.5f; // Antes era 1.5
    sandBodyMat->ks = {0.0f, 0.0f, 0.0f};
    sandBodyMat->ka = 0.3f;
    

    // ---- Cena (tudo no primeiro octante) ----
    Scene scene;


    // 1. Chão de areia com textura de imagem
    auto sandImgMat = std::make_unique<ImageTextureMaterial>("texturas/areia2.ppm");
    sandImgMat->ks = {0.0f, 0.0f, 0.0f}; 
    sandImgMat->ka = 0.03f;

    auto sandFloor = std::make_unique<DemoFloor>(0.0f, 100.0f, sandImgMat.get());
    // Move a areia 30 unidades para a esquerda (X=-30) e 30 para trás (Z=-30) para cobrir a quina
    Mat4 transformAreia;

    transformAreia(0, 0) = 2.0f;
    transformAreia(1, 1) = 1.0f;
    transformAreia(2, 2) = 2.0f;

    transformAreia(3, 0) = -30.0f;
    transformAreia(3, 2) = -30.0f;
    scene.add(std::make_unique<TransformedObject>(std::move(sandFloor), transformAreia));


    //2. Cabeça do boneco
    //scene.add(std::make_unique<DemoSphere>(Vec3(10.0f, 4.0f, 10.0f), 1.0f, red.get()));
    // 3. Cabeça do Boneco (Esfera normal, só transladada)
    scene.add(std::make_unique<DemoSphere>(Vec3(10.0f, 3.5f, 10.0f), 1.0f, sandBodyMat.get()));
    

    // 3. Tronco do boneco (Cilindro)
    // Center em (10, 1, 10), raio 1.0, altura 2.0
    //scene.add(std::make_unique<Cylinder>(Vec3(10.0f, 1.0f, 10.0f), 1.0f, 2.0f, sandMat.get()));
    scene.add(std::make_unique<Cylinder>(Vec3(10.0f, 0.0f, 10.0f), 1.2f, 2.5f, sandBodyMat.get()));

    auto chapeuMalha = std::make_unique<Mesh>(red.get());
    // Cria o cone na origem local (0,0,0) com altura 1.5
    chapeuMalha->makeCone(Vec3(0,0,0), 1.0f, 1.8f, 24); 

    // Posiciona e inclina
    Mat4 transformHat = translate(Mat4(), Vec3(10.0f, 4.4f, 10.0f));
    
    // --- ROTAÇÃO EM EIXO ARBITRÁRIO (Quatérnios) ---
    Vec3 eixoArbitrario = normalize(Vec3(1.0f, 1.0f, 0.0f)); // Eixo diagonal
    float anguloRad = 25.0f * 3.14159265f / 180.0f; // 
    transformHat = transformHat * my_rotate(anguloRad, eixoArbitrario.x, eixoArbitrario.y, eixoArbitrario.z);

    scene.add(std::make_unique<TransformedObject>(std::move(chapeuMalha), transformHat));

    // ---- Olhos do Boneco (duas pedrinhas pretas na frente da cabeça) ----
    auto eyeMat = mk({0.05f, 0.05f, 0.05f}, {0.8f, 0.8f, 0.8f}, 0.2f, 80);

    // Olho esquerdo e olho direito (em Z = 10.92 para ficar encaixado na superfície da esfera)
    scene.add(std::make_unique<DemoSphere>(Vec3(9.65f, 3.75f, 10.92f), 0.12f, eyeMat.get()));
    scene.add(std::make_unique<DemoSphere>(Vec3(10.35f, 3.75f, 10.92f), 0.12f, eyeMat.get()));

    // ---- Bracinhos do Boneco (dois gravetos saindo do tronco) ----
    auto woodMat = mk({0.35f, 0.20f, 0.10f}, {0.1f, 0.1f, 0.1f}, 0.25f, 10);

    // Braço esquerdo (sai de X = 9.0, Y = 1.9 e aponta para fora)
    auto bracoEsq = std::make_unique<Cylinder>(Vec3(0.0f, 0.0f, 0.0f), 0.10f, 1.8f, woodMat.get());
    Mat4 tBracoEsq = translate(Mat4(), Vec3(9.0f, 1.9f, 10.0f));
    tBracoEsq = rotate(tBracoEsq, 65.0f * 3.14159265f / 180.0f, Vec3(0, 0, 1));   
    scene.add(std::make_unique<TransformedObject>(std::move(bracoEsq), tBracoEsq));

    // Braço direito (sai de X = 11.0, Y = 1.9 e aponta para fora)
    auto bracoDir = std::make_unique<Cylinder>(Vec3(0.0f, 0.0f, 0.0f), 0.10f, 1.8f, woodMat.get());
    Mat4 tBracoDir = translate(Mat4(), Vec3(11.0f, 1.9f, 10.0f));
    tBracoDir = rotate(tBracoDir, radians(-65.0f), Vec3(0, 0, 1));
    scene.add(std::make_unique<TransformedObject>(std::move(bracoDir), tBracoDir));


    // 5. Piramide (Malha com textura)
    auto pedraMat = std::make_unique<ImageTextureMaterial>("texturas/pedra.ppm");
    pedraMat->scale = 1.5f;
    pedraMat->ks = {0.1f, 0.1f, 0.1f};
    pedraMat->ka = 0.3f;

    auto PiramideBase = std::make_unique<Mesh>(pedraMat.get());
    PiramideBase->makePyramid(Vec3(0,0,0), 1.5f, 2.5f); // Base na origem
    Mat4 transformCastle = translate(Mat4(), Vec3(4.5f, 0.0f, 9.0f));
    scene.add(std::make_unique<TransformedObject>(std::move(PiramideBase), transformCastle));


    // Material da Bola de Praia com textura de imagem
    auto bolaMat = std::make_unique<ImageTextureMaterial>("texturas/bola_de_praia.ppm");
    bolaMat->scale = 1.0f;                 // 1.0f envolve a esfera inteira uma vez
    bolaMat->ks = {0.9f, 0.9f, 0.9f};      // Brilho forte (aspecto de plástico)
    bolaMat->ka = 0.25f;
    bolaMat->shininess = 150.0f;

    // Bola de Praia (na frente e à direita do boneco)
    scene.add(std::make_unique<DemoSphere>(Vec3(11.5f, 0.8f, 13.0f), 0.8f, bolaMat.get()));



    // ---- Balde Verde ----

    // Corpo do balde
    scene.add(std::make_unique<Cylinder>(
        Vec3(8.0f, 0.0f, 14.0f),
        0.48f, 0.68f, green.get()
    ));

    // Borda superior
    scene.add(std::make_unique<Cylinder>(
        Vec3(8.0f, 0.62f, 14.0f),
        0.54f, 0.09f, green.get()
    ));

    // Alça do balde
    scene.add(std::make_unique<Cylinder>(
        Vec3(7.50f, 0.65f, 14.0f),
        0.032f, 0.35f, gold.get()
    ));

    scene.add(std::make_unique<Cylinder>(
        Vec3(8.50f, 0.65f, 14.0f),
        0.032f, 0.35f, gold.get()
    ));


    // Coco na Praia
    // Uma esfera simples, deitada no chão (y = raio = 0.4)
    scene.add(std::make_unique<DemoSphere>(Vec3(4.0f, 0.4f, 12.0f), 0.4f, cocoMat.get()));
    
    // Se quiser dar um charme, coloque um "canudo" (cilindro bem fininho) saindo dele:
    scene.add(std::make_unique<Cylinder>(Vec3(4.0f, 0.7f, 12.0f), 0.05f, 0.5f, red.get()));

    // // Sol (Esfera amarela brilhante no céu)
    auto sunMat = mk({1.0f, 0.8f, 0.2f}, {1.0f, 1.0f, 1.0f}, 1.0f, 10);

    // // Colocando em x=15, y=10, z=5 (Visível para a câmera)
    // scene.add(std::make_unique<DemoSphere>(Vec3(5.0f, 10.0f, 5.0f), 2.0f, sunMat.get()));

    // Sol mais distante dos objetos
    Vec3 sunPosition(2.0f, 18.0f, 2.0f);

    scene.add(std::make_unique<DemoSphere>(
        sunPosition,
        1.5f,
        sunMat.get()
    ));

    // ---- MAR COM TEXTURA ----

    // Carrega a imagem do mar
    auto waterMat = std::make_unique<ImageTextureMaterial>("texturas/mar.ppm");

    waterMat->ks = {0.1f, 0.1f, 0.1f};
    waterMat->ka = 0.3f;

    // Controla a repetição da textura
    // waterMat->scale = 0.2f;
    waterMat->scale = 0.5f;

    
    //Cria o plano infinito
    scene.add(std::make_unique<InfinitePlane>(
       Vec3(0, 1, 0),
       -2.00f,
       waterMat.get()
    ));


    // Normal apontando para cima (0,1,0), distância y = -0.05 (um pouquinho abaixo da areia)
    scene.add(std::make_unique<InfinitePlane>(Vec3(0, 1, 0), -0.05f, waterMat.get()));
    
    
    // ceu com textura 
    auto skyMat = std::make_unique<ImageTextureMaterial>("texturas/ceu.ppm");
    skyMat->scale = 1.0f; // 1.0f = imagem inteira no céu (aumente se quiser repetir)
    cfg.backgroundTexture = skyMat.get();

    // ---- Luzes: ambiente, pontual, direcional e spot ----

    // 1. Luz ambiente: iluminação geral da cena
    scene.lights.push_back(
        Light::Ambient(
            {1.0f, 1.0f, 1.0f},
            0.35f
        )
    );

    // 2. Luz direcional: simula a iluminação solar
    scene.lights.push_back(
        Light::Directional(
            {-0.4f, -1.0f, -0.6f},
            {1.0f, 0.90f, 0.75f},
            0.9f
        )
    );

    // 3. Luz pontual: iluminação localizada
    scene.lights.push_back(
        Light::Point(
            {1.5f, 6.0f, 8.0f},
            {1.0f, 0.95f, 0.85f},
            0.75f
        )
    );

    // 4. Luz spot: iluminação direcionada para uma região
    scene.lights.push_back(
        Light::Spot(
            {9.0f, 7.0f, 9.0f},
            Vec3(5.5f, 0.5f, 4.5f) -
            Vec3(9.0f, 7.0f, 9.0f),
            10.0f,
            22.0f,
            {1.0f, 0.9f, 0.7f},
            1.2f
        )
    );

    // // ---- Camera ----
    Camera cam;
    cam.eye = {8.0f, 4.0f, 20.0f};
    cam.at  = {8.0f, 2.0f, 8.0f};
    cam.up  = {0, 1, 0};
    cam.d   = 2.0f;
    cam.xmin = -1.2f; cam.xmax = 1.3f; cam.ymin = -1.3f; cam.ymax = 1.3f;


    // ---- Camera visão de cima 90 graus ----
    // Camera cam;
    // cam.eye = {8.0f, 14.0f, 8.0f};
    // cam.at  = {8.0f, 2.0f, 8.0f};
    // cam.up  = {0, 0, -1};
    // cam.d   = 2.0f;
    // cam.xmin = -1.2f; cam.xmax = 1.3f; cam.ymin = -1.3f; cam.ymax = 1.3f;


    // ---- Camera no mar olhando pra cima (contra-plongée) ----
    // Camera cam;
    // cam.eye = {-45.0f, 2.0f, 10.0f};
    // cam.at  = {10.0f, 12.0f, 10.0f};
    // cam.up  = {0, 1, 0};
    // cam.d   = 2.0f;
    // cam.xmin = -1.2f; cam.xmax = 1.3f; cam.ymin = -1.3f; cam.ymax = 1.3f;



// ---- Camera de cima (objetos + ilha + mar no fundo) ----
    // Camera cam;
    // cam.eye = {25.0f, 14.0f, 28.0f};
    // cam.at  = {8.0f, 1.5f, 8.0f};
    // cam.up  = {0, 1, 0};
    // cam.d   = 2.0f;
    // cam.xmin = -1.2f; cam.xmax = 1.3f; cam.ymin = -1.3f; cam.ymax = 1.3f;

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
