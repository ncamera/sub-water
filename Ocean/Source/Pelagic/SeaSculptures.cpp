#include "SeaSculptures.h"

namespace Sea
{
namespace Sculpture
{
constexpr Color Ink = 0x111925, Steel = 0x35434A, Nickel = 0x9FB1B3;
constexpr Color Egg = 0xF2E9C9, Honey = 0xF9AE20, Rust = 0xBD5526;
constexpr Color Ice = 0x62F8ED, Warm = 0xFFCA66, Glass = 0x114662;
inline V Axis() { return {1,0,0}; }

V Radial(float angle)
{
    return {0, std::cos(angle), std::sin(angle)};
}

// A section's finish covers the strip from this station to the next.
// A decreasing radius at a fixed x produces the forward-facing cap.
struct Section
{
    float x;
    float r;
    Color paint;
    float glow = 0;
};

template <int N>
void Lathe(Mesh& m, V origin, const Section (&profile)[N], int steps)
{
    for (int j=0; j<N-1; ++j)
    {
        const Section& a = profile[j];
        const Section& b = profile[j+1];
        const float pitch = a.r - b.r;
        const float width = b.x - a.x;
        int first = 0, second = 0;
        for (int i=0; i<=steps; ++i)
        {
            const V radial = Radial(2*Pi*i/steps);
            const V normal = Unit(radial*width + Axis()*pitch);
            const int left = m.Add(origin + Axis()*a.x + radial*a.r, normal, a.paint, a.glow);
            const int right = m.Add(origin + Axis()*b.x + radial*b.r, normal, a.paint, a.glow);
            if (i)
            {
                if (a.r > 0) m.Face(first, left, second);
                if (b.r > 0) m.Face(left, right, second);
            }
            first = left;
            second = right;
        }
    }
}


// Gannet No. 7. A pressure pear, a belt-drive screw and two swept,
// copper-bound hydroplanes. Stations are measured along the vessel's keel.
constexpr Color Petrol=0x19505a, Hull=0x204651, Gold=0xc88940, Brass=0xe4ad60;
constexpr Color Copper=0x934425, Grate=0x162627, Lamp=0xffc980, Red=0xc44c2c;

void Screw(Mesh& m)
{
    const V p(-1.67f,0,-.09f);
    const Section duct[]={
        {0,.356f,Grate},{-.025f,.36f,Gold},{-.042f,.386f,Brass},{-.03f,.402f,Copper},
        {.06f,.414f,Petrol},{.17f,.406f,Gold},{.19f,.398f,Steel},{.19f,.35f,Ink},{0,.356f,Grate}
    };
    Lathe(m,p,duct,56);
    for(int i=0;i<5;++i)
    {
        const float phase=i*2*Pi/5;
        const int first=int(m.vertices.size());
        for(int j=0;j<11;++j)
        {
            auto edge=[&](float t,float side){
                const float width=.18f+.26f*std::sin(t*Pi);
                return p+Axis()*(.067f+side*.052f*(1-t))+Radial(phase+.83f*t*t+side*width)*(.058f+.28f*t);
            };
            const float u=float(j)/11,v=float(j+1)/11;
            m.Quad(edge(u,-1),edge(v,-1),edge(v,1),edge(u,1),j==10?Brass:Copper);
        }
        for(int j=first;j<int(m.vertices.size());++j) m.vertices[j].motion=-1;
    }
    m.Ball(p+Axis()*.03f,{.115f,.095f,.095f},Gold,0,22,12);
    m.Ring(p-Axis()*.064f,Axis(),.052f,.009f,Brass,.055f,18);
    for(int i=0;i<8;++i)
    {
        const V radial=Radial(2*Pi*i/8);
        m.Tube(p+radial*.398f+Axis()*.142f,p+radial*.314f+Axis()*.5f,.023f,.044f,Steel,0,7);
        m.Ball(p+radial*.379f-Axis()*.033f,{.012f,.016f,.016f},Ink,0,6,4);
    }
}

void Fin(Mesh& m,float hand)
{
    // Bowed silk-and-bronze vanes taper into a split swallow tail.
    auto point=[&](float u,float v){
        const float front=.79f-1.04f*u*u;
        const float chord=1.53f*(1-u)+.23f+.35f*std::sin(Pi*u);
        return V(front-chord*v,hand*(.43f+1.14f*u-.082f*v*v),
            -.08f+.34f*u*u*u+.088f*std::sin(v*Pi)-.11f*std::sin(u*Pi));
    };
    for(int i=0;i<18;++i)
    for(int j=0;j<18;++j)
    {
        const float u=i/18.f,v=j/18.f,h=1.f/18;
        V a=point(u,v),b=point(u+h,v),c=point(u+h,v+h),d=point(u,v+h);
        m.Quad(a,b,c,d,i>15?Red:(j>14?Copper:Petrol));
        if(j==0 || j==16 || j==8) m.Tube(a,b,.012f,.012f,Brass,0,6);
        if(j==17) m.Tube(d,c,.017f,.017f,Gold,0,6);
        if(i%6==2 || i==17) m.Tube(b,c,.009f,.009f,Gold,0,5);
    }
    const V end=point(1,.5f);
    m.Ball(end,V(.081f,.045f,.038f),hand>0?0x5de6c6:0xff5441,3,12,6);
    m.Tube(point(.74f,.6f),V(-.3f,hand*.45f,.41f),.014f,.019f,Gold);
    m.Tube(point(.74f,.6f),V(.36f,hand*.3f,-.52f),.015f,.019f,Grate);
    // External ballast bottles, check valves and return pipe.
    const V tank(-.81f,.59f*hand,-.17f);
    const Section pressure[]={
        {0,0,Brass},{0,.086f,Grate},{.052f,.144f,Gold},{.076f,.153f,Hull},{.24f,.153f,Copper},
        {.31f,.158f,Red},{.71f,.158f,Gold},{.74f,.163f,Grate},{1.12f,.133f,Brass},{1.21f,0,Ink}
    };
    Lathe(m,tank,pressure,20);
    m.Ring(tank,Axis(),.065f,.01f,Gold);
    m.Path({tank,tank+V(-.14f,0,0),V(-1.06f,.43f*hand,-.22f),V(-.82f,.29f*hand,-.26f)},.023f,Copper);
    for(int j=0;j<5;++j)
    {
        const V a(.72f-.196f*j,hand*.638f,.135f);
        m.Tube(a-V(0,.032f*hand,0),a,.087f,.08f,Gold,0,14);
        m.Ball(a,{.064f,.022f,.064f},Lamp,.58f,12,6);
    }
}

void Cabin(Mesh& m)
{
    V p(.22f,0,.408f);
    m.Ball(p,{.61f,.426f,.474f},Glass,0,32,18);
    m.Ring(p+V(0,0,.119f),{0,0,1},.456f,.026f,Brass);
    for(int i=0;i<14;++i)
    {
        float a=i*Pi/7;
        for(int j=0;j<8;++j)
        {
            auto at=[&](float u,float theta){
                return p+V(.623f*std::cos(u)*std::cos(theta),.45f*std::cos(u)*std::sin(theta),.48f*std::sin(u));
            };
            const float b=i%2?.38f:.3f,u=.24f+.105f*j,v=u+.105f;
            V from=at(u,a),to=at(v,a);
            m.Quad(from,to,at(v,a+b),at(u,a+b),i%3==1?0xb97a32:Lamp,i%3==1?.35f:1.24f);
            m.Tube(from,to,.013f,.013f,Brass,0,6);
        }
    }
    m.Ball(p+V(0,0,.406f),{.358f,.288f,.121f},Petrol,0,24,9);
    const V vent(-.31f,-.183f,.786f);
    m.Tube(vent-V(0,0,.29f),vent,.056f,.046f,Gold);
    m.Path({vent,vent+V(0,0,.21f),vent+V(.08f,0,.29f),vent+V(.24f,0,.29f)},.034f,Copper);
    m.Tube(vent+V(.19f,0,.29f),vent+V(.29f,0,.29f),.056f,.063f,Steel);
    m.Ball(vent+V(.29f,0,.29f),{.02f,.05f,.05f},Red,4);
    m.Tube({.67f,0,.66f},{.65f,0,1.32f},.016f,.008f,Gold);
    m.Ball({.65f,0,1.32f},{.025f,.025f,.025f},Lamp,4);
    for(float side:{-1.f,1.f})
        m.Path({{.65f,0,1.31f},{.34f,side*.18f,.95f},{-.31f,side*.36f,.56f},{-.91f,side*.27f,.39f}},.006f,Nickel,0,5);
}
}

void BuildSub(Mesh& m)
{
    using namespace Sculpture;
    const Section shape[]={
        {-1.31f,0,Ink},{-1.29f,.244f,Copper},{-1.13f,.325f,Petrol},{-.94f,.38f,Brass},
        {-.91f,.394f,Petrol},{-.75f,.49f,Gold},{-.72f,.505f,Hull},{-.43f,.589f,Petrol},
        {-.24f,.631f,Brass},{-.214f,.64f,Petrol},{.31f,.657f,Gold},{.35f,.657f,Hull},
        {.72f,.62f,Brass},{.74f,.619f,Copper},{.86f,.604f,Red},{1.05f,.57f,Gold},
        {1.08f,.563f,Glass},{1.31f,.46f,Glass},{1.47f,.32f,Glass},{1.54f,.23f,Gold},{1.58f,0,Steel}
    };
    Lathe(m,{},shape,64);
    for(int i=0;i<12;++i)
    {
        const V at=Radial(2*Pi*i/12);
        m.Path({at*.257f-Axis()*1.3f,at*.404f-Axis()*.91f,at*.52f-Axis()*.72f,
            at*.605f-Axis()*.43f,at*.651f-Axis()*.2f},.012f,Gold);
        for(float x:{-.919f,-.725f,-.219f,.33f})
            m.Ball(Axis()*x+at*(x<-.9f?.404f:(x<-.7f?.524f:.656f)),V(.018f,.018f,.018f),Brass,0,6,4);
    }
    Screw(m);
    Cabin(m);
    for(float side:{-1.f,1.f})
    {
        Fin(m,side);
        const V lens(1.13f,.444f*side,-.176f);
        m.Tube(lens-Axis()*.27f,lens+Axis()*.2f,.136f,.11f,Gold);
        m.Ball(lens+Axis()*.21f,{.05f,.085f,.085f},Lamp,6);
        m.Path({{-.91f,.29f*side,-.32f},{-.71f,.36f*side,-.75f},{.81f,.36f*side,-.75f},
                {1.04f,.29f*side,-.4f}},.035f,Steel);
        m.Path({{-.9f,.27f*side,-.71f},{-.77f,.36f*side,-.81f},{.94f,.36f*side,-.81f},
                {1.21f,.28f*side,-.68f}},.031f,Brass);
    }
}
}
