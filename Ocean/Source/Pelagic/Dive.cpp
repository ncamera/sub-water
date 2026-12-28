#include "Dive.h"
#include "SeaSculptures.h"

namespace Sea
{
namespace
{
V Direction(float yaw,float pitch)
{
    return {std::cos(yaw)*std::cos(pitch), std::sin(yaw)*std::cos(pitch), std::sin(pitch)};
}

// Stop at the first obstacle, refining the last safe sample to avoid visible steps.
float ClearDistance(V start,V axis,float length)
{
    auto blocked=[&](float distance)
    {
        const V probe=start+axis*distance;
        return Length(ResolveReef(probe,.24f)-probe)>.0001f;
    };
    float safe=0;
    while(safe<length)
    {
        float end=std::min(length,safe+.36f);
        if(blocked(end))
        {
            for(int i=0;i<8;++i)
            {
                const float mid=(safe+end)*.5f;
                if(blocked(mid)) end=mid;
                else safe=mid;
            }
            break;
        }
        safe=end;
    }
    return safe;
}
}

V Dive::Forward() const { return Direction(yaw,pitch); }
// Keep the same framing even when a wall shortens the boom.
V Dive::Sight() const { return Direction(yaw,pitch-.043f); }
V Dive::RayCenter() const
{
    return {20+5*std::sin(age*.13f),-7+16*std::sin(age*.095f),6.5f+.6f*std::sin(age*.86f)};
}
void Dive::Step(float dt, const Controls& input)
{
    dt=std::clamp(dt,0.f,.1f);
    if(input.light) lamp=!lamp;
    if(input.interact && found && !complete)
    {
        if(station==2) complete=true;
        else
        {
            ++station;
            beacon=station==1 ? Meridian : Spire;
            found=false;
            pulse=100; // A return from the last station cannot acquire the next one.
        }
    }
    if(input.ping && pulse>=PingCooldown-.00001f)
    {
        pulse=0;
        origin=sub;
        missed=false;
    }
    age+=dt;
    const bool travelling=pulse<PulseDuration;
    pulse+=dt;
    if(!found && !missed && travelling)
    {
        const float range=Length(beacon-origin);
        found=range<=ScanRange && pulse+.00001f>=range*(PulseDuration/ScanRange);
        missed=!found && pulse+.00001f>=PulseDuration;
    }

    const float previousArm=Length(camera-sub);
    const int steps=std::max(1,int(std::ceil(dt*120)));
    const float h=dt/steps;
    const float lean=input.reducedMotion ? 0.f :
        std::clamp(input.strafe*.16f+input.turn*.08f/std::max(.001f,dt),-.37f,.37f);
    bank+=(lean-bank)*(1-std::exp(-dt*5));
    constexpr float response=4.4f;
    const float decay=std::exp(-h*response);
    for(int i=0;i<steps;++i)
    {
        // Sample steering halfway through each slice, then integrate exponential drag.
        const float t=(i+.5f)/steps;
        const float heading=yaw+t*input.turn;
        const float incline=input.levelTravel ? 0.f : std::clamp(pitch+t*input.tilt,-1.16f,1.16f);
        const V right(-std::sin(heading),std::cos(heading),0);
        const V request=Direction(heading,incline)*input.throttle+right*input.strafe+V(0,0,input.lift);
        const V target=request*((input.boost?10.f:5.4f)/std::max(1.f,Length(request)));
        const V drift=velocity-target;
        const V next=sub+target*h+drift*((1-decay)/response);
        velocity=target+drift*decay;
        sub=ResolveReef(next,2.35f);
        sub.x=std::clamp(sub.x,-19.f,64.f);
        sub.y=std::clamp(sub.y,-30.f,30.f);
        sub.z=std::min(sub.z,16.f);
        impact*=std::exp(-h*7);
        const V correction=sub-next;
        if(Length(correction)>1.e-5f)
        {
            const V axis=Unit(correction);
            const float speed=std::max(0.f,-Dot(axis,velocity));
            velocity=velocity+axis*speed;
            // Ignore persistent thrust into the wall and retain tangential motion.
            impact=std::max(impact,std::clamp((speed-.7f)/9.3f,0.f,1.f));
        }
    }
    yaw=std::remainder(yaw+input.turn,2*Pi);
    pitch=std::clamp(pitch+input.tilt,-1.16f,1.16f);
    const V arm=-Direction(yaw,pitch-std::atan(2.1f/8.5f));
    const float distance=std::clamp(input.chaseDistance,4.f,14.f);
    const float targetArm=distance*std::hypot(1.f,2.1f/8.5f)+(input.reducedMotion ? 0.f : .075f*Length(velocity));
    const float extension=previousArm+(targetArm-previousArm)*(1-std::exp(-dt*8));
    camera=sub+arm*ClearDistance(sub,arm,extension);
}

void BuildPart(Mesh& m,int id)
{
    if(id==ReefBody) { BuildReef(m); return; }
    if(id==Vessel) { BuildSub(m); return; }
    if(id==Ray) { BuildRay(m); return; }
    if(id==Sky) { m.Ball({},V(240,240,240),0xffffff,0,28,16); return; }
    uint32_t seed=16419;
    auto rand01=[&seed](){ seed=1664525u*seed+1013904223u; return (seed>>8)*(1.f/16777216.f); };
    if(id==Shoal)
    {
        for(int i=0;i<680;++i)
        {
            const float t=rand01()*35-17;
            V center(12+std::abs(t)*.66f+rand01()*2,t,2.9f+.95f*std::sin(t*.38f));
            if(i>420) center=V(42+t*.4f,-12+t,7+std::sin(t*.5f));
            V p=center+V(rand01()*4,rand01()*2,rand01()*2-1);
            const float r=.14f+.19f*rand01();
            V nose=p+V(0,r,0),tail=p-V(0,r*.76f,0), up(0,0,.28f*r),side(.19f*r,0,0);
            Color c=i%11==0 ? 0xffbd66 : 0x75d9e3;
            m.Tri(nose,p+up,p+side,c,.68f);
            m.Tri(nose,p+side,p-up,0x227089,.12f);
            m.Tri(tail,p+side,p+up,c,.31f);
            m.Tri(tail,p-up,p+side,0x307e90,.2f);
            m.Tri(tail,tail-V(0,r*.53f,0)+up,tail-V(0,r*.48f,0)-up,c,.26f);
        }
    }
    if(id==Plankton)
    {
        for(int i=0;i<5800;++i)
        {
            V p(rand01()*110-30,rand01()*78-39,rand01()*31-9);
            float r=.006f+.034f*rand01();
            m.Ball(p,V(r,r,r),i%7?0x87d7dc:0xffd595,rand01()*2.f,4,2);
        }
    }
}
}
