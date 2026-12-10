# Duelo

Juego de duelos del oeste en C++ con SFML 3. Un vaquero y un esqueleto esperan la campana: el que desenfunda y acierta primero gana la ronda.

## Cómo jugar

1. Descarga `Duelo.zip` desde **Releases**.
2. Clic derecho → **Extraer todo**.
3. Abre `duelo.exe`. La carpeta `assets` tiene que estar al lado del ejecutable.

Se juega con mandos de PS4 o PS5 conectados por cable. Steam tiene que estar cerrado, porque se queda con los mandos.

| Control | Menú | Duelo |
|---|---|---|
| Stick izquierdo | Elegir opción | Apuntar (después de desenfundar) |
| X | Aceptar | Desenfundar |
| R2 | — | Disparar |

El primer mando que se conecta maneja al vaquero (derecha, mira roja) y el segundo al esqueleto (izquierda, mira verde).

## Reglas

- La campana suena entre 3 y 8 segundos después de empezar la ronda.
- Desde la campana hay 1 segundo para desenfundar y, después de desenfundar, 1 segundo para disparar.
- Hay una sola bala por ronda y cualquier parte del cuerpo cuenta.
- Desenfundar antes de la campana es falta: pierdes la ronda.
- **Contra la IA:** 5 rondas, y la IA es más difícil en cada una.
- **Multijugador:** al mejor de 3, 5 o 9.

## Compilar

Se necesita MSYS2 (UCRT64) con `g++`, `cmake` y `ninja`. La primera vez, CMake descarga SFML 3.1.0 solo, así que hace falta internet.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\duelo.exe
```

Ejecútalo desde la carpeta del proyecto para que encuentre `assets/`.

## Archivos

- `main.cpp`: todo el código del juego
- `CMakeLists.txt`: configuración de compilación
- `assets/`: imágenes, sonidos y fuente
