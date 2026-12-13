cmake_minimum_required(VERSION 3.14)
project(raycaster_aluno2 CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(USE_SDL "Exibir a imagem em uma janela SDL2" OFF)
option(USE_GUI "Interface grafica interativa com GLFW + OpenGL + Dear ImGui" ON)

if(MSVC)
  add_compile_options(/utf-8)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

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

add_executable(raycaster src/main.cpp src/renderer.cpp src/beach_scene.cpp)
target_include_directories(raycaster PRIVATE include)
target_link_libraries(raycaster PRIVATE glm::glm)

if(USE_GUI)
  find_package(OpenGL REQUIRED)
  include(FetchContent)

  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4)
  FetchContent_MakeAvailable(glfw)

  FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.6)
  FetchContent_MakeAvailable(imgui)

  add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
  target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends)
  target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

  target_sources(raycaster PRIVATE src/gui.cpp)
  target_compile_definitions(raycaster PRIVATE USE_GUI)
  target_link_libraries(raycaster PRIVATE imgui glfw OpenGL::GL)
endif()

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
