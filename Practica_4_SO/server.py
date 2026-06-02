"""
server.py  –  Servidor Flask para recibir matrices táctiles desde el cliente C++
               y generar imágenes táctiles con Matplotlib.

Uso:
    pip install flask numpy matplotlib
    python server.py
"""

import os
import json
import numpy as np
import matplotlib
matplotlib.use("Agg")           # backend sin GUI (necesario en servidor)
import matplotlib.pyplot as plt
from flask import Flask, request, jsonify

# ── Configuración ─────────────────────────────────────────────────────────────
OUTPUT_DIR = "tactile_images"   # Carpeta donde se guardan las imágenes
PORT       = 5000

app = Flask(__name__)

# Crear directorio de salida si no existe
os.makedirs(OUTPUT_DIR, exist_ok=True)


# ── Funciones ─────────────────────────────────────────────────────────────────

def reconstruct_matrix(data: list, height: int, width: int) -> np.ndarray:
    """
    Reconstruye la matriz numpy a partir de la lista 2D recibida en el JSON.
    Verifica que las dimensiones coincidan con height x width.
    """
    matrix = np.array(data, dtype=np.float64)
    if matrix.shape != (height, width):
        raise ValueError(
            f"Dimensiones incorrectas: recibido {matrix.shape}, "
            f"esperado ({height}, {width})"
        )
    return matrix


def generate_tactile_image(matrix: np.ndarray, capture_id: int) -> str:
    """
    Genera y guarda la imagen táctil usando Matplotlib con colormap 'inferno'.
    Devuelve la ruta del archivo guardado.
    """
    fig, ax = plt.subplots(figsize=(6, 5))

    im = ax.imshow(matrix, cmap="inferno", interpolation="nearest",
                   vmin=0, vmax=matrix.max() if matrix.max() > 0 else 1)

    plt.colorbar(im, ax=ax, label="Presion")
    ax.set_title(f"Mapa tactil  –  Captura {capture_id}")
    ax.set_xlabel("Columna")
    ax.set_ylabel("Fila")

    filename  = f"capture_{capture_id}.png"
    filepath  = os.path.join(OUTPUT_DIR, filename)
    plt.savefig(filepath, dpi=150, bbox_inches="tight")
    plt.close(fig)

    return filepath


# ── Endpoints ─────────────────────────────────────────────────────────────────

@app.route("/capture", methods=["POST"])
def receive_capture():
    """
    Recibe una matriz táctil interpolada (128×128) desde el cliente C++.

    Formato JSON esperado:
    {
        "capture_id": 0,
        "width":      128,
        "height":     128,
        "data":       [[...], ...]
    }
    """
    if not request.is_json:
        return jsonify({"error": "Content-Type debe ser application/json"}), 400

    body = request.get_json(force=True, silent=True)
    if body is None:
        return jsonify({"error": "JSON inválido o vacío"}), 400

    # Validar campos obligatorios
    required = {"capture_id", "width", "height", "data"}
    missing  = required - body.keys()
    if missing:
        return jsonify({"error": f"Campos faltantes: {missing}"}), 400

    capture_id = body["capture_id"]
    width      = body["width"]
    height     = body["height"]
    data       = body["data"]

    print(f"[server] Recibida captura id={capture_id}  ({height}x{width})")

    # Reconstruir la matriz
    try:
        matrix = reconstruct_matrix(data, height, width)
    except ValueError as e:
        return jsonify({"error": str(e)}), 422

    # Generar y guardar la imagen
    try:
        filepath = generate_tactile_image(matrix, capture_id)
    except Exception as e:
        return jsonify({"error": f"Error al generar imagen: {e}"}), 500

    print(f"[server] Imagen guardada en: {filepath}")
    return jsonify({
        "status":     "ok",
        "capture_id": capture_id,
        "image":      filepath
    }), 200


@app.route("/status", methods=["GET"])
def status():
    """Endpoint de comprobación rápida."""
    images = [f for f in os.listdir(OUTPUT_DIR) if f.endswith(".png")]
    return jsonify({
        "status":         "running",
        "images_saved":   len(images),
        "output_dir":     OUTPUT_DIR
    }), 200


# ── Arranque ──────────────────────────────────────────────────────────────────

if __name__ == "__main__":
    print(f"╔══════════════════════════════════════════════════════╗")
    print(f"║   Servidor táctil Python – Flask                      ║")
    print(f"╠══════════════════════════════════════════════════════╣")
    print(f"║  Puerto        : {PORT}                              ║")
    print(f"║  Directorio    : {OUTPUT_DIR}/                  ║")
    print(f"║  Endpoint POST : /capture                            ║")
    print(f"║  Endpoint GET  : /status                             ║")
    print(f"╚══════════════════════════════════════════════════════╝")
    app.run(host="0.0.0.0", port=PORT, debug=False)
