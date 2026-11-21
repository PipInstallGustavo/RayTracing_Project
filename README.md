# Trabalho de CG (Ray Tracing) Parte 1 — Ray Casting, Iluminação e Sombras

Os objetos da cena
(`demo_objects.h`) e a câmera (`camera.h`) são **placeholders** para testar este
módulo isoladamente; quem for fazer a parte 1 e 3 os substituem pelas versões reais.

## Instalar o GLM (biblioteca header-only)
    # Ubuntu/Debian (recomendado)
    sudo apt install libglm-dev
    # ou: nao instale nada; o CMake baixa o GLM sozinho do GitHub (precisa de internet)
    # ou manualmente: git clone --branch 1.0.1 https://github.com/g-truc/glm.git external/glm

## Compilar e executar
    # com CMake (acha a GLM do sistema ou baixa automaticamente)
    cmake -B build && cmake --build build && ./build/raycaster

    # sem CMake (GLM instalada pelo apt, ou aponte -I para a pasta clonada)
    g++ -std=c++17 -O2 -fopenmp -Iinclude src/main.cpp src/renderer.cpp -o raycaster
    # g++ ... -Iexternal/glm   (se clonou manualmente)
    ./raycaster                    # 500x500 -> saida.ppm
    ./raycaster -aa 3 -w 800 -h 800 -o hd.ppm   # antialiasing 3x3, 800x800
    ./raycaster --no-shadows       # compara com/sem sombras

    # com CMake (janela SDL2 opcional, clique faz "pick")
    cmake -B build -DUSE_SDL=ON && cmake --build build && ./build/raycaster --sdl

## Estrutura
| Arquivo | Papel |
|---|---|
| `include/renderer.h`, `src/renderer.cpp` | Ray casting, Phong, shadow rays, antialiasing |
| `include/light.h` | Luzes: ambiente, pontual, direcional e spot (cone + borda suave + atenuação) |
| `include/math_utils.h` | Inclui a GLM; o projeto usa `glm::vec3`, `glm::dot`, `glm::normalize`... |
| `include/scene.h` | Lista de objetos/luzes; `closestHit` e `anyHit` (sombras) |
| `include/hittable.h`, `material.h` | **Acordo com quem for fazer a parte 1** (interface dos objetos e materiais) |
| `include/camera.h` | **Acordo com quem for fazer a parte 3** (`generateRay`) |
| `include/demo_objects.h` | Esfera/chão de teste (descartáveis) |


## Algoritmo (por pixel)
1. `Camera::generateRay` cria o raio primário (Eye, At, Up, d, xmin..ymax).
2. `Scene::closestHit` acha a interseção mais próxima.
3. `Renderer::shade`: para cada luz
   - ambiente: `ka * kd * Ia`;
   - demais: `Light::sample` dá L, distância e radiância (atenuação/spot);
   - **shadow ray** de `P + N*bias` até a luz; se algo bloqueia, a luz é ignorada;
   - Phong: `kd*(N·L) + ks*(R·V)^shininess`.
4. Clamp + correção gama → buffer RGB ≥ 500×500.

## Requisitos cobertos
1.5.1 pontual · 1.5.2 spot · 1.5.3 direcional · 1.5.4 ambiente · 4 sombra ·
6 imagem por ray casting ≥ 500×500 · 1.3.2 cálculo de materiais.

## Integração
- **Quem fizer a parte 1**: herde `Hittable` (preencha `t, point, normal, u, v, material, object`)
  e `Material::diffuseAt(u,v)` para texturas. Depois `scene.add(...)`.
- **Quem fizer a parte 3**: mantenha `Camera::generateRay(px, py, W, H)`. Para o **pick**, use
  `Renderer::pick(cam, px, py)`, que devolve o objeto sob o pixel clicado.
  Transformações (translação, rotação, escala…) ficam dentro dos objetos/cena;
  o renderizador só vê raios e interseções.
- Use `Light::enabled`, `settings().shadows` e `settings().aa` para os controles da GUI (ImGui).