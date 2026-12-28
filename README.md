# Chaos Effects (Geode Mod)

Mod de **efectos aleatorios estilo Chaos Mod** para **Geometry Dash** (`2.2091`) sobre **Geode SDK** (`6.2.0`), con **85 efectos**, toggles individuales por efecto, duración configurable, cooldown mínimo/máximo, aviso previo, noclip con aguante por colisiones en paredes y compilación automatizada en GitHub Actions.

## Características

- **85 efectos aleatorios** divididos en:
  - Destructivos (opcionales): Crash al escritorio y Kick del nivel.
  - Pantalla y cámara: Blackout, Whiteout, Espejo X/Y, Rotación, Cámara Ebria, Terremoto, Zoom, Nieblas, Estroboscópico, CRT, Letterbox, Derivas y pulsos.
  - Jugador y físicas: Gravedad invertida/baja/alta, escalas, invisibilidad, estela, rebote, viento, salto de gravedad y **Noclip con aguante**.
  - Audio y UI: Mute, pitch (si el canal global está disponible), volumen, HUD oculto/inclinado/en órbita, barras falsas y banners.
  - Caos encadenado: Doble Caos, Triple Caos, Reroll y Purga Total.
- **Control total desde Settings de Geode**:
  - Activar/desactivar el mod completo.
  - `min-cooldown` y `max-cooldown` (segundos).
  - `effect-duration` (segundos) y `max-active-effects`.
  - `warning-seconds` (cuenta regresiva antes del efecto).
  - `disable-in-practice` y `allow-destructive`.
  - `noclip-drain-per-hit` (cuánto aguante pierde el noclip al tocar paredes).
  - Toggle individual `effect-01-*` hasta `effect-85-*`.
- **Noclip con aguante por paredes**:
  - Intercepta `PlayLayer::destroyPlayer` y drena la carga del noclip con un pequeño cooldown entre impactos para evitar muertes instantáneas en muros dobles.
  - Muestra un contador `NOCLIP: X%` en pantalla.
  - Si el nivel tiene demasiadas paredes y la carga llega a `0%`, se rompe el noclip y se ejecuta la muerte real.

## Estructura del repositorio

```text
chaos-effects-gd/
├── .github/
│   └── workflows/
│       └── build.yml
├── src/
│   ├── ChaosManager.hpp
│   ├── ChaosManager.cpp
│   └── main.cpp
├── CMakeLists.txt
├── mod.json
└── README.md
