import json
import pathlib
import re
from collections import Counter

path = pathlib.Path(__file__).parents[2] / "Resources" / "Presets" / "Dravox_Presets_50.json"
data = json.loads(path.read_text(encoding="utf-8"))
presets = data.get("presets", [])
expected = data.get("count", 50)
assert len(presets) == expected == 50, f"expected 50 presets, got {len(presets)}"
names = [p.get("name", "").strip() for p in presets]
assert all(names), "preset with empty name"
assert len(set(names)) == 50, "duplicate preset names"

notes = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}
families = ["Funk BR", "Trap BR", "Rap / Hip-Hop", "Natural Studio", "Hard Tune / FX"]
family_order = [p.get("family") for p in presets]
assert all(f in families for f in family_order), "unknown preset family"
assert family_order == sorted(family_order, key=families.index), "preset families are not grouped in the intended order"

for i, p in enumerate(presets):
    assert p.get("root") in notes, f"{i}: invalid root"
    assert p.get("scale") in {"Major", "Minor", "Chromatic"}, f"{i}: unsupported scale"
    assert p.get("mode") in {"natural", "hard"}, f"{i}: unsupported mode"
    for key, lo, hi in (
        ("retune_ms", 0, 400), ("flex_tune_pct", 0, 100),
        ("humanize_pct", 0, 100), ("formant_pct", 0, 100),
        ("throat_pct", 0, 100), ("mix_pct", 0, 100),
    ):
        value = p.get(key)
        assert isinstance(value, (int, float)) and lo <= value <= hi, f"{i}: {key}={value}"
    if p["mode"] == "hard":
        assert p["retune_ms"] <= 8, f"{p['name']}: hard preset retune is not fast"
    else:
        assert p["retune_ms"] >= 8, f"{p['name']}: natural preset retune is unexpectedly hard"

artist_tokens = (
    "Will", "Ryan", "Meno K", "Lele JP", "Japa NK", "Matuê", "Veigh",
    "KayBlack", "Orochi", "Oruam", "Cabelinho", "Teto", "WIU",
    "TZ da Coronel", "Major RD", "Filipe Ret", "BK ", "Hungria",
    "Rashid", "Djonga", "Emicida", "L7nnon",
)
artist_named = [
    p["name"] for p in presets
    if any(token.casefold() in p["name"].casefold() for token in artist_tokens)
]
print(f"PASS: {len(presets)} DRAVOX presets; unique names; valid ranges; families grouped; Natural/Hard retune domains coherent.")
print("Modes:", dict(Counter(p["mode"] for p in presets)))
print("Families:", dict(Counter(p["family"] for p in presets)))
print(f"Artist/style references in names ({len(artist_named)}): " + ", ".join(artist_named))
print("WARNING: artist references are style labels, not official presets, endorsements or artist-approved settings.")
