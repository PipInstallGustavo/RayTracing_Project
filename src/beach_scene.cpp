#include "beach_scene.h"

#include <memory>
#include <string>
#include "primitives.h"
#include "mesh.h"
#include "textures.h"
#include "transformations.h"
#include "analytic_cone.h"
#include "octant_floor.h"
#include "linear_algebra.h"

namespace {

Material* makePhongMaterial(Scene& scene, Vec3 kd, Vec3 ks, float ka, float shininess) {
    auto m = std::make_unique<Material>();
    m->kd = kd;
    m->ks = ks;
    m->ka = ka;
    m->shininess = shininess;
    return scene.keepMaterial(std::move(m));
}

ImageTextureMaterial* makeTextureMaterial(Scene& scene, const std::string& path,
                                          float scale, Vec3 ks, float ka, float shininess = 32.0f) {
    auto m = std::make_unique<ImageTextureMaterial>(path);
    m->scale = scale;
    m->ks = ks;
    m->ka = ka;
    m->shininess = shininess;
    return scene.keepMaterial(std::move(m));
}

// 1. Boneco de Areia (Esfera + Cilindros + Cone Analitico com Rotacao em Eixo Arbitrario pelas 5 matrizes)
void addSnowman(Scene& scene, const Material* sandBodyMat, const Material* red,
                const Material* eyeMat, const Material* woodMat) {
    // Cabeca (Esfera) e Tronco (Cilindro)
    scene.add(std::make_unique<Sphere>(Vec3(10.0f, 3.5f, 10.0f), 1.0f, sandBodyMat), "Cabeca do Boneco");
    scene.add(std::make_unique<Cylinder>(Vec3(10.0f, 0.0f, 10.0f), 1.2f, 2.5f, sandBodyMat), "Tronco do Boneco");

    // Chapeu (1.3.1 Cone Analitico + 1.4.2b Rotacao em Eixo Arbitrario por Mudanca de Coordenadas - 5 matrizes)
    auto chapeuCone = std::make_unique<AnalyticCone>(Vec3(0, 0, 0), Vec3(0, 1, 0), 1.0f, 1.8f, red);
    Vec3 p0Chapeu(10.0f, 4.4f, 10.0f);
    Vec3 eixoArbitrario(1.0f, 1.0f, 0.0f);
    Mat4 transformHat = Transform::rotateArbitraryAxis(radians(25.0f), p0Chapeu, eixoArbitrario)
                      * Transform::translate(p0Chapeu);
    scene.add(std::make_unique<TransformedObject>(std::move(chapeuCone), transformHat), "Chapeu do Boneco (Cone)");

    // Olhos
    scene.add(std::make_unique<Sphere>(Vec3(9.65f, 3.75f, 10.92f), 0.12f, eyeMat), "Olho Esquerdo");
    scene.add(std::make_unique<Sphere>(Vec3(10.35f, 3.75f, 10.92f), 0.12f, eyeMat), "Olho Direito");

    // Bracos (1.4.2a Rotacao Canonica em Z + 1.4.1 Translacao)
    auto bracoEsq = std::make_unique<Cylinder>(Vec3(0.0f, 0.0f, 0.0f), 0.10f, 1.8f, woodMat);
    Mat4 tBracoEsq = Transform::translate(9.0f, 1.9f, 10.0f) * Transform::rotateZ(radians(65.0f));
    scene.add(std::make_unique<TransformedObject>(std::move(bracoEsq), tBracoEsq), "Braco Esquerdo");

    auto bracoDir = std::make_unique<Cylinder>(Vec3(0.0f, 0.0f, 0.0f), 0.10f, 1.8f, woodMat);
    Mat4 tBracoDir = Transform::translate(11.0f, 1.9f, 10.0f) * Transform::rotateZ(radians(-65.0f));
    scene.add(std::make_unique<TransformedObject>(std::move(bracoDir), tBracoDir), "Braco Direito");
}

// 2. Objetos da Praia (Malha, Texturas, Escala, Cisalhamento, Espelho Householder e Cooler dos Pontos de Fuga)
void addBeachProps(Scene& scene, const Material* red, const Material* blue, const Material* green,
                   const Material* gold, const Material* whiteMat, const Material* woodMat,
                   const Material* pedraMat, const Material* bolaMat, const Material* cocoMat) {
    // Piramide de Pedra (1.3.1 Malha com textura + 1.4.1 Translacao)
    auto piramide = std::make_unique<Mesh>(pedraMat);
    piramide->makePyramid(Vec3(0, 0, 0), 1.5f, 2.5f);
    scene.add(std::make_unique<TransformedObject>(std::move(piramide), Transform::translate(4.5f, 0.0f, 9.0f)),
              "Piramide de Pedra");

    // Bola de Praia (Esfera com textura)
    scene.add(std::make_unique<Sphere>(Vec3(11.5f, 0.8f, 13.0f), 0.8f, bolaMat), "Bola de Praia");

    // Prancha de Surf Dourada (1.4.3 Escala nao-uniforme + 1.4.2a Rotacao Z + 1.4.1 Translacao)
    auto pranchaEsfera = std::make_unique<Sphere>(Vec3(0, 0, 0), 1.0f, gold);
    Mat4 tPrancha = Transform::translate(12.6f, 1.25f, 9.8f)
                  * Transform::rotateZ(radians(-12.0f))
                  * Transform::scale(0.42f, 1.35f, 0.09f);
    scene.add(std::make_unique<TransformedObject>(std::move(pranchaEsfera), tPrancha), "Prancha de Surf (Escala)");

    // Prancha de Surf Azul (1.4.5 Espelho em Plano Arbitrario via Matriz de Householder)
    Vec3 pontoPlano(13.35f, 0.0f, 9.8f);
    Vec3 normalPlano(1.0f, 0.08f, -0.35f);
    Mat4 tPranchaEspelhada = Transform::reflectPlane(pontoPlano, normalPlano) * tPrancha;
    auto pranchaEspelhadaObj = std::make_unique<Sphere>(Vec3(0, 0, 0), 1.0f, blue);
    scene.add(std::make_unique<TransformedObject>(std::move(pranchaEspelhadaObj), tPranchaEspelhada),
              "Prancha Espelhada (Householder)");

    // Placa de Madeira inclinada pelo vento (1.4.4 Cisalhamento / Shear)
    auto placaMesh = std::make_unique<Mesh>(woodMat);
    placaMesh->makeBox(Vec3(0.0f, 0.0f, 0.0f), Vec3(0.75f, 1.45f, 0.25f));
    Mat4 tPlaca = Transform::translate(2.1f, 0.0f, 11.0f)
                * Transform::shear(0.45f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    scene.add(std::make_unique<TransformedObject>(std::move(placaMesh), tPlaca), "Placa de Madeira (Cisalhamento)");

    // Balde Verde com borda e alcas
    scene.add(std::make_unique<Cylinder>(Vec3(8.0f, 0.0f, 14.0f), 0.48f, 0.68f, green), "Balde Verde");
    scene.add(std::make_unique<Cylinder>(Vec3(8.0f, 0.62f, 14.0f), 0.54f, 0.09f, green), "Borda do Balde");
    scene.add(std::make_unique<Cylinder>(Vec3(7.50f, 0.65f, 14.0f), 0.032f, 0.35f, gold), "Alca do Balde Esq");
    scene.add(std::make_unique<Cylinder>(Vec3(8.50f, 0.65f, 14.0f), 0.032f, 0.35f, gold), "Alca do Balde Dir");

    // Cooler / Caixa Termica alinhada a X, Y, Z + Livro rotacionado 35 graus em Y (3.1.2: 1, 2 e 3+ Pontos de Fuga)
    auto coolerBody = std::make_unique<Mesh>(blue);
    coolerBody->makeBox(Vec3(5.3f, 0.0f, 12.2f), Vec3(6.9f, 1.0f, 13.3f));
    scene.add(std::move(coolerBody), "Cooler Azul");

    auto coolerLid = std::make_unique<Mesh>(whiteMat);
    coolerLid->makeBox(Vec3(5.25f, 1.0f, 12.15f), Vec3(6.95f, 1.14f, 13.35f));
    scene.add(std::move(coolerLid), "Tampa do Cooler");

    auto bookMesh = std::make_unique<Mesh>(red);
    bookMesh->makeBox(Vec3(-0.30f, 0.0f, -0.20f), Vec3(0.30f, 0.08f, 0.20f));
    Mat4 tBook = Transform::translate(6.1f, 1.14f, 12.75f) * Transform::rotateY(radians(35.0f));
    scene.add(std::make_unique<TransformedObject>(std::move(bookMesh), tBook), "Livro Vermelho");

    // Coco com canudo
    scene.add(std::make_unique<Sphere>(Vec3(4.0f, 0.4f, 12.0f), 0.4f, cocoMat), "Coco");
    scene.add(std::make_unique<Cylinder>(Vec3(4.0f, 0.7f, 12.0f), 0.05f, 0.5f, red), "Canudo do Coco");
}

// 3. Fontes Luminosas (1.5: Ambiente, Direcional, Pontual e Spot)
void addBeachLights(Scene& scene, const Vec3& octOff) {
    scene.lights.push_back(Light::Ambient({1.0f, 1.0f, 1.0f}, 0.35f));
    scene.lights.push_back(Light::Directional({-0.4f, -1.0f, -0.6f}, {1.0f, 0.90f, 0.75f}, 0.9f));
    scene.lights.push_back(Light::Point(Vec3{1.5f, 6.0f, 8.0f} + octOff, {1.0f, 0.95f, 0.85f}, 0.75f));

    Vec3 spotPos   = Vec3(10.0f, 8.0f, 5.0f) + octOff;
    Vec3 targetPos = Vec3(10.0f, 2.0f, 10.0f) + octOff;
    scene.lights.push_back(Light::Spot(spotPos, normalize(targetPos - spotPos),
                                       10.0f, 22.0f, {1.0f, 0.9f, 0.7f}, 1.2f));
}

} // namespace

void buildBeachScene(Scene& scene, Camera& cam, RenderSettings& cfg) {
    cfg.background = Vec3(0.4f, 0.7f, 1.0f);

    // Materiais Phong (>= 4 distintos - Item 1.3.2)
    Material* red      = makePhongMaterial(scene, {0.85f, 0.15f, 0.12f}, {0.8f, 0.8f, 0.8f}, 0.25f, 64.0f);
    Material* blue     = makePhongMaterial(scene, {0.15f, 0.30f, 0.85f}, {0.9f, 0.9f, 0.9f}, 0.20f, 200.0f);
    Material* green    = makePhongMaterial(scene, {0.20f, 0.65f, 0.25f}, {0.05f, 0.05f, 0.05f}, 0.25f, 4.0f);
    Material* gold     = makePhongMaterial(scene, {0.90f, 0.70f, 0.20f}, {1.0f, 0.9f, 0.5f}, 0.20f, 100.0f);
    Material* whiteMat = makePhongMaterial(scene, {0.92f, 0.92f, 0.95f}, {0.4f, 0.4f, 0.4f}, 0.30f, 32.0f);
    Material* eyeMat   = makePhongMaterial(scene, {0.05f, 0.05f, 0.05f}, {0.8f, 0.8f, 0.8f}, 0.20f, 80.0f);
    // Material* woodMat  = makePhongMaterial(scene, {0.35f, 0.20f, 0.10f}, {0.1f, 0.1f, 0.1f}, 0.25f, 10.0f);
    Material* woodMat = makeTextureMaterial(scene,"texturas/madeira.ppm",1.0f,{0.1f, 0.1f, 0.1f},0.30f,10.0f);

    // Materiais com Textura de Imagem PPM (Item 1.3.3)
    Material* sandBodyMat = makeTextureMaterial(scene, "texturas/areia.ppm",         1.5f, {0.0f, 0.0f, 0.0f}, 0.30f);
    Material* sandImgMat  = makeTextureMaterial(scene, "texturas/areia2.ppm",        1.0f, {0.0f, 0.0f, 0.0f}, 0.03f);
    Material* pedraMat    = makeTextureMaterial(scene, "texturas/pedra.ppm",         1.5f, {0.1f, 0.1f, 0.1f}, 0.30f);
    Material* bolaMat     = makeTextureMaterial(scene, "texturas/bola_de_praia.ppm", 1.0f, {0.9f, 0.9f, 0.9f}, 0.25f, 150.0f);
    Material* cocoMat     = makeTextureMaterial(scene, "texturas/coco.ppm",          1.0f, {0.1f, 0.1f, 0.1f}, 0.30f, 10.0f);
    Material* waterMat    = makeTextureMaterial(scene, "texturas/mar.ppm",           0.5f, {0.1f, 0.1f, 0.1f}, 0.30f);
    Material* skyMat      = makeTextureMaterial(scene, "texturas/ceu.ppm",           1.0f, {0.0f, 0.0f, 0.0f}, 1.00f);
    cfg.backgroundTexture = skyMat;

    // Monta o Boneco e todos os objetos da praia
    addSnowman(scene, sandBodyMat, red, eyeMat, woodMat);
    addBeachProps(scene, red, blue, green, gold, whiteMat, woodMat, pedraMat, bolaMat, cocoMat);

    // Centraliza todos os objetos em (+500, 0, +800) mantendo 100% no 1o Octante (Item 1.2: x, y, z >= 0)
    const Vec3 octOff = Camera::octantCenterOffset();
    Mat4 shiftOctant = Transform::translate(octOff);
    for (auto& obj : scene.objects) {
        std::string nm = obj->name;
        auto wrapped = std::make_unique<TransformedObject>(std::move(obj), shiftOctant);
        wrapped->name = nm;
        obj = std::move(wrapped);
    }

    // Chao de Areia e Mar limitados estritamente ao 1o Octante
    scene.add(std::make_unique<BoundedFloor>(100.0f, 950.0f, 770.0f, 950.0f, 0.02f, sandImgMat, 0.5f), "Areia da Praia");
    scene.add(std::make_unique<BoundedFloor>(0.0f, 1500.0f, 0.0f, 1500.0f, 0.0f, waterMat, 0.1f), "Mar");

    // Luzes e Camera inicial
    addBeachLights(scene, octOff);
    cam.setBeachOverview();
}
