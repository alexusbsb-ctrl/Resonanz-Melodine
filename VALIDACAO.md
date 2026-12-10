# Validação de entrega

- DSP: testes de NaN, Inf, denormals, teto −1 dBFS, detector de 220 Hz, escalas e estabilidade modal aprovados em 44,1/48/96/192 kHz.
- Mesmos testes executados com AddressSanitizer e UndefinedBehaviorSanitizer: aprovados.
- Transposição Signalsmith Stretch +12 st: entrada 220 Hz, frequência detectada na saída 442,476 Hz (tolerância 3 Hz), latência reportada 2400 amostras a 48 kHz.
- PluginProcessor.cpp, PluginEditor.cpp e ProcessorTests.cpp: checagem de sintaxe aprovada com cabeçalhos JUCE 8.0.6 e Signalsmith Stretch 1.4.0 reais.
- Configuração GitHub Actions: exclusivamente Windows Server 2022 x64. Compilação completa do VST3 e testes do processador incluídos, mas não executados no Windows neste ambiente.
- Nenhum bundle VST3 binário acompanha este ZIP. Não foi feita validação numa DAW real; execute o fluxo Windows e a validação na DAW antes de distribuir ou usar em produção.
