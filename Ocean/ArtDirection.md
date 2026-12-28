# Pelagic · The Orrery

A pilot enters a reef at 84 metres. A living constellation passes over a brass instrument half reclaimed by the sea. A short sonar reply is the first sign that it still works. The pilot records its signature before crossing to Meridian Gate and rising toward Tide Spire.

| Sunwell | Verdigris | Midnight |
| --- | --- | --- |
| ![Sunwell](Study/Sunwell.png) | ![Verdigris](Study/Verdigris.png) | ![Midnight](Study/Midnight.png) |

## The second pass

The first playable build made every surface equally bright. Spindly coral, repeating shelf shapes and facets competed with the instrument. Leave a navigable corridor between dark kelp stands. Anchor the verticals with worn arches, broken stone and fine mineral deposits. Sunlight should fade from warm milk glass to bottle green across the frame. Recess moving blades inside the vessel's dark turbine housings. Keep cyan glints and amber signals readable against a quiet middle distance.

Use the same orbital mark on the instrument panel and pause console. Keep help adjacent to the selected row and preserve value readouts as the focus shifts. The pilot can reduce movement, raise contrast and resize instruments. Pair the motor with low filtered water noise. The listener should hear the turbine accelerate when engaging forward thrust and decay during coast.

## Reference observations

The two supplied desktop recordings informed the scale and lighting study. No frames, models, logos, audio or text from the recordings ship in this project.

| Recording | Moment | Design experiment |
| --- | --- | --- |
| 17.40.23 | 00:00–00:10 | Tiny fish make a much larger luminous animal legible. Let one broad silhouette cross the upper third behind the shoal. |
| 17.40.23 | 00:15–00:23 | Warm structures and a sudden change in scale direct attention. Frame a single suspended crystal in an off-axis brass armillary. |
| 17.43.15 | 00:17–00:52 | Green haze and sparse warm lights keep the craft in view. Separate cliffs by distance and reserve bright paint for the survey boat. |
| 17.43.15 | 01:42–02:34 | Darkness increases uncertainty. Preserve two independent bearings in the dark, the ray's cyan contour and a geometrical beacon mark. |

## Proposed visual principles

**P-01 · Aim by silhouette.** The hull belongs below the destination. Leave open water in front of the cockpit. Group small high-contrast marks on the flanks. When the camera retracts near stone, prioritize an unobstructed line of sight over a fixed camera distance. Check G-PILOT.

**P-02 · Separate living and built forms.** Fins taper and bend in delayed waves. Coral branches fork unevenly and interrupt rock edges. The observatory uses concentric machined hoops, a vertical spindle and regular light intervals. Repeat its orbital motif in the instrument mark. The yellow survey vessel uses porcelain bands, twin turbine rings and dark seams.

**P-03 · Light carries information.** Pair cyan with a moving outline and amber with a fixed axis. An acquired signal changes the beacon and instrument text. A muted player must still be able to locate and confirm contact. Avoid motion blur, rapid strobes and strong camera shake. Keep exposure fixed across the three studies. Check G-CONTACT.

| Key | Study | Visual emphasis | Watch for |
| --- | --- | --- | --- |
| 1 | Sunwell | Blue light shafts, hot coral, readable sandy terraces | Turquoise fish merging into the ray |
| 2 | Verdigris | Green sediment, brass and orange fans | Distance haze hiding the silhouette of the instrument |
| 3 | Midnight | Indigo negative space, porcelain rim light, sonar | Lost depth cues when the lamp is off |

**P-04 · Preserve quiet.** Barlow Semi Condensed Medium sets compact depth and speed figures. Reserve letter spacing for the name and depth label. Keep instrument groups at the edges. Fade the initial control legend. Give the switch a short mechanical impulse, sonar a delayed return and discovery a longer resonant decay. Keep sound levels independent of the system mixer.

## Art and technology choices

| Area | Current implementation | Revisit when |
| --- | --- | --- |
| Lighting, water and atmosphere | An unlit, two-sided Unreal material computes directional fill, distance absorption per channel, refraction-like light bands, a moving cone and depth-limited halo. | A cave or interior must occlude the lamp. Compare a real shadowed spot against the current cone. |
| Surface, reflections and shadows | Vertex pigments, faceted normals, procedural caustic patterns, edge light and a directional highlight. The shader approximates illumination. | Real reflected objects or contact shadows become necessary. Test on the same approach before enabling additional passes. |
| Geometry and animation | Deterministic geometry batches grouped by animation. GPU vertex offsets for wings, trailing fins, suspended particles and fish. | The playable route expands. Split the reef into cullable patches and compare instance and LOD costs. |
| Interaction and physics | Bounded thrust and drag, sphere clearance, short chase-arm probes, a propagating echo and local sound cues. | Docking or narrow tunnels require a swept hull and an occlusion-aware acoustic model. |
| Camera and post | Fixed exposure, adjustable horizontal field of view starting at 83 degrees, restrained bloom, temporal antialiasing at native resolution. | Trails become visible on thin moving fins. Compare motion vectors and native FXAA on the same pan. |
| Performance | Measure complete Unreal frames separately from the isolated shader pass. | Consider TSR or dynamic resolution only after identifying a GPU limit. |

Surface waves and foam need a visible surface. Lumen, hardware ray tracing, volumetric simulation, Nanite and world streaming have no demonstrated benefit for this bounded underwater study. Each needs a visual question and a measured cost before adoption.
