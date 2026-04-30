# Model Folder Layout

Keep all game-side tone assets in this tree.

- `res://models/amps/` - `.nam` amp models
- `res://models/cabinets/` - cabinet IR files (`.wav`, `.aif`, `.aiff`, `.flac`)
- `res://models/pre_fx/` - pre-amp effect config files (`.json`/`.preset`/`.toml`)
- `res://models/post_fx/` - post-amp effect config files (`.json`/`.preset`/`.toml`)

The `AudioEffectNAM` extension contains DSP/runtime code only.
Model and config data stay in game folders so you can swap them without rebuilding the addon.
