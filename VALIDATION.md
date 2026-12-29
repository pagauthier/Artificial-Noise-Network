# ANN 2.2.0 prototype checks

Run `RACK_DIR=/path/to/Rack-SDK bash tools/test-linux.sh` in a copy of the source tree on Linux with the matching SDK, make, a C++ compiler, jq and zstd.

Verified with the Linux x64 Rack 2.6.6 SDK

- Core tests for the four original processors including 112 stress configurations.
- Six Rack models and widget layouts, ten SVG resources, control counts and bounds.
- GENOME handshakes in both processing orders. Target isolation for feedback, delay, damping and bias. A/B capture and interpolation on the original processor path.
- Reservoir JSON round trip and acceptance of a synthetic 216-gene legacy array. Existing slugs, parameter IDs and the original four TARGET values are preserved. Keep backups of old patches.
- Reservoir impulse tail, clearing and per-channel polyphonic equality at 44.1, 48 and 96 kHz. Output bounds under 84 matrix, activation and delay law combinations with freeze and mutation.
- Shell syntax and six self-contained SVG illustrations in the guide.

Still to check on macOS

- Build locally, install in Rack and reopen a copy of an actual 2.1 patch. Check animated rendering, CPU load, audible transitions, CV and reverb character. The nominal decay parameter is not a measured RT60.
- Test the ZIP on a second Mac of the same architecture, including macOS security prompts and the guide in Safari. The source archive contains no binaries.
