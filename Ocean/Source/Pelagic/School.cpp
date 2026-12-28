#include "School.h"
#include "Bestiary.h"
#include "Reef.h"

namespace Sea
{
namespace Fry
{
constexpr float Dt=1.f/60.f;
const V Up(0,0,1);
struct Nursery { V center; float yaw, speed; int count; };
const Nursery Bays[]={
    {{5.7f,3.65f,1.48f}, -1.25f,.84f,17},
    {{11,-5,4.45f}, .45f,.62f,14},
    {{24,5,3.35f}, -.25f,.88f,12},
    {{33,-6,9.2f}, 1.36f,.75f,11},
    {{37,6,4}, 2.12f,.56f,9},
    {{55,-13,8}, -.53f,.68f,9},
    {{48,11,4}, 1.22f,.81f,10},
    {{-10,4,5}, 1.03f,.77f,7}
};

V Limit(V x,float cap)
{
    const float d2=Dot(x,x);
    return d2>cap*cap ? x*(cap/std::sqrt(d2)) : x;
}

V Horizontal(float angle) { return V(std::cos(angle),std::sin(angle),0); }

V Away(V offset,V fallback)
{
    return Dot(offset,offset)<1.e-8f ? fallback : Unit(offset);
}

// Project the body as one piece, including its widest tail pose. A tight
// corner between the hull and a wall needs a sideways route out of the gap.
V Contact(V p,const Stimulus& s,float radius)
{
    const float keel=2.35f+radius+.12f;
    for(int i=0;i<5;++i)
    {
        const V before=p;
        if(Length(p-s.hull)<keel)
            p=s.hull+Away(p-s.hull,Up)*keel;
        p=ResolveFauna(p,radius,s.hero);
        p=ResolveReef(p,radius);
        if(Length(p-s.hull)<keel-.001f)
        {
            const V n=Away(p-s.hull,Up);
            const V slide=std::abs(n.z)<.85f ? Unit(Up-n*n.z) : Across(n);
            if(i<4) p=p+slide*(keel-Length(p-s.hull)+.05f);
        }
        else if(Length(p-before)<.001f) return p;
    }
    // A pinched gap can defeat projection. Try nearby clear points on the hull
    // sphere in widening arcs before accepting a final constrained position.
    if(Length(p-s.hull)<keel-.001f)
    {
        const V n=Away(p-s.hull,Up), u=Across(n), v=Cross(n,u);
        for(float arc:{.18f,.4f,.74f,1.1f,1.55f})
            for(V dir:{u,-u,v,-v})
            {
                const V q=s.hull+(n*std::cos(arc)+dir*std::sin(arc))*keel;
                if(Length(ResolveFauna(q,radius,s.hero)-q)<.001f && Length(ResolveReef(q,radius)-q)<.001f)
                    return q;
            }
    }
    return p;
}

V Intention(const Fish& f,const std::vector<Fish>& group,const Stimulus& s)
{
    const V p=f.life.position;
    const Nursery& bay=Bays[f.school];
    const V forward=Horizontal(bay.yaw), across=Cross(Up,forward);
    const float angle=s.time*bay.speed*.39f+f.phase*.145f;
    const V patrol=forward*(2.55f*std::sin(angle))+across*(1.13f*(1-std::cos(angle)))
        +Up*(.42f*std::sin(f.phase+angle*2));
    const V tangent=forward*std::cos(angle)+across*(.6f*std::sin(angle));
    V aim=tangent*bay.speed+Limit((f.home+patrol-p)*.88f,1.7f);
    V separation,align;
    int count=0;
    for(const Fish& other:group)
    {
        if(!other.life.Alive() || &f==&other) continue;
        const V delta=p-other.life.position;
        const float d2=Dot(delta,delta);
        if(d2>4.f) continue;
        if(d2<1.f)
        {
            const float gap=std::max(.025f,std::sqrt(d2));
            separation=separation+Away(delta,f.life.id<other.life.id ? Up : -Up)*(1-gap);
        }
        if(f.school==other.school) { align=align+other.velocity; ++count; }
    }
    if(count) aim=aim*.76f+align*(.24f/count);
    const V wash=p-s.hull;
    const float distance=Length(wash);
    const float approach=std::max(0.f,Dot(s.velocity,Away(wash,Up)));
    const float nearHull=std::clamp((4.3f+approach*.28f-distance)*.6f,0.f,1.f);
    const V noise=Up*(.38f*std::sin(f.phase+s.time*3.1f))+across*(.29f*std::sin(f.phase*2));
    const V reflex=(f.escape+noise)*(3.48f*f.alert);
    const V bow=Away(wash-s.velocity*.16f,Up)*(nearHull*(2.8f+.35f*approach));
    // Trailing pressure deficit draws fish inward. Alternating vortices lift
    // them after the bow has passed, even outside the direct contact zone.
    const float speed=Length(s.velocity);
    V wake;
    if(speed>.4f && distance<10)
    {
        const V axis=s.velocity/speed;
        const float behind=-Dot(wash,axis);
        if(behind>0)
        {
            const V radial=wash+axis*behind;
            const float strength=(1-distance*.1f)*speed/(1.f+.48f*Dot(radial,radial));
            wake=(Across(axis)*std::sin(behind*1.82f-s.time*5.7f)-radial*.39f)*strength;
        }
    }
    return Limit(aim*(1-.65f*f.alert)+reflex+bow+wake+separation*3.55f,5.6f);
}
}

School::School()
{
    using namespace Fry;
    uint32_t seed=31603;
    auto random=[&](){ seed=1664525u*seed+1013904223u; return (seed>>8)*(1.f/16777216.f); };
    fish.reserve(90);
    int school=0;
    for(const Nursery& bay:Bays)
    {
        const V f=Horizontal(bay.yaw);
        for(int i=0;i<bay.count;++i)
        {
            Fish item;
            item.school=school;
            item.scale=.47f+.23f*random();
            item.phase=6.28f*random();
            item.beat=item.phase;
            item.facing=f;
            item.velocity=f*bay.speed;
            item.life.species=Species::Fish;
            item.life.id=2001+school*32+i;
            for(int attempt=0;attempt<9;++attempt)
            {
                float a=6.f*random()-3.f,b=2.8f*random()-1.4f,c=2.f*random()-1.f;
                V p=bay.center+f*a+Cross(Up,f)*b+Up*(c+.38f*a);
                if(i==0 && !school && !attempt) p={4.1f,2.23f,1.18f};
                if(Length(p)<4.33f || Length(ResolveReef(p,.86f)-p)>.001f ||
                   Length(ResolveFauna(p,.85f,{17,-4,10.25f})-p)>.001f) continue;
                bool busy=false;
                for(const Fish& neighbor : fish)
                    if(Length(p-neighbor.home)<.79f) { busy=true; break; }
                if(busy) continue;
                item.home=item.life.position=p;
                fish.push_back(item);
                break;
            }
        }
        ++school;
    }
}

void School::Tick(const Stimulus& s)
{
    using namespace Fry;
    // Gather all peer steering before committing motion. A captured fish
    // immediately leaves the neighborhood without invalidating persistent IDs.
    motion+=((s.calm?.29f:1.f)-motion)*.1f;
    for(size_t i=0;i<fish.size();++i)
    {
        Fish& f=fish[i];
        if(!f.life.Alive()) continue;
        const V p=f.life.position, offset=p-s.hull;
        f.alert*=.978f;
        if(s.Hit(p,f.seen))
        {
            f.alert=1;
            f.escape=Away(p-s.origin,Up);
        }
        if(f.life.health<f.lastHealth)
        {
            f.alert=1;
            f.escape=Away(offset,Up);
        }
        f.lastHealth=f.life.health;
        if(Length(offset)<3.95f+.18f*std::max(0.f,Dot(s.velocity,Away(offset,Up))))
        {
            f.alert=std::max(.78f,f.alert);
            f.escape=Away(offset,Up);
        }
        f.steering=Intention(f,fish,s);
    }
    for(size_t i=0;i<fish.size();++i)
    {
        Fish& f=fish[i];
        if(!f.life.Alive()) continue;
        f.velocity=f.velocity+(f.steering-f.velocity)*(.081f+.127f*f.alert);
        const V next=f.life.position+f.velocity*Dt;
        f.life.position=Contact(next,s,.88f*f.scale);
        const V correction=f.life.position-next;
        if(Dot(correction,correction)>1.e-9f)
        {
            const V normal=Unit(correction);
            f.velocity=f.velocity-normal*std::min(0.f,Dot(f.velocity,normal));
        }
        V desire=Away(f.velocity,f.facing);
        // Linear heading interpolation stalls when the new course is directly aft.
        if(Dot(f.facing,desire)<-.97f) desire=Unit(Cross(Up,f.facing))*(f.life.id%2?1.f:-1.f);
        const float turn=Dot(Cross(f.facing,desire),Up);
        const V face=f.facing+(desire-f.facing)*(.14f+.13f*f.alert);
        f.facing=Unit(V(face.x,face.y,std::clamp(face.z,-.88f,.88f)));
        if(std::abs(f.facing.z)>.93f)
            f.facing=Unit(Away(V(f.facing.x,f.facing.y,0),Horizontal(Bays[f.school].yaw))*.4f+Up*f.facing.z);
        f.roll+=(turn*.58f-f.roll)*.18f;
        f.bend+=(turn*.16f-f.bend)*.14f;
        f.beat=std::fmod(f.beat+Dt*(5.5f+Length(f.velocity)*3.55f+f.phase*.31f),2*Pi);
    }
}

namespace Fry
{
void Swallowtail(Mesh& m,const Fish& f,float motion)
{
    // Seven tapered cross sections carry the ink cap and the lateral silver line.
    // The beat travels aft. Slow steering bends the peduncle opposite the bank.
    const V forward=f.facing;
    const V flat=Unit(Cross(Up,forward));
    const V right=flat*std::cos(f.roll)+Cross(forward,flat)*std::sin(f.roll);
    const V up=Cross(forward,right);
    const auto at=[&](float x,float y,float z)
    {
        const float tail=std::max(0.f,-x)*1.37f;
        const float bend=tail*tail*((.145f+.064f*f.alert)*std::sin(f.beat+x*4.4f)-f.bend);
        return f.life.position+(forward*x+right*(y+bend*motion)+up*z)*f.scale;
    };
    const bool blue=(f.life.id%3)==1;
    const Color ink=blue?0x122d57:0x0c3540, flank=blue?0x3474a4:0x118d86;
    const Color foil=blue?0x98b9ec:0x95f4d3, spot=f.life.id%4?0xff613c:0xff9c45;
    const float glint=.44f+.5f*f.alert;
    const Color skin[]={flank,ink,ink,ink,flank,0xcbf3e5,0xffffed,0xcbf3e5};
    constexpr int N=8;
    constexpr float C=.70710678f;
    const float radial[]={1,C,0,-C,-1,-C,0,C};
    const float height[]={0,C,1,C,0,-C,-1,-C};
    const float xx[]={.383f,.278f,.153f,.042f,-.082f,-.222f,-.365f};
    const float yy[]={.025f,.082f,.101f,.104f,.085f,.047f,.015f};
    const float zz[]={.047f,.124f,.167f,.19f,.157f,.087f,.041f};
    const float tilt[]={.85f,.51f,.16f,0,-.33f,-.5f,-.15f};
    const int base=int(m.vertices.size());
    for(int j=0;j<7;++j)
        for(int i=0;i<N;++i)
        {
            const V normal=Unit(right*radial[i]+up*(.72f*height[i])+forward*tilt[j]);
            const bool patch=j==2 && (i==0 || i==4);
            const bool sheen=i>=5;
            const Color color=patch?spot:skin[i];
            const int a=m.Add(at(xx[j],yy[j]*radial[i],zz[j]*height[i]),normal,color,
                             patch?1.15f+f.alert:(sheen?glint:.19f));
            if(j)
            {
                const int b=i==N-1?a+1-N:a+1;
                m.Face(a-N,b-N,a);
                m.Face(a,b-N,b);
            }
        }
    for(int j:{0,6})
    {
        const int pole=m.Add(at(j==0?.405f:-.392f,0,0),j==0?forward:-forward,flank,.19f);
        for(int i=0;i<N;++i)
            m.Face(pole,base+j*N+i,base+j*N+(i+1)%N);
    }

    const float flare=.21f+.047f*std::sin(f.beat*.54f)*motion;
    for(float side:{-1.f,1.f})
    {
        // Lacquer pupil, pale iris and a fixed pinprick of reflected light.
        auto eye=[&](float radius,float y,Color color,float glow)
        {
            const V n=right*side;
            const int start=int(m.vertices.size());
            for(int i=0;i<N;++i)
                m.Add(at(.265f+radius*radial[i],side*y,.034f+radius*height[i]),n,color,glow);
            for(int i=1;i<N-1;++i) m.Face(start,start+i,start+i+1);
        };
        eye(.046f,.09f,0xffd2a0,.92f);
        eye(.032f,.092f,0x051329,.08f);
        m.Tri(at(.27f,side*.095f,.058f),at(.285f,side*.095f,.041f),
              at(.26f,side*.095f,.045f),0xe3ffff,1.7f);
        const V wing=at(-.17f,side*flare,-.082f+.052f*motion*std::sin(f.beat));
        m.Quad(at(.125f,side*.092f,-.032f),at(.03f,side*.091f,-.038f),
               at(-.061f,side*.19f,-.127f),wing,foil,glint);
        m.Tri(at(.125f,side*.092f,-.032f),wing,at(.067f,side*.131f,-.021f),flank,.3f);

        // Narrow foil tips give the tail a fork even in silhouette.
        const float lobe=side*(.25f+.035f*std::cos(f.phase));
        const V joint=at(-.32f,0,.042f*side), lip=at(-.44f,0,0);
        const V tip=at(-.682f,0,lobe), inner=at(-.54f,0,lobe*.35f);
        const V spur=at(-.535f,0,lobe*.8f);
        m.Quad(joint,lip,inner,spur,flank,.37f);
        m.Tri(spur,inner,tip,foil,glint+.18f);
        m.Tri(joint,spur,at(-.485f,0,lobe*.83f),foil,glint);
    }
    m.Quad(at(.08f,0,.15f),at(-.166f,0,.29f),at(-.145f,0,.19f),at(-.24f,0,.062f),foil,.48f);
    m.Tri(at(.065f,0,-.171f),at(-.145f,0,-.262f),at(-.17f,0,-.11f),flank,.32f);
}
}

void School::Draw(Mesh& mesh) const
{
    for(const Fish& f:fish)
        if(f.life.Alive()) Fry::Swallowtail(mesh,f,motion);
}
}
