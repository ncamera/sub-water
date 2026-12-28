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

void Thruster(Mesh& m, float hand)
{
    const V origin(-1.28f, .94f*hand, -.12f);
    // Deep annular housing with a recessed luminous throat.
    const Section housing[] = {
        {-.02f,.222f,0x74DFE0,1.35f}, {-.029f,.245f,Ink}, {-.029f,.275f,Steel},
        {-.01f,.31f,Rust}, {.048f,.345f,Honey}, {.24f,.331f,Ink},
        {.265f,.331f,Honey}, {.62f,.31f,Steel}, {.67f,.30f,Ink},
        {.695f,.286f,Egg}, {.77f,.247f,Steel}, {.79f,.19f,Steel},
        {.19f,.19f,Ice,1.3f}, {.15f,.19f,Glass}, {-.02f,.222f,Ink}
    };
    Lathe(m,origin,housing,40);
    const Section shaft[] = {
        {-.02f,0,0x1ADFEC,3}, {-.02f,.03f,Nickel}, {.005f,.055f,Ink},
        {.16f,.075f,0x137894,.7f}, {.165f,.197f,Ink}
    };
    Lathe(m,origin,shaft,16);
    for (int i=0; i<8; ++i)
    {
        const float a = 2*Pi*i/8;
        const V root = origin + V(.025f,0,0);
        const V tip = origin + V(.087f,0,0);
        m.Quad(root+Radial(a)*.05f, tip+Radial(a+.30f*hand)*.197f,
               tip+Radial(a+.69f*hand)*.197f, root+Radial(a+.51f*hand)*.05f, Steel);
        for(int j=1;j<=4;++j) m.vertices[m.vertices.size()-j].motion=-1;
        const V nut = origin + Radial(a)*.261f;
        m.Tube(nut-V(.038f,0,0),nut-V(.026f,0,0),.009f,.009f,Nickel,0,5);
    }
    // Engine mount, armored wire, forward searchlight and port/starboard marker.
    m.Tube({-.7f,.44f*hand,0},origin+V(.49f,0,0),.20f,.17f,Ink);
    m.Path({{-.94f,.43f*hand,.29f},{-.91f,.69f*hand,.30f},{-.84f,.91f*hand,.22f}},.039f,Steel);
    m.Tube({.50f,.48f*hand,-.21f},{.57f,.82f*hand,-.21f},.09f,.08f,Steel);
    const V lamp(.57f,.82f*hand,-.21f);
    m.Tube(lamp-V(.12f,0,0),lamp+V(.18f,0,0),.078f,.135f,Ink);
    m.Ring(lamp+V(.18f,0,0),Axis(),.127f,.018f,Honey,0,16,5);
    m.Ball(lamp+V(.185f,0,0),{.035f,.109f,.109f},0xFFE6A4,5,12,6);
    m.Ball(origin+V(.21f,.212f*hand,.253f),{.06f,.039f,.039f},hand>0?Ice:0xFF5142,4,8,4);
}

