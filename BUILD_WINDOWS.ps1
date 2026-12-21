$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$build = Join-Path $root "build"
$cmakeArgs = @("-S", $root, "-B", $build, "-G", "Visual Studio 17 2022", "-A", "x64")
if ($env:DRAVOX_JUCE_SOURCE_DIR) {
    $cmakeArgs += "-DDRAVOX_JUCE_SOURCE_DIR=$env:DRAVOX_JUCE_SOURCE_DIR"
    Write-Host "Usando JUCE local: $env:DRAVOX_JUCE_SOURCE_DIR"
}
cmake @cmakeArgs
if ($LASTEXITCODE -ne 0) { throw "Falha na configuração CMake: $LASTEXITCODE" }
cmake --build $build --config Release --parallel
if ($LASTEXITCODE -ne 0) { throw "Falha na compilação: $LASTEXITCODE" }
Write-Host "Compilação concluída. Procurando VST3..."
$vst3 = Get-ChildItem $build -Recurse -Directory -Filter "*.vst3"
if (-not $vst3) { throw "Compilação terminou sem gerar um bundle VST3." }
$module = Get-ChildItem $vst3[0].FullName -Recurse -File -Filter "*.vst3"
if (-not $module) { throw "Bundle VST3 encontrado, mas sem o módulo binário esperado." }
$vst3 | Select-Object -ExpandProperty FullName
