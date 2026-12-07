# Resonanz Sanfona (VST3)

Instrumento VST3 de sanfona/acordeão por **modelagem física** (palhetas livres auto-oscilantes, fole com turbulência, câmara e corpo ressonante).

## Som natural e seco
O corpo ressonante usa somente o sinal direto e seis ressonâncias formantes. As antigas linhas de atraso cruzado de 13,1 ms e 17,3 ms foram removidas para eliminar o eco e o timbre metálico. O controle **Corpo** continua ajustando a intensidade da caixa, agora sem reverberação ou repetições atrasadas.

## Controles
Fole, Registro (Bandoneon, Master, Musette, Clarinete, Piccolo), Musette (desafinação), Ar, Corpo, Ataque, Release, Volume, Limiter e Teto.
MIDI: velocity, CC11 (expressão/fole), CC2 (sopro), CC1 (aumenta o batimento musette).

## Proteção de saída (fim do processBlock)
ScopedNoDenormals, saneamento de NaN/Inf e denormals nos estados, filtro DC, limiter lookahead (~1,5 ms, teto padrão -0,3 dBFS), soft clip tanh e clamp em ±1,0.

## Testar o DSP
Com CMake 3.22+ e um compilador C++17:
```
cmake -S . -B build
cmake --build build --target ResonanzSanfonaDspTests
ctest --test-dir build --output-on-failure
```
Os testes verificam o sinal direto com Corpo em zero, a ausência de cópias atrasadas com Corpo no máximo e a estabilidade numérica da saída.

## Compilar no GitHub (Windows)
1. Crie um repositório e envie esta pasta.
2. O workflow `Build Windows VST3` roda sozinho em cada push (aba **Actions**).
3. Baixe o artefato `ResonanzSanfona-VST3-Windows-x64`.
4. Copie `Resonanz Sanfona.vst3` para `C:\Program Files\Common Files\VST3\`.

## Compilar localmente (Windows)
Requer Visual Studio 2022 e CMake 3.22+:
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