// Port and starboard saddle tanks sit above the waterjets. The two guards
// carry a pair of lifting eyes and hide the transition into the pressure hull.
void Saddle(Mesh& m,float hand)
{
    const V tank(-.59f,.686f*hand,.22f);
    const Section sections[]={
        {-.62f,0,Steel},{-.61f,.106f,Ink},{-.586f,.145f,Rust},
        {-.547f,.182f,Honey},{-.49f,.213f,Honey},{-.41f,.226f,Honey},
        {-.25f,.229f,Ink},{-.217f,.231f,Honey},{.46f,.235f,Egg},
        {.56f,.23f,Honey},{.89f,.192f,Honey},{1.03f,.136f,Steel},
        {1.09f,.075f,Ink},{1.10f,0,Ink}
    };
    Lathe(m,tank,sections,32);
    const V aft=tank-Axis()*.611f;
    m.Ring(aft,Axis(),.115f,.014f,Nickel,0,24);
    for(int i=-1;i<=1;++i)
    {
        const V mid=aft+V(-.009f,0,.049f*i);
        const V edge(0,i ? .064f : .079f,0);
        m.Tube(mid-edge,mid+edge,.016f,.016f,Ink,0,8);
    }
    for(float x : {-.236f,.427f})
    {
        m.Ring(tank+Axis()*x,Axis(),.23f,.017f,Steel,0,32);
        m.Ring(tank+V(x,0,.262f),Axis(),.049f,.014f,Nickel,0,16);
        m.Tube(tank+V(x,-.18f*hand,0),tank+V(x,-.37f*hand,0),.123f,.146f,Ink,0,10);
    }
    // Rubber bumper sweeps around the outboard nozzle. Warm work lights
    // are shielded behind the crossbar, clear of the navigation markers.
    std::vector<V> bumper;
    const V hub(-1.27f,.94f*hand,-.12f);
    for(int i=0;i<=18;++i)
    {
        const float a=1.16f-i*.151f;
        bumper.push_back(hub+V(.049f,.404f*hand*std::cos(a),.404f*std::sin(a)));
    }
    m.Path(bumper,.022f,Steel,0,8);
    for(int i : {0,6,12,18})
        m.Tube(bumper[i],hub+(bumper[i]-hub)*.78f,.025f,.022f,Nickel);
    const V mount(-1.15f,.48f*hand,-.28f);
    m.Tube(mount,hub+V(.13f,0,0),.092f,.061f,Steel);
    m.Tube(mount,mount+V(.25f,-.25f*hand,.13f),.092f,.13f,Steel);
    m.Ball(mount-V(.035f,0,0),{.04f,.068f,.052f},0xffbf51,2.1f);
}

void Rail(Mesh& m, float hand)
{
    const float lane = .408f*hand;
    m.Path({{-1.10f,lane,-.67f},{-.98f,lane,-.79f},{.92f,lane,-.79f},
            {1.11f,lane,-.71f},{1.22f,lane,-.57f}},.043f,Nickel);
    for (float x : {-.71f,.67f})
    {
        m.Tube({x*.88f,lane*.69f,-.41f},{x,lane,-.79f},.085f,.051f,Steel);
        m.Tube({x-.129f,lane,-.79f},{x+.129f,lane,-.79f},.057f,.057f,Ink);
    }
    // Dorsal grab rails and a stack of three flush-mounted cooling louvers.
    m.Path({{-.71f,lane,.36f},{-.62f,lane,.54f},{.36f,lane,.59f},
            {.44f,lane,.45f}},.025f,Egg);
    for(int j=0; j<3; ++j)
    {
        const float x = -.55f + j*.117f;
        m.Tube({x,.51f*hand,.30f},{x,.61f*hand,.075f},.025f,.025f,Ink);
    }
}
}

