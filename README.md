# Projeto de Computação Gráfica I

Projeto desenvolvido como atividade da disciplina **Computação Gráfica I**, ministrada pelo professor **Creto Vidal**, na Universidade Federal do Ceará (UFC).

O projeto consiste na implementação de uma cena tridimensional com temática de praia, utilizando técnicas de computação gráfica para representar objetos, materiais, texturas, transformações geométricas e iluminação.

## Integrantes

- Gustavo C. Martins
- Bruno Augusto
- Albert Moren

## Funcionalidades

- Renderização de uma cena tridimensional.
- Construção de objetos geométricos.
- Aplicação de transformações geométricas, como translação, rotação e escala.
- Utilização de materiais e texturas.
- Implementação de iluminação na cena.
- Geração de imagem no formato PPM.

## Resultado

Abaixo está uma imagem da cena renderizada:

![Resultado do projeto](saida.jpeg)

## Tecnologias

- C++
- CMake
- SDL2 (modo de visualização, quando habilitado)
- imgui (Interface Gráfica)
---


## Como Rodar

```bash
# para abrir direto na interface gráfica
rm -rf build && cmake -B build -DUSE_SDL=ON && cmake --build build && ./build/raycaster

# para abrir o ppm da imagem renderizada
rm -rf build && cmake -B build -DUSE_SDL=ON && cmake --build build && ./build/raycaster --sdl

# Caso precise converter alguma imagem da textura(.jpeg, .png, .jpg, etc.) para .ppm (exemplo)
convert texturas/madeira.jpeg -depth 8 -compress none texturas/madeira.ppm
```

##

**Universidade Federal do Ceará (UFC)**  
**Disciplina:** Computação Gráfica I  
**Professor:** Creto Vidal