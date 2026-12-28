# Pelagic technique guide

The Glass Choir takes place entirely below the surface. Its most important lighting tests are whether a player can read the gap in an arch, distinguish a fin from the reef behind it and aim the lamp through the stonework. The following tables map the [survey dive](README.md) to rendering, simulation and presentation techniques. The last column identifies experiments still to run.

## Light and water

[Material.py](Tools/Material.py) builds a two-sided, unlit Unreal material. [Water.ush](Shaders/Water.ush) computes surface radiance and water colour through the emissive output. [PelagicMode.cpp](Source/Pelagic/PelagicMode.cpp) supplies visibility data. [DefaultEngine.ini](Config/DefaultEngine.ini) sets the renderer defaults.

| Technique | In the dive | Next evaluation |
| --- | --- | --- |
| Directional light, practical lights and fill | A fixed sun, coloured skylight, warm station glow, vessel lamp and luminous tissue give each subject a distinct value. The station halo follows the closest point on the visible camera ray. These are authored colours and intensities. | Switch the lamp off at the Orrery. Check that the target remains visible while the recesses stay dark. |
| Baked ambient occlusion and sunlight | A parallel CPU pass at startup casts three 1.8 m rays around each reef vertex normal and one 36 m ray toward the sun. A UV channel stores the two visibility weights. The bake omits moving creatures and indirect bounce light. Lumen, lightmaps, probes and hardware ray tracing are disabled or unused. | Check narrow ledges for leakage and faceting. Time the logged reef bake separately from steady gameplay before increasing the ray count. |
| Shadow map and contact shadow | A 32 × 32 depth grid follows the lamp. After enough translation or rotation, CPU rays query reef triangles out to 32 m. Four filtered depth comparisons soften the projected shadow. Direct illumination fades from 28 to 32 m. A separate ellipse suggests the hull shadow on upward-facing stone. | Sweep a thin rail across the lamp at grazing angles. Look for detached edges, update steps and light beyond the depth range. Moving fauna cannot cast shadows into this map. |
| Reflections and skin | A half-vector highlight and grazing rim describe the hull. A travelling blue-to-violet band, backlighting and pulsing emission model the luminous animals. The material has no scene reflections, physical thin film or subsurface transport. | Orbit the cabin at dawn and in darkness. Try a reflection capture if its curvature is hard to read. |
| Sky dome, shafts and haze | A 240 m sphere holds the overhead ice pattern. Medium and High evaluate six samples along up to 51 m of the visible ray for sunlight shafts. Five samples suggest scattering inside the active lamp cone. Local haze warms the vents and cools the spire. | Watch the beam behind a pillar. The shaft calculation stops at the visible surface but does not test light visibility at every sample. Compare a shadowed volume only if leaks are distracting. |
| Underwater fog and caustics | Transmission decays exponentially after 4 m. Moonwake, Cinnabar and Noctiluca start at 0.041, 0.055 and 0.059 per metre, then vary with depth and colour channel. Large animals retain extra contrast. The hull bypasses absorption. Moving wave patterns suggest focused light. | Compare a beacon at 5, 13 and 25 m with caustic intensity at 0 and 1. Save FFT waves, refraction, ripples and foam for a visible waterline. |

## Geometry, animation and contact

[Reef.cpp](Source/Pelagic/Reef.cpp), [SeaSculptures.cpp](Source/Pelagic/SeaSculptures.cpp) and [Bestiary.cpp](Source/Pelagic/Bestiary.cpp) build indexed 3D meshes in C++. [Dive.cpp](Source/Pelagic/Dive.cpp) moves the craft and camera. [Fauna.ush](Shaders/Fauna.ush) deforms the larger animals.

| Technique | In the dive | Next evaluation |
| --- | --- | --- |
| Procedural materials and weathering | Vertex pigment and normals carry the large forms. High adds mineral folds, chalk on exposed tops, fine grain and a second caustic pattern. Local coordinates keep copper patina and hammer marks fixed to the rolling hull. The shader uses no metallic, roughness or normal maps. | Pan across a near cliff and away from it on Medium and High. Check for shimmering mineral grain. |
| Silhouette and batching | Seven mesh components hold the reef, vessel, sky, leviathan, shoal, plankton and drifters. Profile meshes give flues hollow throats and sponge lips a rolled edge. The vessel has ribbed glazing, rigging, paired planes and a rotating screw. The whole reef shares one section without spatial LODs, instancing or Nanite. | Compare visible geometry and GPU time facing toward and away from the cliff. Try smaller spatial batches if hidden geometry dominates. |
| World building and marine gardens | A broken observatory spans a basalt rift at the Orrery. Stacked vent chimneys frame Meridian Gate. The Tide Spire rises behind a suspended harp. Seeded scroll colonies and pale chalices punctuate red coral fans. Branches leave real gaps and sway progressively away from their roots. The bounded map loads at startup. | Hide markers and count wrong turns in all three lighting modes. Check that the slow current preserves the silhouette of each exit. |
| Procedural animation and secondary motion | A moving body carries the leviathan's pleated sails and beating fluke. Eight cuttlefish ripple their fins and five comb jellies trail delayed filaments. Each small fish gets a common escape translation around its centre with separate tail flex in [School.ush](Shaders/School.ush). Placement reserves 4.62 m of reef clearance for the combined swim, escape and body extent. No skeletal rigs, flock simulation or fish-to-fish contacts. | Pass directly through a school and inspect fish shapes against nearby rocks. Follow a sail and the longest filament through a complete stroke. |
| Bounding volume hierarchy and collisions | [ReefContact.h](Source/Pelagic/ReefContact.h) indexes both faces of reef triangles for ray and sphere queries. Contact bounds allow for coral sway. A 2.35 m hull sphere and a 0.24 m camera probe also check capsule envelopes around the large animals. Small fish and particles do not block the boat. | Slide along the harp at boost and reverse the camera against a vent. Conservative envelopes can stop the hull before a moving fin reaches it. Inspect tight gaps as well as head-on impacts. |
| Particles and sonar | Vertex offsets move 5,800 plankton meshes on Medium and High. Low hides that component. A radial band follows the emitted pulse across surfaces. The scene has no Niagara emitter or fluid solver. | Compare Low and Medium first, then isolate plankton in a GPU trace. Both shafts and suspended matter change between those presets. |

