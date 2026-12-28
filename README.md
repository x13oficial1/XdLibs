# XDLIBS 1.0.0 - Etapa 1

Contiene: proyecto JUCE/CMake, VST3 + Standalone, mono/estereo, parametro Output y guardado de estado.
Todavia NO contiene efectos, presets ni Randomize.

## Compilar en Windows 64-bit
Requisitos: Visual Studio 2022 (carga "Desarrollo para el escritorio con C++"), CMake 3.22+, Git.

    cmake -B build -A x64
    cmake --build build --config Release

Resultado: build/XDLIBS_artefacts/Release/VST3/XDLIBS.vst3

## Alternativa sin Visual Studio
Sube esta carpeta (incluida .github) a un repositorio de GitHub, abre Actions y descarga el artefacto XDLIBS-VST3.

## Instalar en FL Studio
1. Copia la carpeta XDLIBS.vst3 a C:\Program Files\Common Files\VST3
2. Options > Manage plugins > Find installed plugins
3. Cargalo en un slot del Mixer.
