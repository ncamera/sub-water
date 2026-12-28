# Pelagic · The Glass Choir

A short third-person survey dive for Windows. Guide the brass-ribbed Gannet No. 7 through a drowned observatory. Start at the Orrery, rise above the instrument and follow the marker to Meridian Gate, then head toward Tide Spire. At each site approach within **13 metres**, send a sonar pulse and wait for the return. Record each signal to complete the survey.

![Moonwake, with the submerged instrument ahead](Study/Moonwake.png)

## Play

Start `Saved/StagedBuilds/Windows/Pelagic.exe` after packaging. Keep its sibling folders with the launcher. Press **Escape** for settings. Use Tab and Shift+Tab to change pages, arrows to navigate and change values, Enter to select, or click and drag. F5 applies changes. F9 requests a reset to defaults. Display changes require confirmation within 15 seconds. Escape can cancel a pending change. F10 opens a quit prompt.

| Default control | Action |
| --- | --- |
| Mouse, W A S D | Turn, pitch, propel and strafe |
| Space, C, left Shift | Rise, descend and boost |
| E, Q | Send sonar, record a locked sample |
| F, 1, 2, 3 | Switch the lamp or choose Moonwake, Cinnabar or Noctiluca |
| H, M, R | Toggle instruments, mute or restart the survey |

The camera starts at 83° with an 11 m chase distance. At 1× sensitivity a count turns the vessel by 0.0012 radians. Try **Level travel** to maintain depth while looking up or down. Hold or toggle boost, rebind keys, adjust each mouse axis, invert pitch, change instrument size and contrast, reduce motion, or hide prompts. Keyboard shortcuts in the table are defaults. The on-screen hints follow your bindings.

![Camera settings during the input test with 2× horizontal sensitivity and vertical inversion](Study/Camera.png)

**Audio** provides master, engine, water, effects and sonar levels. Test sonar to preview the mix. Background audio starts off. Enabling it and applying settings lets the standalone game keep playing sound while unfocused. The game uses the default Windows playback device. Audio does not substitute for the visible return, cooldown or contact prompt.

## Build

Use Unreal Engine 5.9.0, Visual Studio 2022 Build Tools 17.14 with the x64 C++ toolset, Windows SDK 10.0.26100 and PowerShell 7. Python and .NET ship with the engine. Set `UE_ROOT` to the engine directory if automatic discovery fails.

Run from the repository root with the editor closed.

```powershell
./Ocean/dev.ps1 prepare
./Ocean/dev.ps1 play -Width 1600 -Height 900
```

The first command compiles PelagicEditor and generates `Content/Generated/M_Pelagic.uasset`. Rerun `material` after shader or graph changes and `build` after C++ changes. The empty entry level populates at runtime. Run `editor` and press Play to view it inside Unreal.

```powershell
./Ocean/dev.ps1 package
./Ocean/dev.ps1 play -Packaged
```

Packaging stages a Win64 Development build. Close the running game first. Unreal cleans the staging directory. The script backs up prior staged preferences under `Saved/BeforePackage-*` and copies them back after success. Keep captures and logs you need elsewhere. Use the executable or `play -Packaged` without dimensions to respect the saved window mode.

## Verification

| Command after `./Ocean/dev.ps1` | Coverage |
| --- | --- |
| `test` | Standalone MSVC tests for steering, pitch, abrupt reversals, contact, misses, clearance, impact, three fauna exclusion zones, school avoidance, lamp cutoff, mesh integrity and the route through three stations at 30, 60 and 144 simulation steps per second |
| `inspect` | Seven geometry batches in a fixed-pose D3D11 pass with GPU timestamps. Excludes Unreal, post-processing, audio, UI and presentation |
| `gallery -Packaged -Width 1280 -Height 720` | Nine clean views. Add `-Film` for seven camera moves saved as 672 frames under `Reel/Shot%04d.png`. Encode at 24 fps. Captures are silent |
| `check -Packaged -Width 1280 -Height 720` | Unreal controller events for sensitivity, pitch inversion, idle drift, lamp, pause, tab navigation and resume. Checks shortcuts, menu logic and main mix output. Writes six menu screenshots |
| `bench -Packaged -WithHUD` | D3D12 at 2560 × 1440, simulated approach with instruments and audio, lamp toggles and one successful return. Without `-WithHUD` it disables both. Remove `-Packaged` to use the editor game binary |

