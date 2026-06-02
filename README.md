# Práctica 4 – Procesamiento de Imágenes Táctiles

## Estructura de archivos

```
├── tactile_processor.h      # Declaraciones y estructuras
├── tactile_processor.cpp    # Implementación de todas las funciones
├── main.cpp                 # Programa principal C++
├── CMakeLists.txt           # Build system (CMake)
├── server.py                # Servidor Flask Python
└── tactile_captures_50.json # Datos del sensor táctil
```

---

## Compilación del cliente C++

### Dependencias
```bash
# Ubuntu/Debian
sudo apt install cmake libcurl4-openssl-dev nlohmann-json3-dev
```

### Compilar con CMake
```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### Compilar manualmente (g++)
```bash
g++ -std=c++17 -O2 -Wall \
    main.cpp tactile_processor.cpp \
    -lcurl \
    -o tactile_processor
```
> Si nlohmann/json no está instalado en el sistema, descarga `json.hpp` de
> https://github.com/nlohmann/json/releases y colócalo junto a los .cpp.

---

## Ejecución del servidor Python

### Instalar dependencias
```bash
pip install flask numpy matplotlib
```

### Arrancar el servidor
```bash
python server.py
```
El servidor escucha en `http://localhost:5000`.  
Las imágenes se guardan en la carpeta `tactile_images/`.

---

## Ejecución del cliente C++

```bash
# Con CMake (desde la carpeta build/)
./tactile_processor ../tactile_captures_50.json

# O compilación manual (desde la raíz)
./tactile_processor tactile_captures_50.json
```

---

## Flujo del sistema

```
JSON (16×16)
   │
   ▼
[C++] readJSON()              ← Lee las 50 capturas
   │
   ▼
[C++] validateMatrices()      ← Verifica 16×16
   │
   ▼
[C++] bilinearInterpolate()   ← Escala a 128×128 manualmente
   │
   ▼ HTTP POST /capture
[Python] Flask server         ← Recibe JSON con matriz 128×128
   │
   ▼
[Python] generate_tactile_image() ← Matplotlib (cmap="inferno")
   │
   ▼
tactile_images/capture_N.png  ← 50 imágenes guardadas
```

---

## Verificación rápida
```bash
# Comprobar que el servidor está activo
curl http://localhost:5000/status
```

---

## Notas sobre la interpolación bilineal

Para cada píxel `(i, j)` de la imagen destino (128×128) se calcula
la coordenada continua equivalente en la imagen origen (16×16):

```
srcX = (j + 0.5) * (16 / 128) - 0.5
srcY = (i + 0.5) * (16 / 128) - 0.5
```

Se obtienen los cuatro vecinos enteros `(x0,y0), (x1,y0), (x0,y1), (x1,y1)`
y se interpola con pesos `tx`, `ty`:

```
Q = (1-ty)(1-tx)·Q00 + (1-ty)·tx·Q10
  +    ty ·(1-tx)·Q01 +    ty ·tx·Q11
```
