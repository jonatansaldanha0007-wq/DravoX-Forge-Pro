# DRAVOX FORGE PRO 2027 — parameter and audio status

## Audio signal path

`DravoxAudioProcessor::processBlock` maps APVTS values to the C++17 `TuneEngine`; the engine runs YIN pitch analysis, scale targeting, retune smoothing and TD-PSOLA. Output gain is smoothed after the engine. Audio and editor share telemetry through atomics; the editor never runs inside the audio callback.

## Functional controls

| ID | Function | Range / options |
|---|---|---|
| `tuneOn` | Bypass/tune enable | On/off |
| `autoKey` | Key detector | On/off |
| `scaleConfirmed` | Apply detected Auto-Key result | Set by Confirm Key button |
| `mode` | Correction behavior | Natural / Hard Tune |
| `processingMode` | DSP quality/latency profile | Live / Studio |
| `key` | Root note | C through B |
| `scale` | Musical scale | 13 supported scales |
| `note0`…`note11` | Per-pitch-class allow mask | On/off |
| `correction` | Retune amount | 0–100% |
| `retune` | Retune time | 0–400 ms |
| `fineTune` | Fine correction | -100 to +100 cents |
| `transpose` | Post-target semitone offset | -12 to +12 semitones |
| `flex` | Flex Tune | 0–100% |
| `humanize` | Sustained-note retune easing | 0–100% |
| `vibrato` | Natural vibrato amount | 0–100% |
| `naturalTracking` | Pitch detector threshold | 0–100% |
| `formant` | Broad presence tone control | 0–100%; not independent formant shifting |
| `throat` | Broad body/low tone control | 0–100%; not a vocal-tract model |
| `mix` | Wet/dry | 0–100% |
| `output` | Post-DSP output gain | -24 to +12 dB |

The first three scale choice indices remain Major, Minor and Chromatic to preserve saved-state compatibility. Additional supported scales follow those choices.

## Factory programs and state

The 50-entry JSON is embedded in the plugin and exposed as host programs. The program selector loads mapped values through host-notifying parameter changes. APVTS serializes parameter state and the current program index. The static JSON validator checks all 50 entries, names, enums, families, and ranges. The UI's preset selector and all APVTS controls use JUCE attachments or the processor program API.

Fields `formant_pct` and `throat_pct` currently control broad presence/body tone shaping, not independent spectral-envelope or vocal-tract formant shifting. The saved parameter IDs remain unchanged for compatibility.

## Live / Studio behavior

Live sets the engine's low-latency quality profile immediately. Studio uses the high-quality profile and changes only after a quiet input interval while the host is stopped, or when transport position is unavailable. At 48 kHz the fixed engine latencies are approximately 25.0 ms Live and 34.9 ms Studio; these are DSP values, not host/round-trip latency measurements.

## Unvalidated product claims

- No Windows binary is produced locally in this Linux environment; the release workflow builds Windows x64 from the tagged source and must pass before publishing.
- No FL Studio host test, real-vocal listening, CPU/dropout measurement in a DAW, or multi-instance/session soak test has been performed.
- Synthetic tests do not establish parity with commercial products.
- The plugin currently supports monophonic pitch correction and mono/stereo buses.
