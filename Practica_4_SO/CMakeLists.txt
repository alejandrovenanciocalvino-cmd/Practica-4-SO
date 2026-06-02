cmake_minimum_required(VERSION 3.14)
project(TactileProcessor CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Buscar libcurl ────────────────────────────────────────────────────────────
find_package(CURL REQUIRED)

# ── nlohmann/json (header-only) ───────────────────────────────────────────────
# Opción A: FetchContent lo descarga automáticamente si no está instalado
include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
    DOWNLOAD_NO_EXTRACT TRUE
    SOURCE_DIR ${CMAKE_BINARY_DIR}/nlohmann
)
# Si ya tienes nlohmann/json instalado en el sistema (p. ej. apt install nlohmann-json3-dev)
# comenta las líneas FetchContent y descomenta la siguiente:
# find_package(nlohmann_json REQUIRED)

FetchContent_MakeAvailable(nlohmann_json)

# Crear un target de cabecera para nlohmann
add_library(nlohmann_json_lib INTERFACE)
target_include_directories(nlohmann_json_lib INTERFACE ${CMAKE_BINARY_DIR})

# ── Ejecutable principal ──────────────────────────────────────────────────────
add_executable(tactile_processor
    main.cpp
    tactile_processor.cpp
)

target_include_directories(tactile_processor PRIVATE ${CMAKE_SOURCE_DIR})

target_link_libraries(tactile_processor
    PRIVATE
    CURL::libcurl
    nlohmann_json_lib
)

# Warnings útiles
target_compile_options(tactile_processor PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>: -Wall -Wextra -O2>
)
