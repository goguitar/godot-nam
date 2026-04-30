# Rock Guitar Dataset (for demo/testing)

Place your rock guitar test recordings in this folder:

- `res://test_data/rock_guitar/*.wav`
- `res://test_data/rock_guitar/*.ogg`
- `res://test_data/rock_guitar/*.mp3`

The demo scene (`res://demo/nam_demo.tscn`) uses this folder for both manual demo playback and automated `--nam-demo-test` checks.

If this folder is empty, scene tests intentionally fail so missing test media is visible in CI/local runs.
