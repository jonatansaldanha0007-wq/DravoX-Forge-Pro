# Install DRAVOX FORGE PRO 2027

## Windows x64

1. Extract the release ZIP.
2. Copy the complete `Windows-x64/VST3/DRAVOX FORGE PRO 2027.vst3` folder to:
   `%CommonProgramFiles%\VST3`
3. Restart or rescan plug-ins in the DAW.
4. Use the optional Standalone executable from `Windows-x64/Standalone`.

Windows package contents must be produced by the tagged Windows x64 CI job.
The Windows host may require the Microsoft Visual C++ x64 Redistributable.

## Linux x64

1. Extract the release ZIP.
2. Copy the complete `Linux-x64/VST3/DRAVOX FORGE PRO 2027.vst3` folder to:
   `~/.vst3`
3. Rescan plug-ins in the host.
4. The optional Standalone executable is in `Linux-x64/Standalone`.

The Linux bundle links to system libraries supplied by the Linux distribution.

## Verification

Do not move only the `.so`/`.dll` from inside the bundle. The VST3 bundle includes
metadata and the platform module. The package identifies its architecture in the
folder names. FL Studio and other DAW compatibility must be verified on the
target operating system; package generation alone is not a host validation.
