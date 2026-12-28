#pragma once
#include "SeaMesh.h"

namespace Sea
{
enum class Species { Pod, Fish };
enum class State { Alive, Harvested, Captured, Dead };
struct Member
{
    uint32_t id=0; // stable authored ID. Pods 1001+, fish 2001+
    Species species=Species::Pod;
    V position; // world interaction point
    float health=1;
    State state=State::Alive;
    bool Alive() const { return state==State::Alive; }
};
struct Stimulus
{
    V hull, velocity, origin, hero;
    float time=0, pulse=100; // seconds since spawn and sonar emission
    uint32_t wave=0; // incremented on successful emission
    bool calm=false;
    bool Hit(V point,uint32_t& seen) const
    {
        if(wave==seen || wave==0 || pulse>1.017f) return false;
        const float d=Length(point-origin);
        if(d>13.f || d>13.f*pulse) return false;
        seen=wave;
        return true;
    }
};
}
