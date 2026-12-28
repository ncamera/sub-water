# Pelagic technique guide

Use this matrix to choose the next experiment for the [survey dive](README.md). The middle column describes the current code, including visual approximations. The right column gives a way to decide whether a more expensive technique would help.

## Light and water

[Material.py](Tools/Material.py) builds a two-sided, unlit Unreal material. [Water.ush](Shaders/Water.ush) supplies vertex offsets and computes the final surface and water colour through the emissive output. [DefaultEngine.ini](Config/DefaultEngine.ini) sets the renderer defaults.

| Group | Implementation and limits | Next evaluation |
| --- | --- | --- |
| Lighting | `Shade` combines directional diffuse light, coloured fill, rim light, a hull lamp cone and an amber source at the active station. Glow comes from vertex data. No physical light units, bounce transport, lightmaps, probes or Lumen GI. | Aim the lamp through a stone arch. If spill lights the far side, compare a visibility mask with a shadowed spotlight on a lit material. Measure the added GPU time. |
| Shadows & Occlusion | A soft ellipse projects below the hull onto upward-facing reef surfaces. Low terrain gets darker by height. Mesh shadow casting and default AO are off. The ellipse cannot follow the actual hull outline or occlude other lights. | Strafe over a ledge and check for a detached shadow. Compare contact quality and cost with a depth-based solution. |
| Reflections | A power-26 directional highlight and a grazing-angle rim suggest sheen. Neither samples the scene. The project uses no reflection captures, planar reflections or SSR. | Orbit the cockpit and check whether a moving highlight gives enough curvature. Test a single environment capture on the glass if spatial cues are missing. |
| Ray Tracing & Path Tracing | Hardware ray tracing is disabled. Halo calculations use distance to a visible line segment. There are no ray queries, traced caustics, path samples or denoising passes in the material. | If a lighting discrepancy matters, compare one matched view against a separately lit reference. An unlit emissive scene alone cannot validate indirect light. |
| Atmosphere & Sky | A 240 m radius sphere provides the background. View elevation, a fixed sun direction, drifting bands and noise suggest shafts. There is no volumetric fog grid, cloud simulation or physical sky. | Pan past an arch toward the sun in all three looks. Check whether shafts cross solid stone. Test depth-aware scattering if they do. |
| Water | RGB transmission falls exponentially after 4 m of viewing distance. Sunwell, Verdigris and Midnight use density factors of 0.035, 0.051 and 0.060 per metre. The vessel bypasses absorption. `Waves` paints moving caustics without bending rays. | Compare the same station at 5, 13 and 25 m with caustics at 0 and 1. Check target recognition. Reserve FFT or Gerstner waves, refraction, ripples and foam for a visible surface. |

## Scene construction and motion

[PelagicMode.cpp](Source/Pelagic/PelagicMode.cpp) uploads one mesh section per part. [Dive.cpp](Source/Pelagic/Dive.cpp) moves the boat, camera and ray. [Reef.cpp](Source/Pelagic/Reef.cpp) and [SeaSculptures.cpp](Source/Pelagic/SeaSculptures.cpp) define the environment and silhouettes.

| Group | Implementation and limits | Next evaluation |
| --- | --- | --- |
| Materials & Surfaces | Vertex pigment, glow and geometric normals define the finish. High water detail adds world-space mineral noise and a second caustic pattern. Brass, glass and skin share the same shader. No metallic/roughness maps, GGX, transmission or subsurface scattering. | Compare Medium and High on a close rock face. Check whether noise shimmers in motion before adding finer detail or texture layers. |
| Geometry & Detail | Six procedural components hold reef, vessel, sky, ray, shoal and plankton. Bevelled stones, lathed housings and curved wings provide silhouette detail. The reef is a single batch without per-rock culling, instancing, LODs or Nanite. | Compare visible triangles, draw calls and frame time facing into and away from the reef. Try spatial patches if too much hidden geometry remains. |
| Foliage & Nature | Seeded placement ties coral gardens to outcrops and kelp to the seabed. Vertex displacement sways kelp in a travelling current with weight increasing from the root. Plants have no collision or leaf transmission. | Check that roots stay fixed and moving leaves preserve the route silhouette. |
| Animation & Characters | `RayCenter` moves the animal along a periodic path. `Drift` delays wing and tail motion by position and moves 680 fish as a field. The two propellers spin in opposing directions with speed. No skeletal rig, IK, flocking or obstacle avoidance. | Follow a wingtip and the shoal through a full pass. Check clipping against the reef and whether turns need individual fish steering. |
| VFX & Physics | Vertex offsets move 5,800 plankton meshes, hidden on Low. A radial shader band shows sonar. The 2.35 m hull sphere resolves against terrain, pillars and capsule proxies while retaining tangential velocity. No Niagara simulation, rigid-body vehicle or fluid solver. | Boost diagonally into an arch and slide along its edge. Check visible hull clearance, repeated impact cues and the cost of plankton separately. |
| World Building | A deterministic layout shared by rendering and collision anchors the Orrery, Meridian Gate and Tide Spire. Amber targets, cyan fauna and broken arches guide the route. The bounded map loads at startup without World Partition or streaming. | Disable markers and record wrong turns and time to find each station in all three looks. Adjust sightlines before extending the map. |

