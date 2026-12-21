# DRAVOX FORGE PRO 2027 — development status

The current source integrates the MixAura-derived YIN/TD-PSOLA `TuneEngine` with the DRAVOX JUCE processor, interactive UI, 50 factory programs, parameter state, and mono/stereo processing. The UI includes live pitch history, measured input/output peaks, APVTS-attached controls, Auto-Key confirmation and 13 scale choices.

The DSP's Live and Studio profiles are both implemented. At 48 kHz their fixed engine latencies are approximately 25.0 ms and 34.9 ms. A stricter Auto-Key confidence gate avoids confirming an ambiguous early key; its synthetic regression remains below 4.5 seconds for the tested melody.

The local Linux x86-64 VST3 and Standalone build succeeded. The expanded portable CTest suite passed 14/14, and all 50 DRAVOX JSON presets passed the static validator. See `BUILD_RESULT_THIS_RUN.md` for measured facts and limitations.

Not yet validated: Windows host loading (planned as a required GitHub release build), FL Studio, real vocal audio, DAW CPU/dropout, multi-instance/session soak, and independent spectral formant shifting. Presence/Body are broad tone filters and are intentionally described as such.
