# Resonanz Melodine (VST3, Windows x64)

Correção de afinação vocal em tempo real + ressonador por **physical modeling** (guias de onda digitais tipo corda/tubo com perdas e dispersão).

## Cadeia de sinal
Entrada (saneada) → detecção de pitch (YIN) → quantização em tonalidade/escala → pitch shifter granular → banco de 4 guias de onda afinados na nota corrigida (fundamental, 2ª, 3ª, sub-oitava) → Dry/Wet → Output → **Limiter + soft clipper + hard clip** → saída.

## Segurança no `processBlock`
- `juce::ScopedNoDenormals` (FTZ/DAZ) no bloco inteiro
- `rm::sanitize()` na entrada, dentro dos guias de onda e na saída: NaN/Inf → 0, valores < 1e-20 → 0
- Limiter de pico (ataque instantâneo, release 80 ms) + soft clip `tanh` + clamp no teto (padrão −0,3 dBFS)

## Compilar no GitHub
1. Crie um repositório e envie esta pasta.
2. O workflow `.github/workflows/build-windows.yml` roda em `windows-latest` (JUCE é baixado automaticamente via CMake).
3. Baixe o artefato `ResonanzMelodine-VST3-Windows-x64` na aba **Actions** e copie o `.vst3` para `C:\Program Files\Common Files\VST3`.

## Compilar localmente (Windows)
```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Código 100% original; não contém nem deriva de código ou binários da Auburn Sounds. Licença do JUCE: verifique os termos (GPLv3 ou comercial) antes de distribuir.
