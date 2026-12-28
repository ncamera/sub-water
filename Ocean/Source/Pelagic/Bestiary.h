#pragma once

#include "SeaMesh.h"

namespace Sea
{
void BuildChoir(Mesh& m);
void BuildDrifters(Mesh& m);
V ResolveFauna(V position, float radius, V hero);
#if defined(PELAGIC_TEST)
void CheckAnimals();
#endif
}
