# Resonanz Sanfona (VST3 – Windows)

Instrumento virtual de sanfona (acordeão) por **modelagem física** de palhetas livres:
cada nota simula palhetas reais (massa-mola amortecida) excitadas pela pressão do fole,
com fluxo de ar não-linear (Bernoulli), câmara de palheta, radiação por derivada do fluxo,
ressonâncias do corpo de madeira, ruído de turbulência e registros 8', 8' musette e 16'.

## Compilar no GitHub (Windows)
1. Crie um repositório e envie estes arquivos.
2. A Action **Build Windows VST3** roda sozinha (ou em Actions → Run workflow).
3. Baixe o artefato `ResonanzSanfona-Windows-VST3` e copie `Resonanz Sanfona.vst3`
   para `C:\Program Files\Common Files\VST3`.

## Compilar localmente
Visual Studio 2022 + CMake 3.22:
`cmake -B build -G "Visual Studio 17 2022" -A x64 && cmake --build build --config Release`

## Controle
- Teclado MIDI: notas. Velocidade = pressão inicial.
- CC1 / CC2 / CC11: movimento do fole (expressão), essencial para realismo.
