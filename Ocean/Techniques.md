# Pelagic · Undertow technical guide

The [survey dive](README.md) separates fixed scenery, nearby interactions and distant animation. The same channel must let a pilot see an approaching wall, hear a sonar return and reach one moving specimen without colliding with the surrounding rock. The checks below describe what to examine when changing a system.

## Living organisms

[Life.h](Source/Pelagic/Life.h) defines the shared state of a fruit or small fish. Each has a stable spawn ID, species, position, health and availability. IDs are independent of mesh indices. [Dive.cpp](Source/Pelagic/Dive.cpp) owns the garden and school for the duration of a dive.

| System | How it works | Tradeoff and next check |
| --- | --- | --- |
| Simulation clock | A 60 Hz accumulator accepts at most 100 ms per update. Each step samples hull position, velocity, the leviathan, the pulse origin and the age of the travelling wave. A wave ID prevents repeated alarms from the same pulse. | A long stall drops elapsed time. Compare response and recovery at 30, 60 and 144 frames per second. |
| [Garden](Source/Pelagic/Garden.cpp) | A ray anchors each plant to the reef. A fixed root and eight flexible links respond to damped inertia, current, buoyancy along the growth axis, restoring forces and the vessel's wake. Eight constraint passes restore length and push nodes away from the hull. | Short iterations bound the cost. Very tight gaps can still cause stretch or clipping. Inspect both the stem and blade tips during a boosted pass. |
| Leaf and pod response | A sonar hit starts a contraction at the seed. Tension travels toward the root and fades after the stimulus. Direct contact folds nearby blades. The blade uses one separating plane to keep its edges together as it bends around the vessel. | This is a local response model. It does not simulate water pressure throughout the scene or resolve every leaf against every neighbour. Check that a released plant reopens. |
| [School](Source/Pelagic/School.cpp) | Fish retain position, velocity, heading and alertness. Steering combines a patrol route, separation, local alignment, hull avoidance and wake. Sonar and injury trigger escape. Turning bends the body and changes roll. Speed affects tail motion. | Peer steering scans the group before positions change. Work grows quadratically with population. Profile neighbourhood queries and add a spatial grid before scaling up. Bounded collision correction can fail in narrow gaps. |
| Collection and damage | The default **Q** records a locked station first. Otherwise it harvests a pod or catches a fish within 6 m in front of the boat. Candidates are ranked by distance and heading. A reef ray rejects blocked targets. The seed leaves a husk. Captured and dead fish leave steering and rendering. | The interaction ray checks rock and other fixed reef geometry. It cannot detect all moving obstructions. Damage and death are callable simulation actions covered by tests. There is no player weapon, loot economy, breeding, regrowth or persistent inventory. Restarting resets the population and sample counts. |
| Large fauna | [Bestiary.cpp](Source/Pelagic/Bestiary.cpp) builds the leviathan, cuttlefish and jellies. [Fauna.ush](Shaders/Fauna.ush) animates fins, flukes and filaments. Approach and sonar change movement phase within tested displacement envelopes. A decaying reflex also changes the leviathan's colours. | These animals use authored paths or resting positions and conservative collision shapes. The catch and damage system currently covers the small fish and pods only. |

