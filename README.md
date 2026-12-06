# Resonanz DeEsser II (VST3, Windows)

Versão 2, mais incisiva: duas membranas (≈6 kHz e ≈9,5 kHz), limiar mais baixo, razão até 20:1, corte máximo de -30 dB e resposta mais rápida. Pode ser instalada junto com a versão 1.

De-esser por modelagem física: uma membrana massa-mola-amortecedor sintonizada em ~7 kHz "vibra" com a sibilância; a energia dessa membrana controla a atenuação dinâmica da banda sibilante (~6,5 kHz). Um único fader estilo mesa de som (0–100 %) controla limiar, razão e redução máxima (até -18 dB).

Segurança na saída: limiter de pico (teto -0,3 dBFS, ataque instantâneo), soft clipper e trava final, mais proteção contra NaN/Inf/denormals (ScopedNoDenormals + saneamento de amostras e estados dos filtros).

## Compilar no GitHub
1. Crie um repositório e envie esta pasta.
2. A Action "Build Windows VST3" roda sozinha; baixe o artefato `ResonanzDeEsserII-VST3-Windows-x64`.
3. Copie `Resonanz DeEsser II.vst3` para `C:\Program Files\Common Files\VST3`.

## Compilar localmente
Requer Visual Studio 2022 e CMake 3.22+:
```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
