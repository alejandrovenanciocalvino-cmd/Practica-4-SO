#include "tactile_processor.h"

// nlohmann/json (header-only, carpeta nlohmann/ junto al .cpp)
#include "nlohmann/json.hpp"

// NOMINMAX evita que windows.h defina min/max como macros
// (conflicto con std::min y std::max de la STL)
#define NOMINMAX
#include <windows.h>
#include <winhttp.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cmath>

// Enlazar automaticamente con winhttp.lib (solo Visual Studio)
#pragma comment(lib, "winhttp.lib")

using json = nlohmann::json;

// ════════════════════════════════════════════════════════════════════════════
// LECTURA DEL JSON
// ════════════════════════════════════════════════════════════════════════════

std::vector<TactileCapture> readJSON(const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("No se pudo abrir el archivo JSON: " + filepath);
    }

    json root;
    file >> root;

    if (!root.contains("captures")) {
        throw std::runtime_error("El JSON no contiene la clave 'captures'.");
    }

    std::vector<TactileCapture> captures;
    captures.reserve(root["captures"].size());

    for (const auto& item : root["captures"]) {
        TactileCapture cap;
        cap.id = item.at("id").get<int>();

        const auto& jsonMatrix = item.at("matrix");
        cap.matrix.reserve(jsonMatrix.size());

        for (const auto& row : jsonMatrix) {
            std::vector<double> r;
            r.reserve(row.size());
            for (const auto& val : row) {
                r.push_back(val.get<double>());
            }
            cap.matrix.push_back(std::move(r));
        }

        captures.push_back(std::move(cap));
    }

    std::cout << "[readJSON] Se leyeron " << captures.size()
        << " capturas desde: " << filepath << "\n";
    return captures;
}

// ════════════════════════════════════════════════════════════════════════════
// VALIDACION DE MATRICES
// ════════════════════════════════════════════════════════════════════════════

bool validateMatrices(const std::vector<TactileCapture>& captures,
    int expectedRows,
    int expectedCols)
{
    bool allValid = true;

    for (const auto& cap : captures) {
        int rows = static_cast<int>(cap.matrix.size());
        if (rows != expectedRows) {
            std::cerr << "[validate] Captura id=" << cap.id
                << " tiene " << rows << " filas (esperadas "
                << expectedRows << ").\n";
            allValid = false;
            continue;
        }

        for (int r = 0; r < rows; ++r) {
            int cols = static_cast<int>(cap.matrix[r].size());
            if (cols != expectedCols) {
                std::cerr << "[validate] Captura id=" << cap.id
                    << ", fila " << r << " tiene " << cols
                    << " columnas (esperadas " << expectedCols << ").\n";
                allValid = false;
            }
        }
    }

    if (allValid) {
        std::cout << "[validate] Todas las capturas son validas ("
            << expectedRows << "x" << expectedCols << ").\n";
    }
    return allValid;
}

// ════════════════════════════════════════════════════════════════════════════
// INTERPOLACION BILINEAL MANUAL
// ════════════════════════════════════════════════════════════════════════════

InterpolatedCapture bilinearInterpolate(const TactileCapture& capture,
    int targetWidth,
    int targetHeight)
{
    const int srcH = static_cast<int>(capture.matrix.size());
    const int srcW = static_cast<int>(capture.matrix[0].size());

    InterpolatedCapture result;
    result.id = capture.id;
    result.width = targetWidth;
    result.height = targetHeight;
    result.data.assign(targetHeight, std::vector<double>(targetWidth, 0.0));

    for (int i = 0; i < targetHeight; ++i) {
        for (int j = 0; j < targetWidth; ++j) {

            double srcY = (i + 0.5) * (static_cast<double>(srcH) / targetHeight) - 0.5;
            double srcX = (j + 0.5) * (static_cast<double>(srcW) / targetWidth) - 0.5;

            int y0 = static_cast<int>(std::floor(srcY));
            int x0 = static_cast<int>(std::floor(srcX));
            int y1 = y0 + 1;
            int x1 = x0 + 1;

            double ty = srcY - y0;
            double tx = srcX - x0;

            // Clamp manual (sin std::min/max para evitar conflictos con macros)
            y0 = (y0 < 0) ? 0 : (y0 > srcH - 1) ? srcH - 1 : y0;
            y1 = (y1 < 0) ? 0 : (y1 > srcH - 1) ? srcH - 1 : y1;
            x0 = (x0 < 0) ? 0 : (x0 > srcW - 1) ? srcW - 1 : x0;
            x1 = (x1 < 0) ? 0 : (x1 > srcW - 1) ? srcW - 1 : x1;

            double Q00 = capture.matrix[y0][x0];
            double Q10 = capture.matrix[y0][x1];
            double Q01 = capture.matrix[y1][x0];
            double Q11 = capture.matrix[y1][x1];

            result.data[i][j] = (1.0 - ty) * (1.0 - tx) * Q00
                + (1.0 - ty) * tx * Q10
                + ty * (1.0 - tx) * Q01
                + ty * tx * Q11;
        }
    }

    return result;
}

