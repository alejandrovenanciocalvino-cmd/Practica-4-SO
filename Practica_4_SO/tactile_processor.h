#ifndef TACTILE_PROCESSOR_H
#define TACTILE_PROCESSOR_H

#include <string>
#include <vector>

// Estructura para almacenar una captura táctil original (16x16)
struct TactileCapture {
    int id = 0;
    std::vector<std::vector<double>> matrix;
};

// Estructura para almacenar una captura interpolada (128x128)
struct InterpolatedCapture {
    int id = 0;
    int width = 0;
    int height = 0;
    std::vector<std::vector<double>> data;
};

// ── Lectura del JSON ──────────────────────────────────────────────────────────
std::vector<TactileCapture> readJSON(const std::string& filepath);

// ── Validación de matrices ────────────────────────────────────────────────────
bool validateMatrices(const std::vector<TactileCapture>& captures,
    int expectedRows = 16,
    int expectedCols = 16);

// ── Interpolación bilineal ────────────────────────────────────────────────────
InterpolatedCapture bilinearInterpolate(const TactileCapture& capture,
    int targetWidth = 128,
    int targetHeight = 128);

std::vector<InterpolatedCapture> interpolateAll(
    const std::vector<TactileCapture>& captures,
    int targetWidth = 128,
    int targetHeight = 128);

// ── Conversión a JSON ─────────────────────────────────────────────────────────
std::string captureToJSON(const InterpolatedCapture& cap);

// ── Comunicación HTTP ─────────────────────────────────────────────────────────
long sendHTTP(const InterpolatedCapture& cap,
    const std::string& serverUrl = "http://localhost:5000/capture");

int sendAllHTTP(const std::vector<InterpolatedCapture>& captures,
    const std::string& serverUrl = "http://localhost:5000/capture");

#endif // TACTILE_PROCESSOR_H