#pragma once

#include "Reef.h"

namespace Sea
{
enum Part { ReefBody, Vessel, Sky, Ray, Shoal, Plankton, Drifters };
constexpr int PartCount = 7;
constexpr float ScanRange = 13.f;
constexpr float PulseDuration = 1.f, PingCooldown = 1.6f;
inline float MouseRadians(float counts,float sensitivity) { return counts*.0012f*sensitivity; }
void BuildPart(Mesh& out, int id);

struct Controls
{
    float throttle=0, strafe=0, lift=0;
    float turn=0, tilt=0; // Radians accumulated during the frame.
    bool boost=false, ping=false, light=false;
    float chaseDistance=11.f;
    bool reducedMotion=false, levelTravel=false, interact=false;
};
struct Dive
{
    V sub, velocity, camera{-11.f,0,2.71765f}, beacon=Lens;
    float yaw=0, pitch=0, bank=0, age=0, pulse=100;
    float impact=0;
    bool lamp=true, found=false, missed=false, complete=false;
    int style=0, station=0;
    V origin;
    void Step(float dt, const Controls& input);
    V Forward() const;
    V Sight() const;
    V RayCenter() const;
};
}
