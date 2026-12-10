# Resonanz Melodine — VST3 Windows x64

Afinador de voz monofônica em tempo real, versão inicial 0.1.0. Código-fonte, não um binário já compilado. Produto independente, sem vínculo com Celemony/Melodyne.

## O que está implementado

- VST3 Windows x64, entradas/saídas mono ou estéreo com layout correspondente.
- Detecção YIN (70–1000 Hz), tonalidade C–B, escala cromática/maior/menor natural, correção 0–100%, resposta 1–250 ms.
- Pitch shifting pelo Signalsmith Stretch 1.4.0; compensação e deslocamento de formantes.
- Modelagem física **modal** do trato vocal: três modos amortecidos de um tubo fechado/aberto, excitados pela voz. Comprimento de 12–24 cm e mistura de 0–35%. Este estágio colore a voz; o afinador em si é espectral, não uma simulação física integral da laringe.
- Mix com sinal seco compensado pela latência, transição de bypass suavizada e estado dos controles salvo na sessão.
- Limiter de pico amostral de canais vinculados, ataque imediato, release 80 ms e clipper final. Teto configurável −12 a −0,1 dBFS, padrão −1 dBFS.
- `juce::ScopedNoDenormals`, entrada saneada, saída saneada, NaN/Inf → silêncio, amostras abaixo de 1e-20 → zero. Segurança aplicada ao fim de `processBlock`, bypass interno e bypass do host. A saída não preparada é silêncio. Recuperação de estados do motor quando uma saída inválida é detectada.
- Buffer de trabalho pré-alocado; blocos do host divididos em fatias de no máximo 512 amostras. UI não acessa estados do DSP diretamente, apenas medidas atômicas.

## Compilação no GitHub (somente Windows)

1. Extraia o ZIP e coloque **o conteúdo da pasta `ResonanzMelodine`** na raiz de um repositório GitHub. Preserve `.github/workflows/windows-vst3.yml` e `native/resonanz`.
2. Envie o conteúdo ao GitHub. Em **Actions → Resonanz Melodine - Windows VST3 → Run workflow**, execute a compilação. Ela também roda automaticamente em alterações do código nativo.
3. O fluxo usa Windows Server 2022, Visual Studio 2022, C++17, CMake e arquitetura x64; baixa JUCE 8.0.6 e Signalsmith Stretch 1.4.0 em versões fixadas. Requer acesso à internet.
4. Após testes e compilação bem-sucedidos, baixe o artefato **Resonanz-Melodine-Windows-x64**. O artefato do GitHub contém o ZIP do bundle `.vst3`.
5. Copie **a pasta inteira** `Resonanz Melodine.vst3` para `C:\Program Files\Common Files\VST3\` e refaça a busca de plugins na sua DAW.

O fluxo está preparado, mas não foi executado numa conta GitHub pelo gerador deste projeto. Não há garantia de binário até esse fluxo terminar e o plugin ser validado numa DAW Windows real.

## Compilação local Windows

Instale Visual Studio 2022 com **Desktop development with C++**, Windows SDK, Git e CMake 3.24+; na raiz extraída:

```powershell
cmake -S native/resonanz -B build-native -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build-native --config Release --parallel 2
ctest --test-dir build-native -C Release --output-on-failure
```

Bundle: `build-native/ResonanzMelodine_artefacts/Release/VST3/Resonanz Melodine.vst3`.

## Testes e validação

`Tests/DspTests.cpp` testa NaN, infinito, denormals, teto −1 dBFS, detecção 220 Hz, silêncio, escalas e estabilidade do modelo, em 44,1/48/96/192 kHz. Estes testes portáveis foram executados no ambiente Linux de preparação. Para reproduzir:

```sh
g++ -std=c++17 -O2 -fno-fast-math -I native/resonanz/Source native/resonanz/Tests/DspTests.cpp -o dsp-tests
./dsp-tests
```

`Tests/ProcessorTests.cpp` é executado pelo fluxo Windows: instancia o processador real, injeta NaN/Inf/denormals e sinal acima de 0 dBFS nos três caminhos (normal/bypass interno/bypass do host), em mono/estéreo, blocos 127/1025, e verifica teto, finitude e restauração de estado. Não confundir testes DSP portáveis com validação do bundle VST3 completo.

Antes de distribuir, execute também um validador VST3/pluginval e teste carregamento, automação, compensação de latência, mudanças de buffer, retomada de sessão e áudio real numa DAW Windows (por exemplo REAPER). Comece com volume baixo e material gravado, não diretamente em PA ou fones de alta potência.

## Limites importantes

Esta versão prioriza **tempo real**, não inclui captura/edição de notas em linha do tempo, ARA, edição polifônica, separação de instrumentos nem equivalência funcional ao Melodyne. A voz deve ser monofônica; acorde/duas vozes não são fontes adequadas. Estéreo é processado conjuntamente e o detector usa a soma dos canais: sinais em contrafase podem anular a detecção.

A janela espectral é 40 ms e o passo é 10 ms, com cálculo dividido; a latência reportada ao host é `inputLatency()+outputLatency()` e soma-se ao tempo necessário para estimar pitch. Não é monitoramento de latência zero. O parâmetro Resposta controla a suavização, não a latência total.

O limiter é de **pico amostral**, não true-peak/oversampled, não mede LUFS e não garante proteção física dos equipamentos. Bypass mantém latência e proteção, portanto não é bit-perfect. O limiter/clipper não é desativável. O modelo físico é simplificado e pode mudar bastante o timbre. A faixa de amostragem prevista é 8–192 kHz; a validação cobriu 44,1–192 kHz.

## Licenças

O código autoral deste projeto é AGPL-3.0-or-later. JUCE 8.0.6 exige cumprimento da AGPLv3 ou licença comercial JUCE apropriada; a opção comercial não é incluída. Não distribua um plugin fechado sem resolver a licença JUCE. Signalsmith Stretch e Signalsmith Linear são MIT. Consulte `LICENSE.md` e os textos originais das dependências baixadas.