Gallery, benchmark and input tests render offscreen by default. Use `-Visible` only to watch a run. The `play` and `editor` commands open interactive windows.

To make the 28-second silent study locally with FFmpeg on PATH, run the following commands from the repository root after packaging. The reel uses fixed camera moves and animation time. It cannot measure gameplay frame pacing.

```powershell
./Ocean/dev.ps1 gallery -Packaged -Film -Width 1280 -Height 720
ffmpeg -framerate 24 -i 'Ocean/Saved/StagedBuilds/Windows/Pelagic/Saved/Reel/Shot%04d.png' -frames:v 672 -c:v libx264 -preset fast -crf 16 -pix_fmt yuv420p -movflags +faststart -an Ocean/Saved/GlassChoir.mp4
```

The controller check injects events at Unreal's player controller. A real mouse, cursor drag, display-mode rollback, a relaunch after saving, output routing and comfort still need hands-on validation. For the automated audio runs only, the script keeps game audio active while the test window is unfocused. It does not change the Windows mixer.

The timing route bypasses saved menu preferences for reproducibility. It defaults to High water detail and 100% internal resolution. To compare one change at a time, pass `-WaterDetail 0` for Low, `-WaterDetail 1` for Medium, or `-RenderScale 75`. Each look starts at the same pose, warms for 180 frames and measures 600 wall-clock intervals. Simulation advances by 1/60 s at each step. Captures and CSVs use `Dive0` through `Dive2` with instruments and `Style0` through `Style2` without. Copy outputs before repeating. See `Saved/StagedBuilds/Windows/Pelagic/Saved` for packaged runs and `Saved` for editor runs.

### Measured results

Windows 10, Ryzen 9 7900X, GeForce RTX 4070 12 GB, driver 581.08, Unreal 5.9.0 Win64 Development, D3D12 SM5. Offscreen output was 2560 × 1440 in each run. Instruments and audio were enabled. The [measurements](Study/Measurements.csv) contain median, p95 and p99 for 7,200 frame intervals total. Run order is significant.

| Water detail and scale | Moonwake p95 | Cinnabar p95 | Noctiluca p95 |
| --- | ---: | ---: | ---: |
| High 100% | 6.58 ms | 6.47 ms | 6.47 ms |
| Low 100% | 6.05 ms | 5.94 ms | 5.52 ms |
| High 75% | 5.26 ms | 5.09 ms | 5.90 ms |
| High 100% repeat | 6.65 ms | 6.38 ms | 6.55 ms |

On this approach, Low water at native resolution lowered both the median and p95 for all three looks compared with both High runs. Reducing internal resolution lowered p95 but gave mixed median results. High at native resolution met the target in both runs. These offscreen intervals exclude display presentation and cannot predict input latency, sustained play near the later stations or the cost on other hardware.

The packaged input check verified startup silence with a simulated muted preference, 26 audible buffers of sustained ambience and 25 silent buffers after mute. A separate editor run passed. This test uses Unreal's main submix and cannot confirm the listener's playback device.

### Acceptance scenarios

| Goal | Check |
| --- | --- |
| G-PILOT | Turn in place, pitch near the bed and boost obliquely against an arch. The camera retracts and recovers. The vessel slides instead of entering stone. |
| G-CONTACT | Ping at spawn. Check the miss, approach the marker and ping again. Verify both visual and audible response. Log every sample and repeat while muted. |
| G-READ | Check the vessel, beacon, leviathan and controls at 720p and 1440p. Check the reduced-motion and high-contrast variants. |
| G-FRAME | Target p95 frame interval ≤16.67 ms per look on RTX 4070 at 1440p. Repeat tests in a shipping build and across target hardware before a release claim. |

This is a bounded development prototype. Collision uses a triangle hierarchy for the reef, simplified volumes for large animals and a sphere for the vessel. Small fish avoid the hull visually. Suspended debris can pass through objects. There is no campaign, save system for survey progress, surface transition, on-foot mode or controller support.

See the [art guide](ArtDirection.md), [PC comparison](PCDesign.md) and [technique matrix](Techniques.md). Geometry and audio are generated in code. The hand-drawn [plate illustrations](Tools/TypePlates.py) ship as a small glyph font. [Bellefair](Content/Type/Bellefair-OFL.txt), [Alegreya Sans](Content/Type/AlegreyaSans-OFL.txt) and [Crimson Text](Content/Type/CrimsonText-OFL.txt) are distributed under their respective SIL Open Font Licenses.