void BuildSub(Mesh& m)
{
    using namespace Sculpture;
    const Section hull[] = {
        {-1.50f,0,Steel}, {-1.50f,.29f,Ink}, {-1.492f,.343f,Rust},
        {-1.467f,.39f,Honey}, {-1.423f,.421f,Honey},
        {-1.31f,.469f,Ink}, {-1.265f,.473f,Honey}, {-.93f,.542f,Rust},
        {-.86f,.543f,Ink}, {-.81f,.565f,Egg}, {-.735f,.575f,Honey},
        {-.42f,.615f,Honey}, {.18f,.637f,Egg}, {.28f,.637f,Honey},
        {.58f,.617f,Ink}, {.66f,.611f,Nickel}, {.715f,.615f,Ink},
        {.774f,.598f,Glass,.17f}, {1.03f,.58f,Glass,.2f}, {1.26f,.517f,Glass,.18f},
        {1.46f,.413f,Glass,.15f}, {1.59f,.304f,Glass,.18f}, {1.68f,.15f,Glass,.21f},
        {1.71f,0,Glass}
    };
    Lathe(m,{},hull,64);
    // Dorsal service trunk and the reinforced rescue hoop on the stern.
    m.Ball({-.73f,0,.474f},{.637f,.244f,.194f},Honey,0,32,16);
    for(float x : {-1.09f,-1.015f,-.94f})
        m.Tube({x,-.126f,.62f},{x,.126f,.62f},.024f,.024f,Steel,0,10);
    std::vector<V> guard;
    for(int i=0;i<=24;++i)
        guard.push_back(V(-1.306f,0,.124f)+Radial(i*Pi/24)*.494f);
    m.Path(guard,.029f,Steel,0,8);
    for(float hand : {-1.f,1.f})
    {
        m.Tube({-1.304f,.494f*hand,.124f},{-1.14f,.41f*hand,.01f},.036f,.051f,Steel);
        m.Tube({-1.31f,.26f*hand,.54f},{-1.08f,.26f*hand,.357f},.028f,.043f,Nickel);
    }
    for (float side : {-1.f,1.f})
    {
        Saddle(m,side);
        Thruster(m,side);
        Rail(m,side);
    }
    // Stern access hatch, with an enamel split-chevron survey insignia.
    m.Ring({-1.505f,0,0},Axis(),.286f,.035f,Nickel,0,32);
    m.Ring({-1.514f,0,0},Axis(),.205f,.012f,Ink,0,32);
    m.Ball({-1.51f,0,0},{.018f,.192f,.192f},Ink);
    for (float side : {-1.f,1.f})
    {
        m.Quad({-1.538f,0,.135f},{-1.538f,.139f*side,-.068f},
               {-1.538f,.087f*side,-.108f},{-1.538f,0,.028f},Egg,.32f);
    }
    m.Ball({-1.535f,0,-.085f},{.012f,.026f,.026f},Warm,4,8,4);
    for (int i=0; i<12; ++i)
    {
        const V pin = V(-1.535f,0,0) + Radial(2*Pi*i/12)*.284f;
        m.Tube(pin,pin-V(.012f,0,0),.016f,.016f,Ink,0,6);
    }
    // Dorsal hatch, sonar fin and whip antenna.
    m.Tube({.028f,0,.57f},{.028f,0,.725f},.258f,.246f,Ink,0,24);
    m.Tube({.028f,0,.718f},{.028f,0,.768f},.248f,.226f,Egg,0,24);
    m.Ball({.028f,0,.76f},{.207f,.207f,.071f},Honey,0,16,5);
    m.Tube({-.56f,0,.554f},{-.66f,0,.852f},.114f,.061f,Steel);
    m.Tube({-.66f,0,.848f},{-.66f,0,.903f},.094f,.086f,Ice,1.5f,16);
    m.Ball({-.66f,0,.902f},{.115f,.105f,.043f},Steel,0,16,8);
    m.Tube({-.64f,0,.857f},{-.86f,0,1.29f},.014f,.008f,Ink);
    m.Ball({-.86f,0,1.29f},{.025f,.025f,.028f},0xFF6E47,4,8,4);
    // Segmented window cage follows the hull's spherical bow.
    for (int i=0; i<4; ++i)
    {
        const V radial = Radial((i+.5f)*Pi*.5f);
        std::vector<V> brace;
        for (const auto& s : hull)
            if (s.x>.66f && s.x<=1.59f) brace.push_back(Axis()*s.x + radial*s.r);
        m.Path(brace,.022f,Steel,0,6);
    }
    m.Ring({1.59f,0,0},Axis(),.305f,.024f,Steel,0,24);
}

