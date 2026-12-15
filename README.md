# Predictive Input Buffer (GD 2.2091 / Geode 6)

## Compilar sin instalar nada (GitHub Actions)
1. Crea un repositorio nuevo en GitHub y sube todo el contenido de esta carpeta (incluida `.github`).
2. Ve a la pestaña **Actions** -> "Build Binary" -> espera a que termine (unos minutos).
3. En el resultado descarga el artefacto **Build Output**: dentro esta `ai.predictivebuffer.geode`.
4. Copialo a `Geometry Dash/geode/mods/` y abre el juego.

## Compilar en tu PC
Necesitas Geode CLI 4.x, Visual Studio 2022 (C++), CMake y el SDK de Geode 6:
```
geode sdk install
geode sdk update
geode build
```
El .geode queda en `build/`.
