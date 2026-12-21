$ErrorActionPreference = "Continue"
Write-Host "`n=== AUDITORIA DO AMBIENTE — DRAVOX FORGE PRO 2027 ===" -ForegroundColor Cyan
Write-Host "Data: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')"
Write-Host "Windows: $((Get-CimInstance Win32_OperatingSystem).Caption)"
Write-Host "Versao: $([Environment]::OSVersion.Version)"
Write-Host "Arquitetura SO: $env:PROCESSOR_ARCHITECTURE"

function Show-CommandVersion([string]$Name, [string]$Args = "--version") {
    $cmd = Get-Command $Name -ErrorAction SilentlyContinue
    if ($cmd) {
        Write-Host "`n[$Name] encontrado: $($cmd.Source)" -ForegroundColor Green
        try { & $Name $Args 2>&1 | Select-Object -First 3 } catch { Write-Host $_ }
    } else {
        Write-Host "`n[$Name] NAO encontrado no PATH" -ForegroundColor Yellow
    }
}
Show-CommandVersion "git" "--version"
Show-CommandVersion "cmake" "--version"
Show-CommandVersion "ninja" "--version"
Show-CommandVersion "python" "--version"
Show-CommandVersion "blender" "--version"

Write-Host "`n=== VISUAL STUDIO / MSVC ==="
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    & $vswhere -latest -products * -property installationPath
    & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
} else { Write-Host "vswhere nao encontrado; Visual Studio pode nao estar instalado." -ForegroundColor Yellow }

$vsDevCmd = Get-ChildItem "${env:ProgramFiles}\Microsoft Visual Studio\2022" -Filter VsDevCmd.bat -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
if ($vsDevCmd) { Write-Host "VsDevCmd: $($vsDevCmd.FullName)" } else { Write-Host "VsDevCmd do VS2022 nao localizado." -ForegroundColor Yellow }

Write-Host "`n=== CAMINHOS COMUNS ==="
$paths = @(
  "$env:ProgramFiles\Blender Foundation\Blender",
  "$env:ProgramFiles\Image-Line\FL Studio",
  "$env:ProgramFiles\CMake\bin\cmake.exe",
  "$env:ProgramFiles\Git\cmd\git.exe",
  "$env:ProgramFiles\Microsoft Visual Studio\2022"
)
foreach ($path in $paths) {
    if (Test-Path $path) { Write-Host "[OK] $path" -ForegroundColor Green }
    else { Write-Host "[--] $path" }
}

Write-Host "`n=== JUCE ==="
$jucePaths = @("$env:USERPROFILE\JUCE", "$env:USERPROFILE\Documents\JUCE", "C:\JUCE")
$found = $false
foreach ($path in $jucePaths) {
    if (Test-Path $path) { Write-Host "[OK] $path" -ForegroundColor Green; $found = $true }
}
if (-not $found) { Write-Host "Nenhuma pasta JUCE nos caminhos comuns. Tudo bem: o CMake deste projeto baixa JUCE 8.0.6." }

Write-Host "`n=== FIM DA AUDITORIA ==="
Write-Host "Copie todo o texto acima e envie na conversa."
