#pragma once
#include "Life.h"

namespace Sea
{
struct Plant
{
    static constexpr int Links=8;
    struct Node
    {
        V p, last;
        float tension=0;
    };
    Node nodes[Links+1];
    Member life;
    V anchor, axis, hull;
    float segment=0, seed=0, size=0, alarm=0;
    uint32_t wave=0;
};

class Garden
{
public:
    Garden();
    void Tick(const Stimulus& s);
    void Draw(Mesh& m) const;
    std::vector<Plant> plants;

private:
    float time=0;
};
}
