# What a PC pilot should be able to change

A graphics option earns its place when a player can see the tradeoff and reproduce its cost. A control option earns its place when it changes how someone plays. The four games below offer different evidence for those decisions.

## Red Dead Redemption 2

The PC game combines [remapping](https://support.rockstargames.com/articles/28AmlyPGLVKsJ8OpdN8myn/red-dead-redemption-2-title-update-1-15-notes-ps4-xbox-one-pc-stadia) with a choice of reference frame. [Horse Relative steering](https://www.shacknews.com/article/114938/how-to-fix-horse-controls-in-red-dead-redemption-2-on-pc) lets the player look sideways while keeping a heading. [Tap Assist](https://support.rockstargames.com/articles/iHuafuI6D4LVge59s82oh/enabling-the-tap-assist-accessibility-settings-in-red-dead-redemption-2) reduces repeated input. In Pelagic, Level travel lets the pilot inspect the seabed without diving into it, and Toggle boost reduces sustained pressure. Yaw still steers the vessel.

[Rockstar’s tuning guide](https://support.rockstargames.com/articles/4dhIZ7x25mF7gO4NEhlUO9/graphics-performance-tuning-in-red-dead-redemption-2-on-pc) starts with hardware and resolution, then offers a quality slider, individual settings and a benchmark. It singles out MSAA, reflections, water, volumetrics and near volumetric resolution. Those controls let a player keep detailed surfaces while reducing the cost of sampling edges, shading reflective surfaces or integrating light through the atmosphere.

[PC Gamer’s Vulkan tests](https://www.pcgamer.com/red-dead-redemption-2-settings-guide-system-requirements-performance-tweaks-benchmarks-and-more/) found a frame-rate loss above 25% with 4× MSAA on the RTX 2060 and RX 5700, compared with about 1% for temporal AA. Those results belong to those tests. The game subsequently added [DLSS](https://support.rockstargames.com/articles/5pWqkoni4i87wG8qP5oSrZ/red-dead-redemption-2-title-update-1-25-notes-ps4-xbox-one-pc-stadia) and [FSR 2](https://support.rockstargames.com/articles/rUl4IN127UGX3yFC9UGLy/red-dead-redemption-2-title-update-1-31-notes-ps4-xbox-one-pc). Pelagic exposes FXAA, temporal AA and internal render scale. Check fine kelp silhouettes and the trailing edge of the ray in motion when comparing them.

## Grand Theft Auto V

[The original PC release](https://media.rockstargames.com/broadcast/20150413/en_US_web.html) shipped with configurable keyboard and mouse controls and over 25 settings. [NVIDIA’s performance guide](https://www.nvidia.com/en-us/geforce/news/grand-theft-auto-v-pc-graphics-and-performance-guide/) illustrates interactions between settings. More traffic can add geometry to shadows and reflections. Extending detail distance retains expensive geometry farther away. City roads can conceal the cost of high grass quality. [TechSpot](https://www.techspot.com/review/991-gta-5-pc-benchmarks/page4.html) measured a combined 18% loss on a GTX 980 and 24% on an R9 290X with the advanced options enabled.

[One DirectX 11 frame study](https://www.adriancourreges.com/blog/2015/11/02/gta-v-graphics-study/) found simplified scenery with no pedestrians or cars in a six-face, 128 × 128 per face reflection map. Expensive secondary views can use less detail than the main view. The observation applies to that captured pass. [The Enhanced edition](https://store.rockstargames.com/game/buy-gta-v) adds ray tracing, reconstruction and DirectStorage support. Measure loading separately from frame pacing.

## Grand Theft Auto IV and VI

The [GTA IV manual](https://media.rockstargames.com/rockstargames-newsite/img/manuals/en_us/GTAIV_PC_Manual_M01.pdf#page=5) documents mouse sensitivity, inversion and hold or toggle actions. The [graphics menu](https://www.bit-tech.net/reviews/gaming/pc/grand-theft-auto-iv-pc/3/) estimated memory consumption to restrict combinations of texture quality and view distance. [Tom’s Hardware](https://www.tomshardware.com/reviews/build-balanced-platform,2469-11.html) still measured CPU limits at 1920 × 1200. A memory estimate only answers whether resources should fit. It says little about the time to update traffic or submit draws.

[Rockstar’s GTA VI page](https://www.rockstargames.com/VI) lists PS5 and Xbox Series X|S. No PC settings, hardware requirements or PC performance figures were verified for this study.

## How to compare Pelagic changes

1. Run [the packaged route](README.md#verification) and preserve the CSVs. The route ignores saved menu settings. Repeat with one explicit change such as `-WaterDetail 0` or `-RenderScale 75`. Compare p95 and p99 as well as median. Every camera must reach the same target.
2. If render scale helps, investigate pixel work, sampling and overdraw. If it barely changes the result, measure game, render and GPU times separately before sacrificing image quality. Check a turn inside the kelp and approach an arch. The opening route cannot cover those costs.
3. Keep collisions, signal range and progression identical across quality levels. Low water detail removes suspended particles and fine shading. Test navigation with both the lamp and audio off.
4. Require individually adjustable input and visible status cues. [Grounded](https://grounded.obsidian.net/news/grounded/accessibility-features) and [Sea of Thieves](https://www.seaofthieves.com/accessibility) illustrate the value of accessible input alternatives. [Apex Legends](https://help.ea.com/en/articles/apex-legends/best-settings-pc/) illustrates separating display, FOV, sensitivity and sound. Use [Epic’s input settings](https://dev.epicgames.com/documentation/unreal-engine/input-settings-in-unreal-engine-project-settings) and [scalability guide](https://dev.epicgames.com/documentation/unreal-engine/scalability-reference-for-unreal-engine) when evaluating engine overrides.
