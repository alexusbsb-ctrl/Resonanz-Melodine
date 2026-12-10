# Resonanz Melodine (VST3, Windows)

Afinador de voz em tempo real estilo Graillon, com estágio de *physical modeling* (guias de onda ressonantes afinadas na nota corrigida).

## Recursos
- Detecção de pitch YIN + pitch shifter de baixa latência (duas cabeças com crossfade)
- **Círculo de notas**: clique numa nota para removê-la/ativá-la da escala; a nota-alvo acende em laranja e o ponteiro mostra a nota cantada com cents
- Physical modeling: 3 waveguides (fundamental, oitava, quinta) — Resonance, Decay, Damping
- Segurança na saída do `processBlock`: proteção NaN/Inf, flush de denormals (`ScopedNoDenormals` + limiar), DC blocker, limiter de pico, soft clipper (tanh) e hard clip no Ceiling

## Compilar no GitHub (somente Windows)
1. Crie um repositório e envie estes arquivos.
2. O workflow `.github/workflows/build-windows.yml` roda sozinho (ou em *Actions → Run workflow*).
3. Baixe o artefato `ResonanzMelodine-VST3-Windows` e copie `Resonanz Melodine.vst3` para `C:\Program Files\Common Files\VST3`.

## Compilar localmente
`cmake -B build -G "Visual Studio 17 2022" -A x64 && cmake --build build --config Release`
