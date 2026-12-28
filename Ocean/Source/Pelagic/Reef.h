#pragma once

#include "SeaMesh.h"

namespace Sea
{
// World positions and radii are in meters. Z increases toward the surface.
inline const V Lens(29,5,0);
inline const V Meridian(49,-9,2);
inline const V Spire(58,15,5);
float Bed(float x, float y);
void BuildReef(Mesh& m);
V ResolveReef(V position, float radius);
// Distance to the first reef surface along a unit vector. Returns maxDistance on a miss.
float Occlusion(V p, V aim, float maxDistance);
}
