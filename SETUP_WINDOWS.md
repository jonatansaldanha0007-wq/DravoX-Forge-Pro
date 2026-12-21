# Windows x64 build setup

1. Instale Visual Studio 2022 Community com o workload **Desenvolvimento para desktop com C++** (MSVC v143 e Windows 10/11 SDK).
2. Instale CMake 3.22+ e Git for Windows.
3. Extraia esta pasta em `C:\AudioDev\DRAVOX_FORGE_PRO_2027`.
4. Abra PowerShell na pasta e execute:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\CHECK_ENVIRONMENT.ps1
```

5. Se o diagnóstico mostrar CMake, Git e Visual Studio, execute:

```powershell
.\BUILD_WINDOWS.ps1
```

6. Confirme que o bundle `.vst3` contém o módulo `x86_64-win` antes de instalá-lo. A compilação não comprova compatibilidade com FL Studio; verifique no host e registre erros/dropouts antes de declarar suporte.

Envie o relatório do diagnóstico e qualquer erro de compilação. Não instale manualmente JUCE em uma pasta aleatória: o CMake baixa a versão fixada 8.0.6 durante a primeira configuração.


## Compilação offline com JUCE local

Se o computador não tiver acesso ao GitHub, baixe/instale JUCE 8.0.6 por um meio autorizado e informe a pasta raiz que contém `CMakeLists.txt`:

```powershell
$env:DRAVOX_JUCE_SOURCE_DIR = "C:\caminho\para\JUCE"
.\BUILD_WINDOWS.ps1
```

O CMake também procura primeiro um pacote JUCE já instalado. Sem uma cópia local ou pacote instalado, ele tenta buscar JUCE 8.0.6 pela rede.
