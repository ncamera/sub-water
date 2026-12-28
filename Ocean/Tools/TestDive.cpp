#include "Dive.h"
#include "Reef.h"
#include "Bestiary.h"
#include <iostream>
#include <stdexcept>

namespace
{
using namespace Sea;

void Check(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

void Advance(Dive& state, Controls input, int frames, int fps=60)
{
    for (int i=0; i<frames; ++i)
        state.Step(1.f/fps,input);
}

void Navigation()
{
    Dive boat;
    const V initialRay = boat.RayCenter();
    Advance(boat, {}, 60);
    Check(Length(boat.sub)<.001f && boat.lamp && !boat.found,"spawn state");
    Check(Length(initialRay-boat.RayCenter())>.1f,"ray motion");
    Controls input;
    input.light=true;
    input.turn=Pi/2;
    boat.Step(1.f/60,input);
    Check(!boat.lamp && boat.Forward().y>.99f,"lamp toggle and mouse yaw");
    Advance(boat, {}, 60);
    Check(!boat.lamp && boat.Sight().y>.99f && boat.camera.y<-6,"camera settles behind yaw");
    input={};
    input.tilt=10;
    boat.Step(.02f,input);
    Check(boat.Forward().z>.8f && boat.Forward().y>0,"pitch stops before vertical");
    for (float sign : {-1.f,1.f})
    {
        Dive x,y,z;
        input={};
        input.throttle=sign;
        Advance(x,input,40);
        input={};
        input.strafe=sign;
        Advance(y,input,40);
        input={};
        input.lift=sign;
        Advance(z,input,40);
        Check(x.sub.x*sign>2 && y.sub.y*sign>2 && z.sub.z*sign>2,"six-axis movement");
        Check(y.bank*sign>.05f,"lateral bank");
        Advance(x,{},120);
        Check(Length(x.velocity)<.01f,"coasting settles");
    }
    Dive slow, fast;
    input={};
    input.throttle=input.strafe=input.lift=1;
    Advance(slow,input,60);
    input.boost=true;
    Advance(fast,input,60);
    Check(Length(slow.velocity)<=5.41f && Length(fast.velocity)<=10.01f &&
          Length(fast.velocity)>1.7f*Length(slow.velocity),"normalized boosted direction");
}

void Contact()
{
    Dive boat;
    Controls ping;
    ping.ping=true;
    boat.Step(.01f,ping);
    Controls swim;
    swim.throttle=1;
    swim.boost=true;
    Advance(boat,swim,30);
    boat.Step(.01f,ping);
    Check(Length(boat.origin)<.001f && boat.pulse>.5f,"cooldown preserves emission origin");
    Advance(boat,swim,100);
    Advance(boat,{},60);
    const float distance=Length(boat.beacon-boat.sub);
    Check(!boat.found && distance<ScanRange,"beacon reachable from spawn without an automatic scan");
    boat.Step(.01f,ping);
    Check(!boat.found && Length(boat.origin-boat.sub)<.01f,"pulse has travel time");
    Advance(boat,{},65);
    Check(boat.found,"beacon responds to local pulse");
    Advance(boat,{},150);
    Check(boat.found,"discovery persists past cooldown");
}

void Survey()
{
    for(int fps : {30,60,144})
    {
        Dive boat;
        const float dt=1.f/fps;
        Controls ping, record;
        ping.ping=true;
        record.interact=true;
        boat.Step(dt,record);
        Check(boat.station==0 && !boat.complete,"recording requires an echo");
        auto travel=[&](float throttle,float strafe,float lift,float seconds)
        {
            Controls swim;
            swim.throttle=throttle;
            swim.strafe=strafe;
            swim.lift=lift;
            swim.boost=true;
            Advance(boat,swim,int(std::round(seconds*fps)),fps);
            Advance(boat,{},fps,fps);
        };
        auto sample=[&]()
        {
            Check(Length(boat.sub-boat.beacon)<ScanRange,"route outside sonar range");
            boat.Step(dt,ping);
            Advance(boat,{},fps,fps);
            Check(boat.found && !boat.missed,"station acquired");
            boat.Step(dt,record);
        };
        travel(1,0,0,2);
        sample();
        Check(boat.station==1 && !boat.found && Length(boat.beacon-Meridian)<.001f,"Ember Shelf active");
        travel(0,0,1,1.25f);
        travel(1,-.2f,0,3);
        sample();
        Check(boat.station==2 && !boat.found && Length(boat.beacon-Spire)<.001f,"The Veil active");
        travel(.4f,1,0,2);
        sample();
        boat.Step(dt,record);
        Check(boat.complete && boat.found && boat.station==2,"completion persists");
    }
}

void SonarBoundary()
{
    for(int fps : {30,60,144})
        for(float offset : {0.f,.001f})
        {
            Dive boat;
            boat.beacon={ScanRange+offset,0,0};
            Controls ping;
            ping.ping=true;
            boat.Step(1.f/fps,ping);
            Controls swim;
            swim.throttle=1;
            Advance(boat,swim,fps-2,fps);
            Check(!boat.found && !boat.missed,"pulse still travelling");
            boat.Step(1.f/fps,swim);
            Check(boat.found==(offset==0) && boat.missed==(offset>0),"13 m inclusive from emission");
            Advance(boat,{},fps,fps);
            boat.Step(1.f/fps,ping);
            Check(!boat.missed,"retry clears miss");
            Advance(boat,{},fps,fps);
            Check(boat.found,"retry from closer position");
        }
}

void Orbit()
{
    Check(std::abs(MouseRadians(-500,1.5f)+.9f)<.00001f,"raw mouse scale");
    for(int fps : {30,60,144})
    {
        Dive boat;
        Controls look;
        look.turn=Pi;
        look.tilt=.7f;
        for(int i=0;i<12;++i)
        {
            boat.Step(1.f/fps,look);
            const V aft=Unit(boat.camera-boat.sub);
            Check(Dot(aft,boat.Forward())<-.96f && Dot(boat.Sight(),boat.Forward())>.998f,
                "half-turn and pitch apply to camera on same frame");
            Check(Length(ResolveReef(boat.camera,.22f)-boat.camera)<.002f,"rapid turn camera clearance");
            look.tilt=-look.tilt;
        }
        look={};
        look.reducedMotion=look.levelTravel=true;
        look.chaseDistance=6;
        look.tilt=.9f;
        boat.Step(1.f/fps,look);
        look.tilt=0;
        look.throttle=look.strafe=1;
        Advance(boat,look,fps,fps);
        Check(boat.Forward().z>.7f && std::abs(boat.sub.z)<.001f,"level travel retains pitch");
        Check(std::abs(boat.bank)<.005f && std::abs(Length(boat.camera-boat.sub)-6.18f)<.03f,
            "reduced motion suppresses lean and speed zoom");
    }
}

Dive AtSeabed(float tilt)
{
    Dive boat;
    Controls swim;
    swim.boost=true;
    swim.lift=-1;
    Advance(boat,swim,120);
    swim={};
    swim.tilt=tilt;
    boat.Step(1.f/60,swim);
    Advance(boat,{},120);
    return boat;
}

void CameraAtSeabed()
{
    const Dive boat=AtSeabed(10);
    Check(boat.Forward().z>.8f,"pitch up at seabed");
    Check(Length(boat.camera-boat.sub)>=2.f-.001f,"chase arm collapsed at seabed");
    Check(boat.camera.z>=Bed(boat.camera.x,boat.camera.y)+.219f,"camera beneath seabed");
}

void BowAtSeabed()
{
    const Dive boat=AtSeabed(-10);
    Check(boat.Forward().z<-.8f,"pitch down at seabed");
    const V bow=boat.sub+boat.Forward()*1.71f;
    Check(bow.z>Bed(bow.x,bow.y),"bow penetrated seabed");
}

void Collision()
{
    constexpr float hullRadius=2.35f;
    Dive boat=AtSeabed(0);
    Check(std::abs(boat.sub.z-Bed(boat.sub.x,boat.sub.y)-hullRadius)<.001f,"seabed clearance");
    Controls swim;
    swim.boost=true;
    swim.lift=1;
    Advance(boat,swim,240);
    Check(std::abs(boat.sub.z-16)<.001f,"upper water boundary");

    boat=Dive{};
    boat.yaw=std::atan2(boat.beacon.y,boat.beacon.x);
    swim.lift=0;
    swim.throttle=1;
    float nearest=100;
    for (int i=0; i<90; ++i)
    {
        boat.Step(.05f,swim);
        nearest=std::min(nearest,Length(boat.beacon-boat.sub));
        Check(Length(ResolveReef(boat.camera,.22f)-boat.camera)<.002f,"chase camera clearance");
        Check(std::abs(Length(boat.Sight())-1)<.001f,"camera direction");
    }
    Check(nearest>=hullRadius+1.15f-.01f && nearest<ScanRange,"boost cannot penetrate the lens");
}

void Impact()
{
    for(int fps : {30,60,144})
    {
        Dive boat;
        Controls swim;
        swim.throttle=1;
        swim.lift=-1;
        swim.boost=true;
        float peak=0;
        for(int frame=0;frame<2*fps;++frame)
        {
            boat.Step(1.f/fps,swim);
            peak=std::max(peak,boat.impact);
        }
        std::cout<<"Impact "<<fps<<" Hz: peak "<<peak<<", sustained "<<boat.impact<<", x "<<boat.sub.x<<", z "<<boat.sub.z<<", vx "<<boat.velocity.x<<'\n';
        Check(peak>.4f && peak<=1 && boat.impact<.01f,"impact decays under sustained thrust");
        Check(boat.velocity.x>6,"seabed contact preserves lateral speed");
    }
}

void Benchmark()
{
    Dive boat;
    for(int phase=0;phase<780;++phase)
    {
        Controls motion;
        if(phase>=180 && phase<410) motion.throttle=.93f;
        if(phase>=420 && phase<490) motion.strafe=.34f;
        motion.ping=phase==500;
        boat.Step(1.f/60,motion);
    }
    Check(boat.found && boat.station==0,"benchmark acquires the first station at phase 779");
}

void Consistency()
{
    auto route=[](int fps,int style)
    {
        Dive state;
        state.style=style;
        Controls input;
        input.throttle=1;
        input.turn=.8f/fps;
        input.tilt=.2f/fps;
        Advance(state,input,2*fps,fps);
        Check(state.style==style,"style preserved");
        return state;
    };
    const Dive reference=route(60,0);
    for (int style : {0,1,2})
        for (int fps : {30,60,120,144})
        {
            const Dive test=route(fps,style);
            Check(Length(reference.sub-test.sub)<.05f &&
                  Length(reference.camera-test.camera)<.12f &&
                  Length(reference.Sight()-test.Sight())<.01f,"two-second route across frame rates and styles");
        }
}

void Separation()
{
    CheckAnimals();
    Dive dive;
    dive.age=7.5167f;
    Check(Length(dive.RayCenter()-Lens)>14.f,"former wing and lens intersection");
    Mesh scene;
    BuildReef(scene);
    struct Bay { V low, high; };
    // Independent of the collision solver. The complete displacement envelopes
    // must fit between static triangle bounds over the entire swim cycle.
    const Bay bays[]={
        {{11.52f,-13.75f,7.33f},{22.48f,5.75f,14.07f}},
        {{49,10,3},{55,21,14}},{{40,-14,2},{45,-5,7}}
    };
    for(const auto& bay:bays)
    {
        int overlaps=0;
        for(size_t i=0;i<scene.indices.size();i+=3)
        {
            const auto& a=scene.vertices[scene.indices[i]];
            const auto& b=scene.vertices[scene.indices[i+1]];
            const auto& c=scene.vertices[scene.indices[i+2]];
            const float pad=1.2f*std::max({a.motion,b.motion,c.motion});
            auto spans=[&](float V::*axis){
                return std::min({a.p.*axis,b.p.*axis,c.p.*axis})-pad<=bay.high.*axis &&
                       std::max({a.p.*axis,b.p.*axis,c.p.*axis})+pad>=bay.low.*axis;
            };
            if(spans(&V::x)&&spans(&V::y)&&spans(&V::z)) ++overlaps;
        }
        std::cout<<"Reef triangles in swim volume x="<<bay.low.x<<": "<<overlaps<<'\n';
        Check(!overlaps,"solid intrusion into swimming volume");
    }
    Check(Occlusion({},Unit(Lens),40)<Length(Lens),"instrument casts a shadow");
    Check(Occlusion({},{0,0,1},16)>15.99f,"clear vertical projector ray");
}

#include "SchoolTests.h"
#include "GardenTests.h"

namespace Water
{
using std::min;
using std::max;
#include "../Shaders/Range.ush"
}

void Ecology()
{
    Check(Water::LampRange(28.f)==1 && Water::LampRange(31.99f)<.0001f &&
          Water::LampRange(32.f)==0 && Water::LampRange(std::hypot(31.99f,10.f))==0,"lamp cutoff");
    for(int fps:{30,60,144})
    {
        Dive trial;
        Advance(trial,{},fps,fps);
        Check(trial.ticks==60,"fixed-rate ecosystem");
        const Member* target=trial.Target();
        Check(target!=nullptr,"opening has an accessible specimen");
        const uint32_t id=target->id;
        const bool fruit=target->species==Species::Pod;
        Check(!trial.Act(id,fruit ? Dive::Action::Capture : Dive::Action::Harvest),"wrong tool");
        Check(!trial.Act(id+5000,Dive::Action::Damage,1.f),"stale ID");
        Check(!trial.Act(id,Dive::Action::Damage,-1.f),"negative damage");
        Check(trial.Act(id,Dive::Action::Damage,.25f) && target->health==.75f,"health persists");
        trial.found=true;
        Controls collect;
        collect.interact=true;
        trial.Step(0,collect);
        Check(trial.station==1 && !trial.samples && target->Alive(),"recording takes priority");
        trial.Step(0,collect);
        Check(trial.samples==1 && trial.pods+trial.catches==1 && !target->Alive() && trial.sampleFlash>1,"collect nearby living specimen");
        Check(!trial.Act(id,Dive::Action::Damage,1.f),"removed member inaccessible");
    }
    Dive kill;
    const V fish=kill.school.fish.front().life.position;
    kill.yaw=std::atan2(fish.y,fish.x);
    kill.pitch=std::atan2(fish.z,std::hypot(fish.x,fish.y));
    for(auto& p:kill.garden.plants) p.life.state=State::Harvested;
    const auto* victim=kill.Target();
    Check(victim && victim->species==Species::Fish,"fish selectable");
    Mesh live,removed;
    kill.DrawLife(live);
    Check(kill.Act(victim->id,Dive::Action::Damage,1.f) && victim->state==State::Dead && !kill.samples,"lethal damage is not a catch");
    kill.DrawLife(removed);
    Check(removed.indices.size()<live.indices.size(),"dead fish leaves the mesh");
    kill=Dive{};
    Check(!kill.samples && kill.Target(),"reset repopulates");
    for(auto& p:kill.garden.plants) p.life.state=State::Harvested;
    Controls catchFish;
    catchFish.interact=true;
    kill.Step(0,catchFish);
    Check(kill.catches==1 && kill.samples==1,"fish capture");
    kill=Dive{};
    for(auto& f:kill.school.fish) f.life.state=State::Captured;
    kill.Step(0,catchFish);
    Check(kill.pods==1 && kill.samples==1,"pod collection");
    kill=Dive{};
    for(auto& f:kill.school.fish) f.life.state=State::Captured;
    for(auto& p:kill.garden.plants) p.life.state=State::Harvested;
    Member& hidden=kill.school.fish.front().life;
    hidden.state=State::Alive;
    hidden.position={0,0,Bed(0,0)-1};
    kill.sub={0,0,Bed(0,0)+3.f};
    kill.pitch=-1.16f;
    Check(!kill.Target(),"no harvest through the seabed");
}

void Geometry()
{
    for (int part=0;part<PartCount;++part)
    {
        Mesh mesh;
        BuildPart(mesh,part);
        std::cout<<"Part "<<part<<" triangles "<<mesh.indices.size()/3<<'\n';
        Check(!mesh.indices.empty() && mesh.indices.size()%3==0,"triangle list");
        for (const auto& v : mesh.vertices)
        {
            Check(std::isfinite(Length(v.p)) && std::isfinite(v.glow) && v.glow>=0,"finite mesh data");
            Check(std::abs(Length(v.n)-1)<.001f,"unit mesh normals");
        }
        for (int index : mesh.indices)
            Check(index>=0 && size_t(index)<mesh.vertices.size(),"index in bounds");
        for (size_t i=0; i<mesh.indices.size(); i+=3)
        {
            const V a=mesh.vertices[mesh.indices[i]].p;
            const V b=mesh.vertices[mesh.indices[i+1]].p;
            const V c=mesh.vertices[mesh.indices[i+2]].p;
            Check(Length(Cross(b-a,c-a))>0,"nondegenerate triangle");
        }
    }
}
}

int main()
{
    int failures=0;
    for (auto test : {Navigation,Contact,Survey,SonarBoundary,Orbit,CameraAtSeabed,BowAtSeabed,
                      Collision,Impact,Benchmark,Consistency,Separation,SchoolTests,GardenTests,Ecology,Geometry})
    {
        try { test(); }
        catch (const std::exception& error)
        {
            std::cerr<<"Failed: "<<error.what()<<'\n';
            ++failures;
        }
    }
    if (!failures) std::cout<<"Passed navigation, contact, collision, timing and mesh checks.\n";
    return failures;
}
