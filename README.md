# Sayr Body

Escultor de corpos acústicos e ressonador físico-modal em tempo real da **Sayr Audio Labs**, construído em **C++20 / JUCE 8** nos formatos **Standalone (.app)**, **Audio Unit (AU)** e **VST3** para macOS (Apple Silicon).

## Visão Geral
- **Banco Modal Estéreo de 16 Modos:** quatro geometrias físicas distintas (**Câmara**, **Fita**, **Membrana**, **Espiral**) com fusão contínua (**Quimera**) entre duas formas simultâneas e controle de **Anomalia** (dobra espectral, deriva orgânica de LFO e acoplamento cruzado não-linear).
- **Cinco Materiais Acústicos Contrastantes:** **Madeira Quente**, **Vidro Oco**, **Bronze Ressonante** (com batimento *ombak* estilo gamelan), **Pedra Escura** e **Âmbar Suave** (coro fantasma com dois formantes vocais dinâmicos).
- **Cauda Espacial FDN de 8 Canais (Householder):** modulação fracionária submersa e halo de oitava fantasma controlado pela **Anomalia**, além de modo **Congelar**.
- **Afinação Microtonal 24-TET:** travamento modal opcional em escalas com quartos de tom — Maior Neutro (Rast), Menor Neutro (Bayati), Harmônica Aumentada (Hijaz), Menor 3/4-Tom (Saba) e Menor Natural (Nahawand) — com tônica livre e loop rítmico interno.
- **Excitadores Integrados e Exportação de IR:** pads diretos (**Pulso** com zumbido simpático, **Baqueta**, **Sopro** de tubo vocal varrido e **Loop**), entrada MIDI, **Arco Contínuo**, 12 presets de fábrica e exportação de Impulse Response (`.wav` 24-bit).
- **Interface de Ateliê:** escultura 3D paramétrica em tempo real com camadas externa e interna, modo papel claro/escuro e 15 controles rotativos com glifos desenhados a nanquim animados.

## Instalação Rápida (macOS Apple Silicon)
1. Baixe `Sayr-Body-v1.0.0-macOS-arm64.zip` na aba **Releases**.
2. Descompacte o arquivo e clique duas vezes em `Instalar-Sayr-Body.command` (ou copie manualmente `Sayr Body.component` para `~/Library/Audio/Plug-Ins/Components/` e `Sayr Body.vst3` para `~/Library/Audio/Plug-Ins/VST3/`).
3. Abra `Sayr Body.app` (Standalone) ou recarregue os plugins na sua DAW (Logic Pro, Ableton Live, Reaper, GarageBand).

## Compilação a partir do Código-Fonte
Requisitos: macOS 13+, Xcode Command Line Tools, CMake 3.22+ e JUCE 8.

```bash
git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git third_party/JUCE
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target SayrBody_Standalone SayrBody_AU SayrBody_VST3 -j 8
```

Os bundles compilados ficam em `build/SayrBody_artefacts/Release/`.

## Licença
MIT — consulte [LICENSE](LICENSE).
