# godot-nam

Godot 4.5 `AudioEffect` addon (`AudioEffectNAM`) implemented in C++ with Neural Amp Modeler core DSP.

## What this repo contains

- C++ GDExtension audio effect: `AudioEffectNAM`
- Demo + test scene: `res://demo/nam_demo.tscn`
- Game-side model/config folders:
  - `res://models/amps`
  - `res://models/cabinets`
  - `res://models/pre_fx`
  - `res://models/post_fx`
  - `res://configs`
  - `res://test_data/rock_guitar`

The addon binary contains program code only. `.nam` models and chain configs stay in the game folders.

## Knowledge base clones used

As requested, these were cloned to `/tmp` as references:

- `/tmp/neural-amp-modeler`
- `/tmp/NeuralAmpModelerPlugin`

## Build

```bash
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Output library is copied to `addons/godot_nam/bin/`.

## Enable in Godot

1. Open project in Godot 4.5.
2. Ensure `res://addons/godot_nam/godot-nam.gdextension` is loaded by the editor.
3. Open **Audio** panel and manually add `AudioEffectNAM` to bus `Guitar Input`.

## Demo / Test scene

Use `res://demo/nam_demo.tscn` for both demo and testing:

- Top left: amps (`res://models/amps`)
- Bottom left: cabinets (`res://models/cabinets`)
- Top right: pre-amp pedal effects (`res://models/pre_fx`)
- Bottom right: post-amp effects (`res://models/post_fx`)
- Center: VU meter + controls + dataset playback

### Automated scene test mode

Run the same scene with:

```bash
godot4 --path . --headless --quit-after 120 -- --nam-demo-test
```

It validates:

- `AudioEffectNAM` class registration
- required asset list folders
- rock guitar dataset presence
- manual bus effect placement

## Current implementation notes

- `AudioEffectNAM` loads a mono `.nam` model file from `model_path`.
- The effect runs one NAM model per stereo channel.
- Cabinet/pre/post effect folders are enumerated in demo UI and ready for chain integration.
