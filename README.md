# Resonanz Sanfona (VST3 - Windows)

Instrumento virtual de sanfona/acordeon com **physical modeling** de palhetas livres (JUCE 8, C++17).

## Recursos
- Modelo fisico de palheta livre: oscilador massa-mola excitado pela pressao do fole (fluxo de Bernoulli), 4 palhetas por nota (16', 8', 8' musette, 4') e ressonador da camara.
- Parametros: Fole, Musette (desafinacao), Registros, Camara, Tremolo do fole, Ataque, Release, Volume, Teto do Limiter.
- Teclado na tela: mouse, teclado do PC (A W S E D F T G Y H U J K; Z/X mudam a oitava) e controlador MIDI.
- Seguranca na saida do processBlock: `ScopedNoDenormals`, saneamento NaN/Inf, DC blocker, limiter de pico, soft clipper (tanh) e hard clip em ±1.0, flush de denormais.

## Compilar no GitHub (somente Windows)
1. Crie um repositorio e envie estes arquivos.
2. A Action `Build Windows VST3` roda automaticamente (ou em Actions > Run workflow).
3. Baixe o artefato `ResonanzSanfona-Windows-x64` e copie `Resonanz Sanfona.vst3` para `C:\Program Files\Common Files\VST3`.

## Compilar localmente
```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
