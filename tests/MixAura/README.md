# MixAura DSP regression suite ported into DRAVOX

These tests exercise the portable DSP engine transferred from the supplied SONIVEX MIXAURA project.
They are standalone C++17 tests and do not require JUCE. Build each test with the matching .cpp and
`Source/DSP/MixAura` include path. The factory preset JSON for DRAVOX remains the 50-entry source of
program names and settings; the MixAura `Presets.h` table is retained only as an upstream regression fixture.


## Auditoria DRAVOX
- `python3 tests/MixAura/validate_dravox_presets.py` valida o JSON real de 50 presets, agrupamento, domínios Natural/Hard e referências a artistas.
- `EngineParameterSanitizationTests.cpp` valida proteção contra NaN/Inf, enums inválidos e parâmetros fora de faixa:
  `g++ -std=c++17 -O2 -ISource/DSP/MixAura tests/MixAura/EngineParameterSanitizationTests.cpp Source/DSP/MixAura/TuneEngine.cpp -o sanitize_test`
- `EngineFuzz100k.cpp` executa 120.000 blocos DSP aleatórios. A tabela `Presets.h` nele é fixture upstream do MixAura; o JSON DRAVOX é validado separadamente pelo script acima.


## Build offline com CMake (sem JUCE)

Para compilar e executar a suíte DSP em qualquer plataforma com CMake e um compilador C++17, sem baixar dependências:

```bash
cmake -S . -B build/dsp -DDRAVOX_BUILD_PLUGIN=OFF -DDRAVOX_BUILD_DSP_TESTS=ON
cmake --build build/dsp --parallel
ctest --test-dir build/dsp --output-on-failure
```

O plugin VST3/Standalone continua sendo configurado com `DRAVOX_BUILD_PLUGIN=ON` (padrão) e requer JUCE 8.0.6.
