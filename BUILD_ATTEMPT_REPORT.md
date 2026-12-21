# Histórico da tentativa inicial de build — supersedido pelo estado atual

Data da tentativa: 21/12/2026

## Resultado confirmado

- CMake configurou o projeto em modo DSP independente de JUCE.
- GCC 14.2.0 compilou os 9 executáveis de teste.
- CTest com GCC: **9/9 testes aprovados**.
- Clang 17.0.0 compilou os 9 executáveis de teste.
- Validador de presets: **50/50 presets aprovados**, nomes únicos, famílias agrupadas e faixas de parâmetros válidas.
- O CMake agora aceita JUCE instalado (`find_package`) ou uma cópia local via `DRAVOX_JUCE_SOURCE_DIR`, antes de tentar baixar JUCE.
- O script `BUILD_WINDOWS.ps1` aceita `DRAVOX_JUCE_SOURCE_DIR` para compilar em ambiente Windows offline com JUCE já disponível.

## Limitação que bloqueou o VST3

A compilação completa foi tentada com `DRAVOX_BUILD_PLUGIN=ON`. O CMake tentou clonar JUCE 8.0.6 de `https://github.com/juce-framework/JUCE.git` e repetiu a tentativa três vezes. Todas falharam com:

`Could not resolve host: github.com`

Também foi feita busca local por `juce_audio_processors.h`, `juce_core.h` e `JUCEConfig.cmake`; nenhuma instalação/cópia local de JUCE foi encontrada.

Por isso, **não foi gerado nem validado um `.vst3` ou Standalone** nesta sessão. Não confundir os executáveis de testes DSP com o plugin.

## Como concluir quando JUCE estiver disponível

Com uma cópia do JUCE 8.0.6 no computador:

```powershell
$env:DRAVOX_JUCE_SOURCE_DIR = "C:\caminho\para\JUCE"
.\BUILD_WINDOWS.ps1
```

Ou diretamente com CMake:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DDRAVOX_JUCE_SOURCE_DIR="C:\caminho\para\JUCE"
cmake --build build --config Release --parallel
```

Se JUCE estiver instalado como pacote CMake, o projeto tenta encontrá-lo automaticamente via `find_package(JUCE CONFIG)`.

## Testes DSP incluídos

1. DravoxScaleTests
2. DravoxKeyDetectorTests
3. DravoxPsolaBoundaryTests
4. DravoxParameterSanitizationTests
5. DravoxLatencyModeTests
6. DravoxSmokeLiveStudio
7. DravoxEngineFuzz
8. DravoxStress20k
9. DravoxStress32k

Comando para repetir:

```bash
cmake -S . -B build-dsp -G Ninja -DDRAVOX_BUILD_PLUGIN=OFF -DDRAVOX_BUILD_DSP_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-dsp --parallel 2
ctest --test-dir build-dsp --output-on-failure
python3 tests/MixAura/validate_dravox_presets.py
```