## Presentation and response

[ShipSettings.cpp](Source/Pelagic/ShipSettings.cpp) exposes six settings pages. [DiveHUD.cpp](Source/Pelagic/DiveHUD.cpp) draws instruments and synthesizes sound.

| Technique | In the dive | Next evaluation |
| --- | --- | --- |
| Typography and interface | Bellefair titles, Crimson Text italic notes and Alegreya Sans labels share a runtime typeface with original illustration glyphs from [TypePlates.py](Tools/TypePlates.py). The instrument dials and field pages share line weights and colour cues. | Inspect long rebound key names, enlarged type and high contrast at 720p. Verify that the contact state reads with sound muted. |
| Post-processing and camera | The camera defaults to 83° FOV, 11 m chase distance, 0.47 bloom and 0.28 vignette. Auto-exposure and motion blur default off. Reduced motion suppresses banking and speed-based extension and softens ambient movement. | Inspect lamp glare and clearance at 65°, 83° and 110°. Check rapid turns with each axis sensitivity adjusted independently. |
| Anti-aliasing and upscaling | TAA is the default. FXAA and Off are available. Manual render scale ranges from 50% to 100%. The menu offers no TSR, vendor upscalers, dynamic resolution or frame generation. | Compare fine coral shimmer and trailing fin edges at native resolution before reducing scale. |
| Game feel and physics | Exponential drag approaches 5.4 m/s cruise or 10 m/s boost. Substeps preserve tangential motion on impact. The camera retracts at an obstacle and eases out. Sonar travels 13 m in 1 s from the emission point with a 1.6 s cooldown. | Compare stopping distance across frame rates. Verify a miss just beyond 13 m and a hit at 13 m. |
| Procedural audio | A 24 kHz stereo mix combines water and a speed-sensitive motor. The menu lowers the mix. Mono cues announce sonar, contact, impact and other actions. Playback is 2D with separate gains. No HRTF, acoustic occlusion or reverb model. | Compare a miss and a hit at full boost. Check mute, recovery and whether positional guidance is necessary. |

## Measurement protocol

Run [dev.ps1](dev.ps1) from the repository root after preparing the project. Automated Unreal runs render offscreen by default. Keep build, GPU, driver, resolution and presentation mode fixed when comparing results. Add `-Packaged` to `check`, `gallery` or `bench` after packaging to test the staged Development build. Its outputs live under `Ocean/Saved/StagedBuilds/Windows/Pelagic/Saved`.

| Command | Evidence and scope |
| --- | --- |
| `./Ocean/dev.ps1 test` | [TestDive.cpp](Tools/TestDive.cpp) exercises navigation, camera, sonar, contact, mesh validity, animal motion bounds, reef exclusion volumes and shadow rays. |
| `./Ocean/dev.ps1 check` | Unreal input, settings, pause and audio mix checks plus six panel images. An offscreen run cannot verify physical pointer capture or monitor switching. |
| `./Ocean/dev.ps1 gallery` | Nine Unreal views. Plates 0–2 hold the viewpoint fixed for lighting comparisons. Add `-Film` for seven moving shots of 96 frames each under `Saved/Reel`. Inspect the images for missing shaders and occluded views. |
| `./Ocean/dev.ps1 inspect` | [D3D11 timestamps](Tools/Inspect.cpp) measure clears and seven indexed draws after 16 warm-up frames over 80 samples per look. [Inspect.hlsl](Tools/Inspect.hlsl) uses full visibility and its own filmic curve. It omits the Unreal bake, shadow grid, UI and post-processing. Use `Saved/Inspection/gpu.csv` for isolated GPU comparisons. |
| `./Ocean/dev.ps1 bench` | D3D12 Unreal run with HUD and sound off. Each look gets 180 warm-up frames and 600 elapsed frame intervals on the approach to the first station. See `Saved/Style*.csv`. |
| `./Ocean/dev.ps1 bench -WithHUD` | Same route with instruments and sound. Compare median, p95 and p99 in `Saved/Dive*.csv`. Change only one of water detail and render scale per comparison. |

The proposed budget is **p95 ≤ 16.67 ms per look at 2560 × 1440 on an RTX 4070**. Simulation advances by 1/60 s per frame. Elapsed timings include game work and rendering without isolating CPU and GPU time. They exclude startup and do not establish on-screen presentation cost, input latency or performance across the full three-station route. Capture a trace of a slow section before changing batching or adding streaming.
