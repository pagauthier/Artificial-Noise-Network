# Artificial-Noise-Network
Modules for VCV rack, focusing on using artificial neural network as audio distortions and effect processors.

These are vibe coded modules, built and tested on Mac M3, USE AT YOUR OWN RISK. I cannot take any responsability.

# ANN 2.2.0 — Artificial Noise Network
Private prototype for VCV Rack 2 on macOS · Philippe-Aubert Gauthier

## Install a tester ZIP

You need VCV Rack 2 for Mac. Use Rack 2.6.6 or a compatible later 2.x release.
This is a Rack extension. It runs inside Rack. No compiler, Homebrew, or SDK is needed for the tester ZIP.

1. Unzip the tester package. Find the single file ending in `.vcvplugin`. Keep that file intact. If the folder contains `src` and no plugin, you have the source package. See the build instructions below.
2. Open Rack once, choose **Help → Open user folder**, then quit Rack completely. Back up your patches and any previous ANN installation before upgrading. This version replaces ANN 2.1 under the same plugin identifier.
3. In the user folder, copy the `.vcvplugin` file into the matching folder below. Choose the architecture of **Rack**, including when running under Rosetta. Do not put it inside the extracted ArtificialNoiseNetwork subfolder.
4. Relaunch Rack. In an empty patch, double-click the background and search for **ANN**. Look for Spectral, Temporal, Feature, Recurrent, Reservoir and Genome.
5. Open **ANN-Guide.html** in a browser. The illustrations work offline.

| Rack build | Folder relative to the Rack user folder |
| --- | --- |
| Apple Silicon, native | `plugins-mac-arm64` |
| Intel or Intel Rack under Rosetta | `plugins-mac-x64` |

The usual user folder is `~/Library/Application Support/Rack2/`. Use Finder → Go → Go to Folder.
See [Rack installation instructions](https://vcvrack.com/manual/Installing).

## First sound

Start with monitoring low. Connect Reservoir L and R outputs to your audio interface through a mixer or limiter. Press EXCITE. Patch a sound to L/M. Change MEAN and SPREAD. Put Genome directly against the right edge of Reservoir and check LINK. Press CAP-A, choose Delays under TARGET, press MUTATE, wait a moment, press CAP-B, then sweep MORPH. Feedback can sustain or grow, especially in Free mode. Reduce REGEN and press CLEAR if needed.

## Build the source on a Mac

Use a native Terminal in the unzipped folder containing this README and the Makefile. Use a path without spaces. Quit Rack before installing. If you already built ANN, reuse your installed tools.

1. Install Apple Command Line Tools with `xcode-select --install` if missing. Wait for installation to finish.
2. With [Homebrew](https://brew.sh) installed, run `brew install jq zstd`. A first build may take a while.
3. Choose the command you need below. The scripts download the matching Rack 2.6.6 SDK once. Alternatively export RACK_DIR pointing to an extracted Mac Rack SDK without spaces.

| Command | Result |
| --- | --- |
| `bash build-mac.sh` | Build and install for the current user. Restart Rack. |
| `bash build-mac.sh build` | Create a .vcvplugin in dist without installing. |
| `bash share-mac.sh` | Build and zip the plugin, this README, the illustrated guide and license in dist. |

Each build replaces **dist**. Copy your tester ZIP elsewhere before rebuilding. A native Apple Silicon build produces **ANN-2.2.0-mac-arm64.zip**. For an Intel build, run the script on an Intel Mac. Share only the matching tester ZIP privately. Test it on your own machine first. This prototype has no Developer ID notarization.

## Troubleshooting and feedback

- Missing modules? Check the Rack architecture, restart, then search for ArtificialNoiseNetwork in log.txt in the user folder. If macOS blocks a binary, keep security protections enabled and contact the sender or build locally.
- No LINK? Place GENOME on the immediate right, with no gap, and unbypass both modules. Use GENOME's own mutation controls while linked.
- To remove ANN, quit Rack and move ArtificialNoiseNetwork and any pending ANN .vcvplugin out of the architecture folder. Restore your previous installation and patch copies if needed.
- When reporting a problem include macOS, processor, Rack version and architecture, sample rate, module, patch steps and relevant log lines. Avoid sending private paths or unrelated logs.