std::vector<InterpolatedCapture> interpolateAll(
    const std::vector<TactileCapture>& captures,
    int targetWidth,
    int targetHeight)
{
    std::vector<InterpolatedCapture> results;
    results.reserve(captures.size());

    for (const auto& cap : captures) {
        results.push_back(bilinearInterpolate(cap, targetWidth, targetHeight));
        std::cout << "[interpolate] Captura id=" << cap.id
            << " -> " << targetHeight << "x" << targetWidth << "\n";
    }
    return results;
}

// ════════════════════════════════════════════════════════════════════════════
// CONVERSION A JSON
// ════════════════════════════════════════════════════════════════════════════

std::string captureToJSON(const InterpolatedCapture& cap)
{
    json j;
    j["capture_id"] = cap.id;
    j["width"] = cap.width;
    j["height"] = cap.height;

    json matrix = json::array();
    for (const auto& row : cap.data) {
        json jRow = json::array();
        for (double v : row) {
            jRow.push_back(v);
        }
        matrix.push_back(jRow);
    }
    j["data"] = matrix;

    return j.dump();
}

// ════════════════════════════════════════════════════════════════════════════
// COMUNICACION HTTP (WinHTTP — sin dependencias externas)
// ════════════════════════════════════════════════════════════════════════════

static std::wstring toWide(const std::string& s)
{
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring ws(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &ws[0], len);
    return ws;
}

long sendHTTP(const InterpolatedCapture& cap, const std::string& serverUrl)
{
    // Parsear URL: http://host:puerto/path
    std::string host = "localhost";
    int         port = 5000;
    std::string path = "/capture";

    std::string url = serverUrl;
    if (url.substr(0, 7) == "http://") url = url.substr(7);

    std::string::size_type colonPos = url.find(':');
    std::string::size_type slashPos = url.find('/');

    if (colonPos != std::string::npos && colonPos < slashPos) {
        host = url.substr(0, colonPos);
        port = std::stoi(url.substr(colonPos + 1, slashPos - colonPos - 1));
        path = url.substr(slashPos);
    }
    else if (slashPos != std::string::npos) {
        host = url.substr(0, slashPos);
        path = url.substr(slashPos);
    }

    std::string payload = captureToJSON(cap);

    HINTERNET hSession = WinHttpOpen(
        L"TactileClient/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS, 0);

    if (!hSession) {
        std::cerr << "[sendHTTP] WinHttpOpen fallo. Error=" << GetLastError() << "\n";
        return -1;
    }

    HINTERNET hConnect = WinHttpConnect(
        hSession,
        toWide(host).c_str(),
        static_cast<INTERNET_PORT>(port), 0);

    if (!hConnect) {
        std::cerr << "[sendHTTP] WinHttpConnect fallo. Error=" << GetLastError() << "\n";
        WinHttpCloseHandle(hSession);
        return -1;
    }

    HINTERNET hRequest = WinHttpOpenRequest(
        hConnect,
        L"POST",
        toWide(path).c_str(),
        NULL,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES, 0);

    if (!hRequest) {
        std::cerr << "[sendHTTP] WinHttpOpenRequest fallo. Error=" << GetLastError() << "\n";
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return -1;
    }

    std::wstring headers = L"Content-Type: application/json\r\n";
    WinHttpAddRequestHeaders(hRequest, headers.c_str(), (DWORD)headers.size(),
        WINHTTP_ADDREQ_FLAG_ADD);

    BOOL sent = WinHttpSendRequest(
        hRequest,
        WINHTTP_NO_ADDITIONAL_HEADERS, 0,
        (LPVOID)payload.c_str(),
        (DWORD)payload.size(),
        (DWORD)payload.size(), 0);

    long httpCode = -1;

    if (sent && WinHttpReceiveResponse(hRequest, NULL)) {
        DWORD statusCode = 0;
        DWORD statusSize = sizeof(statusCode);
        WinHttpQueryHeaders(
            hRequest,
            WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX,
            &statusCode, &statusSize,
            WINHTTP_NO_HEADER_INDEX);

        httpCode = static_cast<long>(statusCode);
        std::cout << "[sendHTTP] Captura id=" << cap.id
            << " -> HTTP " << httpCode << "\n";
    }
    else {
        std::cerr << "[sendHTTP] Error al enviar captura id=" << cap.id
            << ". WinHTTP Error=" << GetLastError() << "\n";
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    return httpCode;
}

int sendAllHTTP(const std::vector<InterpolatedCapture>& captures,
    const std::string& serverUrl)
{
    int success = 0;
    for (const auto& cap : captures) {
        long code = sendHTTP(cap, serverUrl);
        if (code == 200) {
            ++success;
        }
    }

    std::cout << "[sendAllHTTP] Enviadas " << success
        << "/" << captures.size() << " capturas con exito.\n";
    return success;
}