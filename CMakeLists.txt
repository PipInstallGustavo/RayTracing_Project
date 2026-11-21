cmake_minimum_required(VERSION 3.14)
project(raycaster_aluno2 CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(USE_SDL "Exibir a imagem em uma janela SDL2" OFF)

# --- GLM: usa a instalada no sistema (libglm-dev); se nao houver, baixa do GitHub ---
find_package(glm CONFIG QUIET)
if(NOT glm_FOUND)
  message(STATUS "GLM nao encontrada no sistema; baixando via FetchContent...")
  include(FetchContent)
  FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1)
  FetchContent_MakeAvailable(glm)
endif()

add_executable(raycaster src/main.cpp src/renderer.cpp)
target_include_directories(raycaster PRIVATE include)
target_link_libraries(raycaster PRIVATE glm::glm)

find_package(OpenMP QUIET)
if(OpenMP_CXX_FOUND)
  target_link_libraries(raycaster PRIVATE OpenMP::OpenMP_CXX)
endif()

if(USE_SDL)
  find_package(SDL2 REQUIRED)
  target_compile_definitions(raycaster PRIVATE USE_SDL)
  target_include_directories(raycaster PRIVATE ${SDL2_INCLUDE_DIRS})
  target_link_libraries(raycaster PRIVATE ${SDL2_LIBRARIES})
endif()