The stem solver follows the constraint projection approach described in [Position Based Dynamics](https://trzy.org/demos/pbd/docs/posBasedDyn.pdf). The vessel can push a joint away and that motion travels to its neighbours. This is a one-way coupling. Flexible blades exert no counterforce on the vessel.

### Geometry and update cost

[PelagicMode.cpp](Source/Pelagic/PelagicMode.cpp) uses seven procedural mesh components. The reef, vessel, sky, leviathan, plankton and large drifters keep their geometry resident. The remaining section combines the garden and small fish. At steady 60 Hz simulation, the game streams this section every two ticks, about 30 updates per second. A change in population can force an earlier upload.

Each update rebuilds the living geometry in reusable CPU arrays. When topology is unchanged, the engine updates positions, normals, surface values, leaf coordinates and colours in place. It recreates the section when the population revision or vertex count changes. The reef light bake and collision index survive these updates. The packaged opening had 26,638 streamed vertices and 32,347 triangles. The first pod harvest removed 70 vertices and 100 triangles. The seven batches together started with 868,041 triangles. The whole garden and school currently share this update budget even outside the camera view. Measure CPU geometry construction, upload time and the cost of a collection event separately before adding more species.

[Reef.cpp](Source/Pelagic/Reef.cpp) generates the channel, root arches, station hearts and mineral shelves. [ReefContact.h](Source/Pelagic/ReefContact.h) indexes both faces of fixed triangles for ray and sphere queries. A 2.35 m hull sphere and 0.24 m camera probe also check the large animals' capsule envelopes. Small fish and flexible plants yield to the boat without transferring force back. The model uses custom constraints, with no per-leaf Chaos bodies or skeletal rigs. The fixed reef has no spatial LODs, instancing or Nanite. Turn away from the channel walls in a GPU trace to assess the value of splitting the reef into smaller batches.

## Light and water

[Material.py](Tools/Material.py) builds a two-sided, unlit Unreal material. [Water.ush](Shaders/Water.ush) computes surface radiance and water colour through the emissive output. [DefaultEngine.ini](Config/DefaultEngine.ini) sets the renderer defaults.

| Technique | In the dive | Next evaluation |
| --- | --- | --- |
| Direct light and fill | A fixed sun, coloured skylight, warm station glow, vessel lamp and luminous tissue share the frame. The station halo follows the closest point on the visible camera ray. | Switch the lamp off in the Nursery. Check that the station remains distinct from the surrounding pods. |
| Ambient occlusion and sunlight | A parallel CPU pass at startup casts three 1.8 m rays around each reef vertex normal and one 36 m ray toward the sun. A UV channel stores two visibility weights. The bake omits moving creatures and indirect bounce light. Lumen, lightmaps, probes and hardware ray tracing are unused. | Check recesses for leakage and faceting. Time the logged bake separately from steady gameplay before increasing the ray count. |
| Lamp and contact shadow | After enough translation or rotation, CPU rays rebuild a 32 × 32 lamp depth grid from reef triangles out to 32 m. Four filtered comparisons soften the shadow. [Range.ush](Shaders/Range.ush) fades direct illumination from 28 to 32 m. An ellipse suggests the hull shadow on upward-facing rock. | Sweep a narrow root across the beam. Look for detached edges and update steps. Moving organisms cannot cast shadows into this map. |
| Skin, leaves and metal | Backlighting and grazing highlights define living edges. Leaf-space coordinates keep vein patterns attached during deformation. Local coordinates keep copper patina on the rolling [vessel](Source/Pelagic/SeaSculptures.cpp). High detail adds mineral folds, chalk and grain. | Inspect vein shimmer and fin contrast in each lighting mode. The shader uses no scene reflections or physical subsurface transport. |
| Sky, shafts and haze | A 240 m sphere carries the canopy light pattern. Medium and High sample up to 51 m of the visible ray six times for shafts. Five samples approximate scattering in the lamp cone. Local haze warms Ember Shelf and cools the Veil. | Watch the beam behind a pillar. The calculation stops at the visible surface but does not test shadow visibility at every sample. |
| Absorption and caustics | Transmission decays exponentially after 4 m. Canopy, Honey and Cyanotype start at 0.047, 0.051 and 0.058 per metre, scaled by depth and colour channel. Large animals keep extra contrast. The hull bypasses absorption. Moving patterns suggest focused light. | Compare a station at 5, 13 and 25 m with caustics off and on. Surface refraction and foam would require a visible waterline. |
| Particles and sonar | Vertex offsets move 5,800 plankton meshes and short decorative tuft blades on Medium and High. These tufts bend with the hull and sonar but cannot be collected. A radial band follows sonar across surfaces. The same emission drives individual responses in the simulation. | Compare Low and Medium with a GPU trace. Both shafts and suspended matter change. The scene has no Niagara emitter or fluid solver. |

## Presentation and response

[ShipSettings.cpp](Source/Pelagic/ShipSettings.cpp) exposes six settings pages. [DiveHUD.cpp](Source/Pelagic/DiveHUD.cpp) draws telemetry and synthesizes sound.

| Technique | In the dive | Next evaluation |
| --- | --- | --- |
| Interface | Manrope Medium and Bold share one baseline for depth, temporary status, a single action and optional bearing and distance. The centre stays clear. The pause menu highlights the current category and one row. | Inspect long key names, enlarged type and high contrast at 720p. Check sonar feedback near a collectible with audio muted. |
| Camera and post-processing | Defaults are 83° FOV, 11 m chase distance, 0.47 bloom and 0.28 vignette. Auto-exposure and motion blur default off. The camera retracts at obstacles and eases out. Reduced motion suppresses banking and speed zoom and softens ambient animation. | Check abrupt reversals beside roots, lamp glare at different FOVs and independent axis sensitivity. |
| Anti-aliasing and scaling | New and reset profiles use FXAA to limit temporal trails on streamed geometry. Saved preferences can retain TAA or Off. FXAA can leave shimmer on narrow edges. Manual render scale ranges from 50% to 100%. | Compare leaf edges, fine ribs and fast tails at native resolution before reducing scale. No dynamic resolution, vendor upscaling or frame generation is exposed. |
| Steering and sonar | Exponential drag approaches 5.4 m/s cruise or 10 m/s boost. Vessel movement substeps preserve tangential motion on impact. Sonar travels 13 m in 1 s from its emission point with a 1.6 s cooldown. | Compare stopping distance across frame rates. Verify a miss just beyond 13 m and a hit at 13 m. |
| Audio | A 24 kHz stereo mix combines water and a speed-sensitive motor. The menu lowers the mix. Mono cues announce sonar, contact, impact and collection. Playback is 2D with separate gains. | Compare a miss and a hit at full boost. Check mute and recovery. The mix has no HRTF, acoustic occlusion or reverb model. |

## Measurement protocol

Run [dev.ps1](dev.ps1) from the repository root after preparing the project. Automated Unreal runs render offscreen by default. Keep build, GPU, driver, resolution and presentation mode fixed. Add `-Packaged` to `check`, `gallery` or `bench` after packaging to test the staged Development build. Its outputs live under `Ocean/Saved/StagedBuilds/Windows/Pelagic/Saved`.

| Command | Evidence and scope |
| --- | --- |
| `./Ocean/dev.ps1 test` | [TestDive.cpp](Tools/TestDive.cpp) covers navigation, sonar, camera, collection, damage, mesh validity and animal exclusion zones. [GardenTests.h](Tools/GardenTests.h) checks deformation and recovery. [SchoolTests.h](Tools/SchoolTests.h) checks escape, contact and removal. |
| `./Ocean/dev.ps1 check` | Unreal input, pause, audio and collection checks plus six panel images. An offscreen run cannot verify physical pointer capture or monitor switching. |
| `./Ocean/dev.ps1 gallery` | Eleven Unreal views. Plates 0–2 hold the camera fixed for lighting comparisons. Add `-Film` for seven shots of 96 frames each under `Saved/Reel`. The first shot feeds controls to the simulation. The other cameras are detached. The sequence cannot measure play latency. |
| `./Ocean/dev.ps1 inspect` | [D3D11 timestamps](Tools/Inspect.cpp) measure clears and seven indexed draws after 16 warm-up frames over 80 samples per look. [Inspect.hlsl](Tools/Inspect.hlsl) uses full visibility and its own filmic curve. This isolated pass omits simulation updates, Unreal light baking, shadow grid, UI and post-processing. See `Saved/Inspection/gpu.csv`. |
| `./Ocean/dev.ps1 bench` | D3D12 Unreal run with HUD and sound off. Each look gets 180 warm-up frames and 600 elapsed frame intervals on the first station approach. See `Saved/Style*.csv`. |
| `./Ocean/dev.ps1 bench -WithHUD` | Same route with HUD and sound. Compare median, p95 and p99 in `Saved/Dive*.csv`. Change only one of water detail and render scale per comparison. |

The proposed budget is **p95 ≤ 16.67 ms per look at 2560 × 1440 on an RTX 4070**. The benchmark advances simulation by 1/60 s per frame. Elapsed timings include simulation, geometry uploads and rendering without isolating CPU and GPU time. They exclude startup and cannot establish display presentation cost, input latency or performance across the full route. Measure extended play in a dense garden before drawing release conclusions.
