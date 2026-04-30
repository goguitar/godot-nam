# Configs

Put NAM chain presets/config files here (or inside `res://models/pre_fx` and `res://models/post_fx`).

Suggested pattern:

```json
{
  "amp": "res://models/amps/MyAmp.nam",
  "cab": "res://models/cabinets/MyCab.wav",
  "pre_fx": ["res://models/pre_fx/comp.json"],
  "post_fx": ["res://models/post_fx/delay.json"]
}
```

`AudioEffectNAM` only loads the NAM model file directly today. Cabinet and pedal files are listed in the demo UI for workflow/testing.
