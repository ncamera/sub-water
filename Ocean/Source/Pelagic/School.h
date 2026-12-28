#pragma once

#include "Life.h"

namespace Sea
{
struct Fish
{
    Member life;
    V home, velocity, facing, escape, steering;
    uint32_t seen=0;
    float scale=0, phase=0, beat=0, alert=0, roll=0, bend=0;
    float lastHealth=1;
    int school=0;
};

struct School
{
    School();
    std::vector<Fish> fish;
    // One fixed 60 Hz step. Positions are independent of mesh upload cadence.
    void Tick(const Stimulus& s);
    void Draw(Mesh& mesh) const;
private:
    float motion=1;
};
}