## Presentation and response

[ShipSettings.cpp](Source/Pelagic/ShipSettings.cpp) exposes the player controls. [DiveHUD.cpp](Source/Pelagic/DiveHUD.cpp) draws instruments and synthesizes sound.

| Group | Implementation and limits | Next evaluation |
| --- | --- | --- |
| Post-Processing & Camera | The camera defaults to 83° FOV, 0.47 bloom and 0.28 vignette. Auto-exposure and motion blur default off. Colour changes live in the shader. The standalone inspector uses its own filmic curve and gamma conversion. | Check bright beacon detail and dark reef separation in Unreal at 65°, 83° and 110°. Use game captures for colour comparisons. |
| Anti-Aliasing & Upscaling | TAA is the default. The menu also offers FXAA and Off, plus manual render scale from 50% to 100%. There is no project control for TSR, vendor upscalers, dynamic resolution or frame generation. | Repeat a slow pan at 100% scale with each AA mode. Inspect fin trails, coral shimmer and frame time. Check motion vectors before changing temporal filters. |
| Game Feel | Exponential drag eases toward 5.4 m/s cruise or 10 m/s boost. The chase arm probes for obstacles and eases outward. Reduced motion suppresses bank and speed-based extension. Sonar travels 13 m in 1 s from the emission point with a 1.6 s cooldown. | Compare stopping distance and camera clearance across frame rates. Verify a miss just beyond 13 m, a hit at 13 m and readable feedback with sound muted. |
| Audio | A procedural 24 kHz stereo mix combines water and a speed-sensitive motor. Opening the menu lowers the mix. Mono cues signal sonar, contact, impact and other actions. Playback is 2D with separate gains. There is no HRTF, acoustic occlusion, reverb model or music system. | Compare a miss and a hit at full boost. Check cue audibility, mute and recovery. Test spatial guidance only if players struggle to locate the next station. |
| Performance | The offscreen pass issues six indexed draws. Unreal can issue more across passes and UI. The benchmark records elapsed frame intervals without isolating the CPU, GPU, shader compilation or presentation. | Compare the runs below. Capture an Unreal CPU/GPU trace for slow frames before changing batching, overdraw, streaming or PSO precaching. |

## Measurement protocol

Run [dev.ps1](dev.ps1) from the repository root after preparing the project. Keep the GPU, build, resolution and window visibility fixed. Record the build and driver alongside each result.

| Command | Evidence and scope |
| --- | --- |
| `./Ocean/dev.ps1 test` | Standalone movement, clearance, sonar, route and mesh assertions in [TestDive.cpp](Tools/TestDive.cpp). |
| `./Ocean/dev.ps1 check` | Unreal controller input, settings and pause checks, plus six panel captures for visual inspection. |
| `./Ocean/dev.ps1 inspect` | [D3D11 GPU timestamps](Tools/Inspect.cpp) around clears and mesh draws at a fixed pose. Each look gets 16 warm-up frames and 80 measured frames. See `Saved/Inspection/gpu.csv` for triangle counts, median and p95. |
| `./Ocean/dev.ps1 bench` | D3D12 Unreal run with HUD and sound disabled. Each look gets 180 warm-up frames and 600 timed intervals. The scripted approach tests the first station only. See `Saved/Style*.csv`. |
| `./Ocean/dev.ps1 bench -WithHUD` | Same route with instruments and audio enabled. Compare median, p95 and p99 in milliseconds against the baseline using `Saved/Dive*.csv`. |

The proposed frame budget is **p95 ≤ 16.67 ms per look at 2560 × 1440 on an RTX 4070**. The benchmark advances simulation by 1/60 s per frame and measures real elapsed time. A passing GPU inspection alone cannot establish the frame budget. Repeat the instrumented route with `-Packaged` after `package` to check the staged Development build. Evaluate the full three-station route separately in play.
