# Pelagic · Undertow

Start beside a grove at 84 metres. Send a pulse with **E**. Watch the pods fold, the fish scatter and the leaves open again. Look toward a near fruit and tap **Q** to remove its seed. Aim at a fish before it turns away to catch it. Both require a clear path through the reef and a target within 6 m.

![Entering the orchard under the canopy](Study/Canopy.png)

The survey links three large blooms. Start at The Nursery, rise over its crown, turn toward Ember Shelf and follow the bearing to The Veil. At each site approach within **13 metres**, ping, wait for the return and press **Q**. A locked signal takes priority over collecting a specimen.

## Play

Start `Saved/StagedBuilds/Windows/Pelagic.exe` after packaging. Keep its sibling folders with the launcher. Press **Escape** for settings. Use Tab and Shift+Tab to change pages, arrows to navigate and change values, Enter to select, or click and drag. F5 applies changes. F9 requests a reset to defaults. Display changes require confirmation within 15 seconds. Escape can cancel a pending change. F10 opens a quit prompt.

| Default control | Action |
| --- | --- |
| Mouse, W A S D | Turn, pitch, propel and strafe |
| Space, C, left Shift | Rise, descend and boost |
| E, Q | Send sonar, record a locked signal or collect the nearest eligible specimen |
| F, 1, 2, 3 | Switch the lamp or choose Canopy, Honey or Cyanotype |
| H, M, R | Toggle instruments, mute or restart the survey |

Collection counts last for the current dive. Harvesting leaves the stem and husk in the scene. A caught fish stops swimming and leaves the school. Damage, injury and removal are simulation operations with automated tests. They have no weapon binding in this build.

![Juveniles crossing in front of the Nursery](Study/School.png)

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
| `test` | Standalone MSVC tests for steering, pitch, abrupt reversals, contact, misses, clearance, impact, three fauna exclusion zones, school avoidance, stem recovery, deformed blade edges, blocked targets, catch, harvest, damage, lamp cutoff, mesh integrity and the route through three stations at 30, 60 and 144 simulation steps per second |
| `inspect` | Seven geometry batches in a fixed-pose D3D11 pass with GPU timestamps. Excludes Unreal, post-processing, audio, UI and presentation |
| `gallery -Packaged -Width 1280 -Height 720` | Eleven clean views. Add `-Film` for seven camera moves saved as 672 frames under `Reel/Shot%04d.png`. Encode at 24 fps. Captures are silent |
| `check -Packaged -Width 1280 -Height 720` | Unreal controller events for sensitivity, pitch inversion, idle drift, lamp, pause, tab navigation, resume and successful sample collection. Checks shortcuts, menu logic and main mix output. Writes six menu screenshots and a collection frame |
| `bench -Packaged -WithHUD` | D3D12 at 2560 × 1440, simulated approach with instruments and audio, lamp toggles and one successful return. Without `-WithHUD` it disables both. Remove `-Packaged` to use the editor game binary |

Gallery, benchmark and input tests render offscreen by default. Use `-Visible` only to watch a run. The `play` and `editor` commands open interactive windows.

To make the 28-second silent study locally with FFmpeg on PATH, run the following commands from the repository root after packaging. The opening cut runs collection, sonar and propulsion through the game simulation. Subsequent shots use a detached camera. It cannot measure gameplay frame pacing.

```powershell
./Ocean/dev.ps1 gallery -Packaged -Film -Width 1280 -Height 720
ffmpeg -framerate 24 -i 'Ocean/Saved/StagedBuilds/Windows/Pelagic/Saved/Reel/Shot%04d.png' -frames:v 672 -c:v libx264 -preset fast -crf 16 -pix_fmt yuv420p -movflags +faststart -an Ocean/Saved/Undertow.mp4
```

The controller check injects events at Unreal's player controller. A real mouse, cursor drag, display-mode rollback, a relaunch after saving, output routing and comfort still need hands-on validation. For the automated audio runs only, the script keeps game audio active while the test window is unfocused. It does not change the Windows mixer.

The timing route bypasses saved menu preferences for reproducibility. It defaults to High water detail and 100% internal resolution. To compare one change at a time, pass `-WaterDetail 0` for Low, `-WaterDetail 1` for Medium, or `-RenderScale 75`. Each look starts at the same pose, warms for 180 frames and measures 600 wall-clock intervals. Simulation advances by 1/60 s at each step. Captures and CSVs use `Dive0` through `Dive2` with instruments and `Style0` through `Style2` without. Copy outputs before repeating. See `Saved/StagedBuilds/Windows/Pelagic/Saved` for packaged runs and `Saved` for editor runs.

### Measured results

Windows 10, Ryzen 9 7900X, GeForce RTX 4070 12 GB, driver 581.08, Unreal 5.9.0 Win64 Development, D3D12 SM5. Offscreen output was 2560 × 1440 in each run. Instruments and audio were enabled. The [measurements](Study/Measurements.csv) contain median, p95 and p99 for 7,200 frame intervals total. Run order is significant.

| Water detail and scale | Canopy p95 | Honey p95 | Cyanotype p95 |
| --- | ---: | ---: | ---: |
| High 100% | 3.35 ms | 3.45 ms | 3.33 ms |
| Low 100% | 3.20 ms | 3.21 ms | 3.09 ms |
| High 75% | 3.13 ms | 3.44 ms | 3.17 ms |
| High 100% repeat | 3.42 ms | 3.45 ms | 3.43 ms |

Both High runs used FXAA. They met the frame budget at native resolution. Low saved 0.15–0.34 ms at p95 at the expense of shafts, short sea grass and plankton. Reducing internal resolution gave little benefit in Honey. Keep native resolution as the starting point here.

The [earlier build](https://github.com/ncamera/sub-water/blob/46b9428/Ocean/Study/Measurements.csv) measured 6.38–6.65 ms at p95 in its two High runs. The scene, lighting and antialiasing all changed. This comparison cannot isolate the cost of individual changes. These offscreen intervals exclude display presentation and cannot predict input latency, sustained play near the later stations or the cost on other hardware.

The packaged input check verified startup silence with a simulated muted preference, 26 audible buffers of sustained ambience and 25 silent buffers after mute. A separate editor run passed. This test uses Unreal's main submix and cannot confirm the listener's playback device.

### Acceptance scenarios

| Goal | Check |
| --- | --- |
| G-PILOT | Turn in place, pitch near the bed and boost obliquely against an arch. The camera retracts and recovers. The vessel slides instead of entering stone. |
| G-CONTACT | Ping at spawn. Check the miss, approach the marker and ping again. Verify both visual and audible response. Log every sample and repeat while muted. |
| G-READ | Check the vessel, beacon, leviathan and controls at 720p and 1440p. Check the reduced-motion and high-contrast variants. |
| G-FRAME | Target p95 frame interval ≤16.67 ms per look on RTX 4070 at 1440p. Repeat tests in a shipping build and across target hardware before a release claim. |

This is a bounded development prototype. Collision uses a triangle hierarchy for the reef, simplified volumes for large animals and a sphere for the vessel. The small school steers with local velocity, steering memory and collision queries. Blades bend around the pressure hull. Thin plant tips and suspended particles can still intersect other objects. There is no campaign, save system for survey progress, surface transition, on-foot mode or controller support.

See the [art guide](ArtDirection.md), [PC comparison](PCDesign.md) and [technique matrix](Techniques.md). Geometry and audio are generated in code. The interface uses Manrope Medium and Bold under the [SIL Open Font License](Content/Type/Manrope-OFL.txt).
