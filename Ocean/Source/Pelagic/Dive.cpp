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
    sampleFlash=std::max(0.f,sampleFlash-dt);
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
    else if(input.interact)
    {
        if(const Member* target=Target())
            Act(target->id,target->species==Species::Pod ? Action::Harvest : Action::Capture);
    }
    if(input.ping && pulse>=PingCooldown-.00001f)
    {
        pulse=0;
        ++wave;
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
    AdvanceLife(dt,input.reducedMotion);
    const Member* target=Target();
    nearby=target ? (target->species==Species::Pod ? 1 : 2) : 0;
}

void Dive::AdvanceLife(float dt,bool calm)
{
    // Limit catch-up work after a hitch. Backdate the moving sonar front
    // for each substep rather than broadcasting to the whole colony at once.
    constexpr double step=1./60.;
    remainder+=std::clamp(dt,0.f,.1f);
    while(remainder+1.e-9>=step)
    {
        remainder-=step;
        const float lag=float(remainder);
        Stimulus event{sub-velocity*lag,velocity,origin,RayCenter(),age-lag,pulse-lag,wave,calm};
        garden.Tick(event);
        school.Tick(event);
        const V giant=event.hero;
        const float pressure=std::clamp((11.f-Length(giant-event.hull))*.18f,0.f,1.f);
        reflex=std::max(reflex*.973f,pressure);
        if(event.Hit(giant,lastEcho)) reflex=1;
        ++ticks;
    }
}

const Member* Dive::Target() const
{
    const Member* chosen=nullptr;
    const V facing=Forward();
    float best=100;
    auto consider=[&](const Member& member)
    {
        const V d=member.position-sub;
        const float dist2=Dot(d,d);
        if(!member.Alive() || dist2>36.f || dist2<.001f) return;
        const float range=std::sqrt(dist2);
        const float aim=Dot(d,facing)/range;
        const float score=range+(1-aim)*5.f;
        if(aim<.72f || score>=best) return;
        if(Occlusion(sub,d/range,range)<range-.06f) return;
        best=score;
        chosen=&member;
    };
    for(const auto& plant:garden.plants) consider(plant.life);
    for(const auto& animal:school.fish) consider(animal.life);
    return chosen;
}

bool Dive::Act(uint32_t id,Action action,float amount)
{
    const Member* target=Target();
    if(!target || target->id!=id) return false;
    auto apply=[&](Member& member)
    {
        if(action==Action::Damage)
        {
            if(!std::isfinite(amount) || amount<=0) return false;
            member.health=std::max(0.f,member.health-amount);
            if(member.health>0) return true;
            member.state=State::Dead;
        }
        else
        {
            if(action==Action::Capture && member.species==Species::Fish)
            {
                member.state=State::Captured;
                ++catches;
            }
            else if(action==Action::Harvest && member.species==Species::Pod)
            {
                member.state=State::Harvested;
                ++pods;
            }
            else return false;
            ++samples;
            sampleFlash=1.6f;
        }
        ++revision;
        return true;
    };
    for(auto& p:garden.plants) if(&p.life==target) return apply(p.life);
    for(auto& f:school.fish) if(&f.life==target) return apply(f.life);
    return false;
}

void Dive::DrawLife(Mesh& out) const
{
    garden.Draw(out);
    school.Draw(out);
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
    if(id==Shoal) { Dive{}.DrawLife(m); return; }
    if(id==Plankton)
    {
        // Low, non-harvestable epiphytes colour the edge of the sand channel.
        // Their roots stay pinned while the upper blades trail in the current.
        for(int patch=0;patch<245;++patch)
        {
            const float x=-10+rand01()*70;
            const float y=(patch%2 ? -1.f : 1.f)*(1.6f+rand01()*12.f);
            if(Bed(x,y)<-9) continue;
            const float height=.31f+rand01()*.93f;
            const Color tip=patch%7==0 ? 0xff9156 : patch%3 ? 0x70beb0 : 0xc5bc65;
            for(int k=0;k<16;++k)
            {
                const float a=k*2.4f+x;
                const V axis(std::cos(a),std::sin(a),0), side(-axis.y,axis.x,0);
                const float r=.09f+.051f*k;
                V root=V(x,y,0)+axis*r;
                root.z=Bed(root.x,root.y)-.11f;
                const float size=height*(.51f+.64f*rand01());
                for(int j=0;j<=5;++j)
                {
                    const float u=j*.2f;
                    const V mid=root+(axis*(u*u*.53f)+V(0,0,u*(1.11f-r*.65f)))*size;
                    const V w=side*(size*(.009f+.095f*std::sin(Pi*u)));
                    const V normal=Unit(V(0,0,u)-axis);
                    const Color tint=j==5 ? tip : j<2 ? 0x082031 : 0x20635a;
                    const int b=m.Add(mid-w,normal,tint,.26f*u*u);
                    m.Add(mid+w,normal,tint,.26f*u*u);
                    m.vertices[b].motion=m.vertices[b+1].motion=.001f+u*u*.22f;
                    if(j) { m.Face(b-2,b-1,b); m.Face(b,b-1,b+1); }
                }
            }
        }
        for(int i=0;i<5800;++i)
        {
            V p(rand01()*110-30,rand01()*78-39,rand01()*31-9);
            float r=.006f+.034f*rand01();
            m.Ball(p,V(r,r,r),i%7?0x87d7dc:0xffd595,rand01()*2.f,4,2);
        }
    }
}
}
