#include "Dive.h"
#include "SeaSculptures.h"
#include "Bestiary.h"

namespace Sea
{
namespace
{
V Direction(float yaw,float pitch)
{
    return {std::cos(yaw)*std::cos(pitch), std::sin(yaw)*std::cos(pitch), std::sin(pitch)};
}

// Stop at the first obstacle, refining the last safe sample to avoid visible steps.
float ClearDistance(V start,V axis,float length,V hero)
{
    auto blocked=[&](float distance)
    {
        const V probe=start+axis*distance;
        return Length(ResolveReef(probe,.24f)-probe)>.0001f ||
               Length(ResolveFauna(probe,.24f,hero)-probe)>.0001f;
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
V Dive::Sight() const { return Direction(yaw,pitch-.019f); }
V Dive::RayCenter() const
{
    return {17+.48f*std::sin(age*.19f),-4+1.75f*std::sin(age*.34f),10.25f+.32f*std::sin(age*.48f)};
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
        sub=next;
        for(int n=0;n<5;++n)
        {
            const V from=sub;
            sub.x=std::clamp(sub.x,-19.f,64.f);
            sub.y=std::clamp(sub.y,-30.f,30.f);
            sub.z=std::min(sub.z,16.f);
            sub=ResolveFauna(sub,2.35f,RayCenter());
            sub=ResolveReef(sub,2.35f);
            if(Length(sub-from)<.0002f) break;
        }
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
    camera=sub+arm*ClearDistance(sub,arm,extension,RayCenter());
}

void BuildPart(Mesh& m,int id)
{
    if(id==ReefBody) { BuildReef(m); return; }
    if(id==Vessel) { BuildSub(m); return; }
    if(id==Ray) { BuildChoir(m); return; }
    if(id==Drifters) { BuildDrifters(m); return; }
    if(id==Sky) { m.Ball({},V(240,240,240),0xffffff,0,28,16); return; }
    uint32_t seed=16419;
    auto rand01=[&seed](){ seed=1664525u*seed+1013904223u; return (seed>>8)*(1.f/16777216.f); };
    if(id==Shoal)
    {
        // Disjoint swept bays. Keep the telegraph line to the first target open.
        const V schools[]={{10,-5,3.7f},{20,6,2.8f},{34,-6,10},{36,6,4},{56,-14,10},{48,12,4},{-11,2,3}};
        std::vector<V> placed;
        for(int k=0;k<7;++k)
        for(int j=0;j<130;++j)
        {
            float u=rand01()*2-1;
            const V p=schools[k]+V(u*5,rand01()*2.1f-1.f+.8f*std::sin(3*u),.92f*std::sin(u*3.8f)+rand01()*1.45f-.72f);
            // 1.13 m swim + 3.04 m escape + 0.41 m animated body. Include hero travel.
            if(Length(ResolveReef(p,4.62f)-p)>.001f || Length(ResolveFauna(p,6.55f,{17,-4,10.25f})-p)>.001f) continue;
            bool busy=false;
            for(V b:placed) if(Length(p-b)<.43f) { busy=true; break; }
            if(busy) continue;
            placed.push_back(p);
            const float r=.12f+.12f*rand01();
            const V f=Unit(V(1,.2f*std::cos(u*3),.04f)),y=Unit(Cross({0,0,1},f)),z=Cross(f,y);
            const int base=int(m.vertices.size());
            const Color back=k%3==1 ? 0x9d543b : 0x086c8a;
            const Color flash=k%3==1 ? 0xffb251 : 0xb2edf7;
            V nose=p+f*r,tail=p-f*r*.86f,top=p+z*r*.29f,belly=p-z*r*.23f;
            for(float sign : {-1.f,1.f})
            {
                V side=p+y*(r*.19f*sign);
                m.Tri(nose,side,top,back,.18f);
                m.Tri(tail,top,side,back,.27f);
                m.Tri(nose,belly,side,flash,.62f);
                m.Tri(tail,side,belly,flash,.5f);
                m.Tri(tail,tail-f*r*.48f+z*(sign*r*.35f),tail-f*r*.26f,flash,.32f);
                m.Tri(side,side+y*(sign*r*.26f)-f*r*.41f,p-f*r*.4f,back,.18f);
            }
            m.pivots.resize(m.vertices.size(),p);
            for(int i=base;i<int(m.vertices.size());++i)
                m.vertices[i].motion=float(k+1)+.1f*std::max(0.f,Dot(p-m.vertices[i].p,f)/r);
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