namespace Sculpture
{
// Wing coordinates run from the midline to each tip and leading to trailing edge.
// Both sides use the same surface for pigmented bands, pores and nerve tracery.
V Wing(float span, float chord, float side)
{
    const float s = std::abs(span);
    const float trunk = std::exp(-14*s*s);
    const float leading = 4.65f - 8.55f*s*s*s + .47f*std::sin(Pi*s);
    const float width = 6.7f*std::sqrt(std::max(0.f,1-s*s)) + 3.35f*trunk;
    const float arch = 2.95f*s*s*s - 1.24f*std::sin(Pi*s)*std::sin(Pi*s)
                     + .6f*std::sin(Pi*chord)*(1-s)
                     + .24f*std::sin(4*Pi*s)*chord;
    const float section = std::sqrt(std::max(0.f, 4*chord*(1-chord)));
    const float thickness = (1-s)*(.59f+.94f*trunk)*(1.30f-.76f*chord)*section;
    return {13.5f*span, leading - chord*width, arch + side*thickness};
}

V Skin(float span, float chord, float side, float lift)
{
    return Wing(span,chord,side) + V(0,0,lift*side);
}

void Membrane(Mesh& m, float side)
{
    // Closely spaced stations at the edges produce a fine double luminous piping.
    struct Band { float chord; Color back, belly; float glow; };
    const Band stations[] = {
        {0,0x73F5FF,0x73F5FF,2.1f},
        {.009f,0x3FBAE5,0x46C9D4,.65f},
        {.025f,0x235478,0x327DA2,.10f},
        {.044f,0x173357,0x3E719C,.1f},
        {.056f,0x439FD4,0x68DFEF,.96f},
        {.068f,0x203557,0x366184,.1f},
        {.11f,0x08204B,0x1C4E73,.13f},
        {.16f,0x0B1E45,0x173D6A,.16f},
        {.22f,0x172C61,0x1A426A,.19f},
        {.30f,0x1B315E,0x215B85,.2f},
        {.4f,0x132753,0x245672,.24f},
        {.50f,0x0F2148,0x294E79,.22f},
        {.62f,0x0E1C43,0x2B406E,.16f},
        {.71f,0x101F48,0x2B3B72,.15f},
        {.79f,0x192048,0x27335D,.1f},
        {.86f,0x302965,0x39356A,.19f},
        {.90f,0x544B94,0x6652A0,.29f},
        {.92f,0x19183B,0x251D42,.12f},
        {.96f,0x282556,0x483A6C,.11f},
        {.983f,0x5572B4,0x686CB2,.34f},
        {1,0x9AB8FF,0x9AB8FF,1.5f}
    };
    constexpr int across=48;
    constexpr int stride=sizeof(stations)/sizeof(stations[0]);
    for (int i=-across; i<=across; ++i)
    {
        const float u = std::sin(.5f*Pi*i/across);
        for (int j=0; j<stride; ++j)
        {
            const Band& band = stations[j];
            const float c = band.chord;
            const V p = Wing(u,c,side);
            const V tangent = Wing(std::min(.99999f,u+.002f),c,side) - Wing(std::max(-.99999f,u-.002f),c,side);
            const V depth = Wing(u,std::min(1.f,c+.002f),side) - Wing(u,std::max(0.f,c-.002f),side);
            const V n = std::abs(i)==across ? V(u,0,0) : Unit(Cross(depth,tangent))*side;
            const int k = m.Add(p,n,side>0 ? band.back : band.belly,band.glow);
            if(i==-across || j==0) continue;
            const int a=k-stride-1, b=k-stride, d=k-1;
            if(i!=1-across)
            {
                if(side>0) m.Face(a,b,d); else m.Face(a,d,b);
            }
            if(i!=across)
            {
                if(side>0) m.Face(b,k,d); else m.Face(b,d,k);
            }
        }
    }
}

// Wing ribs curve toward the tips as they cross the chord. Luminous pores occur in
// nested arcs with gaps between them, keeping the animal legible at a distance.
void Tracery(Mesh& m, float hand, float side)
{
    // The dorsal meridian is made of nested curves and a few brighter star nodes.
    if (side>0)
    {
        V previous;
        for (int i=0; i<=28; ++i)
        {
            const float t=i/28.f;
            const float s=.053f*std::sin(Pi*t)*(.25f+1.8f*(1-t));
            const V p=Skin(hand*s,.1f+.76f*t,side,.025f);
            if (i) m.Tube(previous,p,.039f,.039f,0x68CAEF,.98f,5);
            if (i%7==0 && (hand>0 || (i>0 && i<28)))
                m.Ball(p,{.11f,.16f,.074f},Ice,2.8f,8,4);
            previous=p;
        }
    }
    for (int row=0; row<14; ++row)
    {
        const float anchor=.075f + row*.059f;
        const float spanStep=(1-anchor)*.26f;
        auto pore = [=](float t,float offset)
        {
            const float s = anchor + spanStep*(t*t+.2f*std::sin(Pi*t)) + offset;
            return Skin(hand*s,.16f+.70f*t,side,.022f);
        };
        V lastLeft, lastRight;
        for (int j=0; j<=17; ++j)
        {
            const float t=j/17.f;
            const float halfWidth=.0009f+.0011f*std::sin(Pi*t);
            const V left=pore(t,-halfWidth), right=pore(t,halfWidth);
            if (j>0)
                m.Quad(lastLeft,lastRight,right,left,row%3==0?0x47D1E8:0x3A8ABD,row%3==0?.86f:.40f);
            lastLeft=left;
            lastRight=right;
        }
        for(int j=0; j<5; ++j)
        {
            const float t=.051f + j*.148f + .045f*std::sin(row*2.5f+j);
            if ((row+3*j)%7==0) continue;
            const float r=(j==0?.095f:.057f)*(1-.38f*anchor);
            m.Ball(pore(t,.008f),{r,r,.54f*r},j%3==0 ? 0x9CFFF0 : 0x79B0FF,2.6f,5,3);
        }
    }
}

void Streamer(Mesh& m,float hand)
{
    const bool central=hand==0;
    const float length=central?13.3f:9.7f;
    V previous, left, right;
    for (int i=0; i<=32; ++i)
    {
        const float t=i/32.f;
        const float x=hand*(.6f+1.7f*t+.61f*std::sin(2*Pi*t))+.4f*t*std::sin(3*Pi*t);
        V p(x,-3.7f-length*t,-.11f-.76f*t+.51f*std::sin(3*Pi*t+.52f*hand));
        const float width=(central?.43f:.25f)*(1-t)+.025f;
        const V edge=V(std::cos(5*t),0,std::sin(5*t))*width;
        if(i)
        {
            m.Quad(left,previous,p,p-edge,0x23407B,.33f);
            m.Quad(previous,right,p+edge,p,0x47679B,.38f);
            m.Tube(previous,p,.036f,.036f,central?Ice:0x749BFF,central?1.65f:.92f,5);
        }
        left=p-edge;
        right=p+edge;
        previous=p;
    }
    m.Ball(previous,{.065f,.18f,.065f},Ice,3.5f,8,4);
}

void FaceDetails(Mesh& m, float hand)
{
    // Small, gold-ringed eyes sit just outboard of the paired feeding lobes.
    const V eye = Skin(.165f*hand,.059f,-1,.024f);
    m.Ball(eye,{.44f,.41f,.36f},Ink,.22f,16,10);
    const V direction = Unit(V(.8f*hand,.92f,-.51f));
    m.Ring(eye+direction*.345f,direction,.178f,.042f,Warm,2.8f,16);
    m.Ball(eye+direction*.378f,{.13f,.13f,.13f},Ink,.2f);
    m.Ball(eye+direction*.485f+V(0,0,.046f),{.044f,.044f,.044f},Egg,3,8,4);
    // Curved paddles framing the mouth. Dark upper lip and pale inside curl.
    V previousLeft, previousMid, previousRight;
    for(int i=0; i<=20; ++i)
    {
        const float t=i/20.f;
        V mid(hand*(1.17f+.54f*std::sin(Pi*t)-.24f*t),
              3.52f+3.39f*t,-.11f-.52f*std::sin(Pi*t)+.23f*t);
        const float r=.59f*(1-t)+.066f;
        const V left=mid+V(-hand*r,0,-.55f*r);
        const V right=mid+V(hand*r,0,.52f*r);
        mid.z-=.22f*std::sin(Pi*t);
        if(i)
        {
            m.Quad(previousLeft,previousMid,mid,left,0x449BB7,.41f);
            m.Quad(previousMid,previousRight,right,mid,0x182E54,.23f);
            m.Tube(previousLeft,left,.046f,.046f,Ice,1.92f,5);
        }
        previousLeft=left;
        previousRight=right;
        previousMid=mid;
    }
    for(int row=0; row<5; ++row)
    {
        V previous;
        for(int j=0;j<=10;++j)
        {
            const float t=j/10.f;
            const V p=Skin(hand*(.019f+.106f*t),.15f+.049f*row+.047f*t*t,-1,.014f);
            if (j) m.Tube(previous,p,.042f,.042f,0x94D8FD,.91f,5);
            previous=p;
        }
    }
}
}

void BuildRay(Mesh& m)
{
    using namespace Sculpture;
    for (float side : {-1.f,1.f})
    {
        Membrane(m,side);
        for (float hand : {-1.f,1.f}) Tracery(m,hand,side);
        FaceDetails(m,side);
        Streamer(m,side);
    }
    Streamer(m,0);
}
}
