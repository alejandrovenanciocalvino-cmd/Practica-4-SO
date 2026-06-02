#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>

#include "tactile_processor.h"

// ────────────────────────────────────────────────────────────────────────────
// Configuración del sistema
// ────────────────────────────────────────────────────────────────────────────
static const std::string JSON_FILE   = "tactile_captures_50.json";
static const std::string SERVER_URL  = "http://localhost:5000/capture";
static const int         SRC_ROWS    = 16;
static const int         SRC_COLS    = 16;
static const int         DST_ROWS    = 128;
static const int         DST_COLS    = 128;

// ────────────────────────────────────────────────────────────────────────────
// main
// ────────────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[])
{
    // Permite pasar la ruta del JSON como argumento opcional
    std::string jsonPath = JSON_FILE;
    if (argc > 1) {
        jsonPath = argv[1];
    }

    std::cout << "╔══════════════════════════════════════════════════════╗\n";
    std::cout << "║   Procesamiento de imágenes táctiles - Gripper robot  ║\n";
    std::cout << "╚══════════════════════════════════════════════════════╝\n\n";

    // ── Paso 1: Leer el JSON ─────────────────────────────────────────────────
    std::cout << ">> Paso 1: Leyendo archivo JSON...\n";
    std::vector<TactileCapture> captures;
    try {
        captures = readJSON(jsonPath);
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] " << e.what() << "\n";
        return 1;
    }
    std::cout << "   Total de capturas leídas: " << captures.size() << "\n\n";

    // ── Paso 2: Validar matrices 16×16 ──────────────────────────────────────
    std::cout << ">> Paso 2: Validando dimensiones de las matrices...\n";
    if (!validateMatrices(captures, SRC_ROWS, SRC_COLS)) {
        std::cerr << "[ERROR] Algunas matrices no tienen dimensiones "
                  << SRC_ROWS << "x" << SRC_COLS << ". Abortando.\n";
        return 2;
    }
    std::cout << "\n";

    // ── Paso 3: Interpolación bilineal 16×16 → 128×128 ──────────────────────
    std::cout << ">> Paso 3: Aplicando interpolación bilineal ("
              << SRC_ROWS << "x" << SRC_COLS
              << " -> " << DST_ROWS << "x" << DST_COLS << ")...\n";

    std::vector<InterpolatedCapture> interpolated =
        interpolateAll(captures, DST_COLS, DST_ROWS);

    std::cout << "   Interpolación completada para "
              << interpolated.size() << " capturas.\n\n";

    // ── Paso 4: Enviar al servidor Python via HTTP POST ──────────────────────
    std::cout << ">> Paso 4: Enviando matrices al servidor Python (" << SERVER_URL << ")...\n";
    int sent = sendAllHTTP(interpolated, SERVER_URL);

    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════╗\n";
    std::cout << "║  RESUMEN FINAL                                        ║\n";
    std::cout << "╠══════════════════════════════════════════════════════╣\n";
    std::cout << "║  Capturas leídas      : " << captures.size()     << "\n";
    std::cout << "║  Capturas válidas     : " << captures.size()     << "\n";
    std::cout << "║  Capturas interpoladas: " << interpolated.size() << "\n";
    std::cout << "║  Capturas enviadas OK : " << sent                << "\n";
    std::cout << "╚══════════════════════════════════════════════════════╝\n";

    return (sent == static_cast<int>(interpolated.size())) ? 0 : 3;
}
