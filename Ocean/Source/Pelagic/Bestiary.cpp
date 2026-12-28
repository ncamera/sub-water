#include "Bestiary.h"
#if defined(PELAGIC_TEST)
#include <stdexcept>
#endif

namespace Sea
{
namespace Fauna
{
constexpr Color Pearl=0xabfff1, Iris=0x8783ff, Abyss=0x0a183b, Honey=0xffbe56;
const V Z(0,0,1);

Color Tint(Color a,Color b,float t)
{
    t=std::clamp(t,0.f,1.f);
    Color rgb=0;
    for(int i : {0,8,16})
        rgb|=Color((1-t)*float((a>>i)&255)+t*float((b>>i)&255)+.5f)<<i;
    return rgb;
}

// Share samples across each patch and accumulate smooth normals on the curved skin.
template<class Surface>
void Patch(Mesh& m,int rows,int cols,Surface sample)
{
    const int first=int(m.vertices.size()), stride=cols+1;
    for(int i=0;i<=rows;++i)
        for(int j=0;j<=cols;++j)
        {
            const Vertex v=sample(float(i)/rows,float(j)/cols);
            const int k=m.Add(v.p,{},v.rgb,v.glow);
            if(!i || !j) continue;
            const int a=k-stride-1,b=k-1,c=k-stride;
            // Gill plates, lips and streamers taper to a shared point.
            // At those tips the last cell is a triangle instead of a quad.
            const V diagonal=v.p-m.vertices[a].p;
            const V ab=m.vertices[b].p-m.vertices[a].p;
            const V ac=m.vertices[c].p-m.vertices[a].p;
            const V left=Cross(ab,diagonal), right=Cross(diagonal,ac);
            if(Dot(left,left)>1.e-18f) m.Face(a,b,k);
            if(Dot(right,right)>1.e-18f) m.Face(a,k,c);
            const V n=Unit(left+right);
            for(int index : {a,b,c,k}) m.vertices[index].n=m.vertices[index].n+n;
        }
    for(size_t k=first;k<m.vertices.size();++k) m.vertices[k].n=Unit(m.vertices[k].n);
}

// Parallel transport keeps the fine spines and tendrils continuous through bends.
template<class Curve>
void Strand(Mesh& m,int count,Curve point,float r0,float r1,Color col,float glow)
{
    V along=Unit(point(1.f/count)-point(0.f)), u=Across(along);
    Patch(m,count,5,[&](float t,float s)
    {
        if(s==0)
        {
            along=Unit(point(std::min(1.f,t+1.f/count))-point(std::max(0.f,t-1.f/count)));
            u=Unit(u-along*Dot(u,along));
        }
        const V d=u*std::cos(s*2*Pi)+Cross(u,along)*std::sin(s*2*Pi);
        return Vertex{point(t)+d*(r0+(r1-r0)*t),{},col,glow};
    });
}

void Eye(Mesh& m,V eye,V direction,float r)
{
    m.Ball(eye,V(1,1,1)*r,Abyss,.16f,16,10);
    m.Ring(eye+direction*(.81f*r),direction,.54f*r,.105f*r,Honey,2.3f,20);
    m.Ball(eye+direction*(.97f*r)+Z*(.25f*r),V(1,1,1)*(.15f*r),Pearl,3.6f,8,5);
}

// A narrow caudal peduncle, arched thorax and a blunt, rounded brow.
// Angle zero runs down each flank from the hinge of the jaw.
V Skin(float hand,float y,float angle,float lift=0)
{
    const float u=std::clamp((y+5.6f)/9.f,0.f,1.f);
    const float neck=u*u*(3-2*u);
    const float cap=std::max(0.f,(y-3.4f)/3.75f);
    const float r=(.22f+1.42f*neck)*std::sqrt(std::max(.0001f,1-cap*cap))+lift;
    const float h=.44f-.031f*(y-1.4f)*(y-1.4f)+.62f*std::max(0.f,-y-3.8f);
    return V(hand*r*.91f*std::cos(angle),y,h+r*std::sin(angle));
}

void Leviathan(Mesh& m,float hand)
{
    Patch(m,134,84,[&](float t,float s)
    {
        const float y=-5.8f+12.95f*std::sin(t*Pi*.5f), a=Pi*(s-.5f);
        const float streak=std::sin(22*a-1.7f*y+1.4f*std::sin(y));
        const Color back=Tint(0x090e31,0x175580,.28f+.34f*streak+.32f*std::cos(a*3.f));
        const Color throat=Tint(0x151e41,0x568ab1,.45f-.36f*std::sin(36*a+.7f*y));
        const Color c=Tint(throat,back,(a+.78f)*3.f);
        return Vertex{Skin(hand,y,a),{},c,.24f};
    });

    // Luminous arching gill plates. Each has a dark recess and a bright leading lip.
    for(int i=0;i<15;++i)
    {
        const float y=3.11f-.465f*i;
        auto rib=[=](float t,float offset)
        {
            const float a=-1.54f+t*(2.25f+.28f*std::sin(i*.47f));
            return Skin(hand,y+offset-(.42f+.35f*std::cos(i*.3f))*std::sin(Pi*t),a,.025f);
        };
        Patch(m,23,3,[&](float t,float s)
        {
            return Vertex{rib(t,-.16f*s*std::sin(Pi*t)),{},Tint(0x2774a3,0x060c27,s),.21f};
        });
        Strand(m,23,[&](float t){return rib(t,0);},.034f,.012f,0x54bdcc,.8f);
        Strand(m,16,[&](float t)
        {
            const float u=.27f+.53f*t+.08f*std::sin(i*.64f);
            return rib(u,-.105f*std::sin(u*Pi));
        },.019f,.009f,0x54ffec,1.91f-.055f*i);
        for(int k=0;k<4;++k)
        {
            const float size=(k==0?.094f:.044f)*(1-.025f*i);
            const V p=rib(1,0)+Z*.02f;
            m.Ball(Skin(hand,p.y-.065f*k,.71f+.28f*std::sin(i*.47f)+.158f*k,.027f),
                   V(.83f,1.4f,1)*size,k==0?Honey:Pearl,2.4f,7,4);
        }
    }

    // A bank of tilted baleen blades sweeps under the chin, with staggered
    // luminous tips and fine secondary ridges across each blade.
    for(int j=0;j<22;++j)
    {
        const float u=j/22.f, root=3.15f+3.61f*u;
        const float lip=-.36f-.28f*u+.082f*std::sin(14*u+hand);
        auto blade=[=](float t,float s)
        {
            const float y=root-(.48f+.23f*std::sin(8*u))*std::sin(t*Pi*.71f)+s*.107f;
            const float a=lip-(1.52f+lip)*t;
            return Skin(hand,y,a,.033f+.042f*std::sin(Pi*t)*s);
        };
        Patch(m,17,4,[&](float t,float s)
        {
            const Color tint=Tint(0x111632,0x4282aa,s*.8f+t*.15f);
            return Vertex{blade(t,s),{},tint,.31f};
        });
        Strand(m,17,[&](float t){return blade(t,1);},.016f,.009f,0x65b9c8,.69f);
        Strand(m,10,[&](float t){return blade(t*(.22f+.13f*std::cos(18*u)),.26f);},
               .018f,.006f,j%4?0x4699b7:0x85f7f1,j%4?.48f:1.37f);
    }

    // Dark recessed sockets curve into the lateral line. Broad lids cover
    // the iris, leaving a sliver of gold above the small light organ.
    const float eyeY=4.53f+.19f*hand;
    auto socket=[=](float t,float s)
    {
        return Skin(hand,eyeY+1.76f*(t-.5f),-.044f+.067f*t+.147f*s*std::sin(t*Pi),.048f);
    };
    Patch(m,28,8,[&](float t,float s)
    {
        return Vertex{socket(t,2*s-1),{},Tint(0x030a20,0x18244f,std::abs(2*s-1)),.08f};
    });
    Strand(m,28,[&](float t){return socket(t,1);},.053f,.014f,0x253264,.41f);
    Strand(m,18,[&](float t){return socket(.43f+.26f*t,.23f*std::sin(Pi*t));},
           .012f,.024f,0xff9741,1.86f);
    m.Ball(socket(.6f,0),{.071f,.088f,.061f},0xffd987,2.21f,10,6);

    // The crown's contour lines rise and split over the forehead like
    // the ribs of a shell. Intermittent pores mark the reflective folds.
    for(int j=0;j<8;++j)
    {
        auto crown=[=](float t)
        {
            const float a=.12f+j*.145f+.21f*std::sin(Pi*t)+.07f*std::sin(j*.7f+hand+9*t);
            return Skin(hand,3.02f-.28f*j+(4.03f+.24f*j)*t,a,.033f);
        };
        Strand(m,34,crown,.033f,.012f,j%3?0x454998:0x4896ad,j%3?.37f:.93f);
        for(int k=0;k<10;++k)
        {
            const float t=.15f+.077f*k+.029f*std::sin(4.f*k+j*2.1f+hand);
            const float size=.024f+.038f*std::pow(.5f+.5f*std::cos(12*t+2*j),3.f);
            m.Ball(crown(t),V(1,1.72f,.83f)*size,j%3?0x78c3fb:Pearl,j%3?1.13f:2.11f,6,4);
        }
    }
    // Long, pleated pectoral sails. The near and far foils sweep up on
    // different arcs so their tips remain distinct in profile.
    auto sail=[=](float u,float v)
    {
        const float arch=std::sin(Pi*u), curl=std::sin(7*Pi*v);
        const float x=1.02f+3.61f*u-.44f*v*arch-.57f*v*(1-u);
        const float y=2.53f-5.25f*u*u-(3.6f-3.55f*u+2.8f*arch)*v+.55f*hand*u;
        const float z=.04f+u*(1.88f+.5f*hand)+.48f*arch-(.41f+.65f*u)*v*(1-u)+.12f*curl*arch;
        return V(hand*x,y,z);
    };
    Patch(m,34,56,[&](float u,float v)
    {
        const Color base=Tint(0x1a2f67,0x8169c9,v*.92f+.22f*std::sin(14*Pi*v));
        return Vertex{sail(u,v),{},Tint(base,0x3ae5e2,.77f*u*u+.63f*std::exp(-11*v)),.4f};
    });
    for(int j=0;j<=7;++j)
    {
        const float v=j/7.f;
        Strand(m,32,[&](float u){return sail(u,v);},j==0?.091f:.034f,.013f,
               j==0?Pearl:0x60c6fb,j==0?1.74f:.88f);
        auto filament=[=](float t)
        {
            const float u=.36f+.087f*j;
            return sail(u,1)+V(hand*(.24f*t+.17f*std::sin(t*Pi)),-t*(2.35f+.38f*std::sin(j*1.7f)),
                               .35f*std::sin(t*Pi*2)*t-.6f*t);
        };
        Strand(m,21,filament,.037f,.009f,j%2?Iris:Pearl,1.45f);
        m.Ball(filament(1),{.047f,.106f,.052f},Pearl,2.5f,7,4);
        for(int k=0;k<7;++k)
            m.Ball(sail(.24f+.096f*k+.025f*std::cos(2.f*j),v),{.042f,.059f,.048f},
                   (k+j)%4?Pearl:Honey,2.55f,6,4);
    }

    // Crescent fluke and the small ventral fins.
    for(bool tail : {false,true})
    {
        auto fin=[=](float u,float v)
        {
            const float arch=std::sin(Pi*u);
            if(tail)
                return V(hand*2.65f*u,-5.28f-2.43f*u*u-v*(.05f+1.03f*(1-u)+.48f*arch),
                         -.08f+.66f*u-.32f*arch+.18f*v);
            return V(hand*(.64f+1.51f*u),2.4f-3.54f*u-v*(1.33f*(1-u)+.5f*arch),
                     -.65f-1.27f*u-.53f*arch+.19f*v);
        };
        Patch(m,24,16,[&](float u,float v)
        {
            return Vertex{fin(u,v),{},Tint(0x21418c,0x64e7e5,.64f*u+.21f*std::cos(8*Pi*v)),.46f};
        });
        for(int j=0;j<=4;++j)
            Strand(m,24,[&](float t){return fin(t,j*.25f);},j?.029f:.055f,.012f,j?Iris:Pearl,1.3f);
    }
}

struct Animal
{
    V center;
    float scale;
};
const Animal Jellies[]={
    {{51.25f,15.7f,11.4f},1.36f},{{53.16f,11.65f,8.46f},1.f},
    {{53.28f,19.34f,9.07f},.94f},{{50.53f,12.29f,11.75f},.55f},
    {{50.75f,19.43f,6.56f},.56f}
};
const Animal Shoal[]={
    {{41.55f,-9.48f,4.8f},1.f},{{43.64f,-12.45f,5.74f},.76f},
    {{42.67f,-6.55f,4.12f},.8f},{{41.45f,-11.44f,3.18f},.65f},
    {{43.9f,-9.51f,3.55f},.57f},{{42.34f,-7.72f,6.17f},.54f},
    {{41.23f,-6.54f,3.04f},.4f},{{44.17f,-8.46f,5.4f},.48f}
};

V Polar(float a) { return V(std::cos(a),std::sin(a),0); }

void CombJelly(Mesh& m,Animal jelly)
{
    const V p=jelly.center;
    const float r=jelly.scale;
    auto bell=[=](float t,float s)
    {
        const float a=s*(2*Pi)+.38f*t;
        const float theta=.02f+2.19f*t;
        const float scallop=std::cos(8*s*2*Pi);
        return p+r*(Polar(a)*(std::sin(theta)*(.91f+.079f*scallop))
                 +Z*(1.39f*std::cos(theta)-.132f*scallop*t*t*t));
    };
    Patch(m,32,80,[&](float t,float s)
    {
        const Color c=Tint(0x242665,0x6243b1,.45f+.43f*std::cos(16*s*Pi));
        return Vertex{bell(t,s),{},Tint(c,0x7bdfff,std::pow(1-t,3.f)+.41f*t*t),.56f};
    });
    m.Ball(p+Z*(1.39f*r),V(.088f,.088f,.062f)*r,Pearl,2.7f,10,5);
    m.Ball(p-Z*(.49f*r),V(.72f,.72f,.54f)*r,0xf095db,1.47f,24,12);
    Strand(m,96,[&](float t){return bell(1,t);},.045f*r,.045f*r,Pearl,2.15f);
    for(int j=0;j<8;++j)
    {
        const float v=j/8.f;
        Strand(m,27,[&](float t){return bell(t,v);},.026f*r,.025f*r,Iris,1.4f);
        for(int i=0;i<15;++i)
        {
            const float t=.15f+.053f*i;
            const Color c=Tint(0x66fff3,0xff81d1,.5f+.5f*std::cos(t*9+j));
            const float w=.016f*std::sin(Pi*t);
            m.Tube(bell(t,v-w),bell(t,v+w),.022f*r,.022f*r,c,2.35f,5);
        }
        auto veil=[=](float t,float s)
        {
            const float a=2*Pi*v+.38f+1.85f*t+.19f*std::sin(12*t);
            const float w=.24f*(1-t)*s;
            const float length=2.52f+.41f*std::cos(j*3.f);
            return p+r*(Polar(a)*(.75f-.45f*t+.16f*std::sin(10*t)+w*std::cos(17*t))
                   +Polar(a+Pi*.5f)*(w*std::sin(17*t))+Z*(-.83f-length*t));
        };
        Patch(m,32,4,[&](float t,float s)
        {
            return Vertex{veil(t,s*2-1),{},Tint(0x412184,0xed80cd,s),.73f};
        });
        Strand(m,32,[&](float t){return veil(t,1);},.03f*r,.007f*r,0xff89d6,1.39f);
        Strand(m,36,[&](float t)
        {
            const float a=v*2*Pi+2*t;
            return p+r*(Polar(a)*(.32f+.21f*std::sin(14*t))+Z*(-.83f-(3.2f+.7f*std::cos(j*2.f))*t));
        },.022f*r,.007f*r,Pearl,1.78f);
    }
}

void Cuttle(Mesh& m,Animal squid)
{
    const V p=squid.center;
    const float r=squid.scale;
    auto mantle=[=](float t,float a)
    {
        const float w=.48f*std::sin(.02f+2.67f*t);
        return p+r*V(w*std::cos(a),-1.06f+1.34f*t,w*.83f*std::sin(a)+.19f*(1-t)*(1-t));
    };
    Patch(m,40,24,[&](float t,float s)
    {
        const float a=s*2*Pi;
        const float bar=std::cos(52*t+2.4f*std::sin(a));
        const Color c=Tint(0x912036,0xff652d,.86f+bar*.77f);
        return Vertex{mantle(t,a),{},Tint(c,Honey,bar*3-2.51f),.95f};
    });
    m.Ball(p+V(0,-1.06f,.19f)*r,V(.032f,.03f,.028f)*r,Honey,1.9f,6,4);
    m.Ball(p+V(0,.42f,0)*r,V(.35f,.35f,.31f)*r,0xec5731,.81f,16,10);
    for(float hand : {-1.f,1.f})
    {
        auto fringe=[=](float t,float s)
        {
            const float w=s*std::sin(Pi*t);
            return mantle(t,hand>0?0:Pi)+r*V(hand*.28f*w,-.11f*w,.12f*w*std::sin(17*t));
        };
        Patch(m,30,4,[&](float t,float s)
        {
            return Vertex{fringe(t,s),{},Tint(0xc32c46,0xff9c3a,s),.89f};
        });
        Strand(m,30,[&](float t){return fringe(t,1);},.027f*r,.016f*r,Honey,2.35f);
        Eye(m,p+r*V(.29f*hand,.47f,.058f),Unit(V(hand,.52f,.1f)),.147f*r);
        for(int j=0;j<5;++j)
        {
            auto arm=[=](float t)
            {
                const float a=.7f*j;
                return p+r*V(hand*(.11f+.094f*std::sin(6*t+a)+.19f*t*t),
                    .56f+t*(j==0?.91f:.58f)+.1f*std::sin(5*t),
                    .19f*std::cos(a)+.16f*t*std::sin(7*t+a)-.21f*t);
            };
            Strand(m,14,arm,.071f*r,.012f*r,j%2?0xfa4332:0xff903f,1.11f);
            if(j==0) m.Ball(arm(1),V(.042f,.09f,.042f)*r,Honey,2.4f,6,4);
        }
    }
}
}

void BuildChoir(Mesh& m)
{
    for(float hand : {-1.f,1.f}) Fauna::Leviathan(m,hand);
    m.Ball({0,-5.79f,.061f},{.204f,.32f,.228f},0x387bac,.3f);
    m.Ball({0,7.14f,-.58f},{.068f,.042f,.068f},0x5bb3d1,.37f);
}

void BuildDrifters(Mesh& m)
{
    using namespace Fauna;
    // Signed species, integral individual phase, fractional distance down
    // the trailing tissues. Keep enough precision for half-float mesh UVs.
    int phase=0;
    for(const Animal& jelly : Jellies)
    {
        const size_t first=m.vertices.size();
        CombJelly(m,jelly);
        ++phase;
        for(size_t i=first;i<m.vertices.size();++i)
        {
            Vertex& v=m.vertices[i];
            v.motion=phase+.18f*std::max(0.f,(jelly.center.z-v.p.z)/jelly.scale-.82f);
        }
    }
    phase=0;
    for(const Animal& squid : Shoal)
    {
        const size_t first=m.vertices.size();
        Cuttle(m,squid);
        ++phase;
        for(size_t i=first;i<m.vertices.size();++i)
        {
            Vertex& v=m.vertices[i];
            v.motion=-phase-.84f*std::max(0.f,(v.p.y-squid.center.y)/squid.scale-.6f);
        }
    }
}

V ResolveFauna(V p,float radius,V hero)
{
    using namespace Fauna;
    auto capsule=[&](V a,V b,float width)
    {
        const V axis=b-a;
        const V q=a+axis*std::clamp(Dot(p-a,axis)/Dot(axis,axis),0.f,1.f);
        const V d=p-q;
        const float reach=radius+width;
        if(Dot(d,d)<reach*reach)
            p=q+(Dot(d,d)<1.e-12f?V(1,0,0):Unit(d))*reach;
    };
    // Swept clearances include the full fin strokes and drifting filaments.
    if(Dot(p-hero,p-hero)<(11+radius)*(11+radius))
    {
        capsule(hero+V(0,-4,0),hero+V(0,5.55f,.26f),2.07f);
        capsule(hero+V(-2.55f,-6.8f,.2f),hero+V(2.55f,-6.8f,.2f),1.89f);
        for(float hand : {-1.f,1.f})
        {
            capsule(hero+V(1.55f*hand,1.8f,.41f),hero+V(4.02f*hand,-2.6f,1.91f),1.91f);
            capsule(hero+V(1.94f*hand,-1.84f,.15f),hero+V(3.72f*hand,-5.85f,1.f),2.24f);
            capsule(hero+V(3.9f*hand,-.09f,1.49f+.45f*hand),hero+V(4.72f*hand,-5.48f,.97f+.39f*hand),1.84f);
            capsule(hero+V(.84f*hand,1.81f,-.72f),hero+V(2.05f*hand,-1.14f,-1.9f),.79f);
        }
    }
    for(const Animal& j : Jellies)
        capsule(j.center-Z*(4.19f*j.scale),j.center+Z*(.59f*j.scale),1.03f*j.scale+.58f);
    for(const Animal& s : Shoal)
        capsule(s.center+V(0,-.78f,.12f)*s.scale,s.center+V(0,1.08f,-.08f)*s.scale,.76f*s.scale+.48f);
    return p;
}

#if defined(PELAGIC_TEST)
void CheckAnimals()
{
    auto smooth=[](float a,float b,float x)
    {
        const float u=std::clamp((x-a)/(b-a),0.f,1.f);
        return u*u*(3-2*u);
    };
    // Match the maximum absolute displacements in Fauna.ush. Test all eight
    // sign combinations even when the wave phases cannot coincide in practice.
    for(bool hero : {true,false})
    {
        Mesh m;
        if(hero) BuildChoir(m);
        else BuildDrifters(m);
        for(const Vertex& vertex : m.vertices)
        {
            const V p=vertex.p;
            const float motion=std::abs(vertex.motion);
            const float tip=motion-std::floor(motion);
            V d, low, high;
            if(hero)
            {
                const float fluke=smooth(3,7.2f,-p.y);
                const float foil=smooth(1.44f,4.8f,std::abs(p.x))*(1-smooth(5,7.2f,-p.y));
                d={.24f*fluke+.08f*foil,.14f*foil,.67f*fluke+.95f*foil+.11f};
                low={-5,-8,-2.6f};
                high={5,8,3.5f};
            }
            else if(vertex.motion>0)
            {
                d={.16f+.41f*tip,.14f+.34f*tip,.42f};
                low={49,10,3};
                high={55,21,14};
            }
            else
            {
                d={.11f+.17f*tip,.35f,.159f+.15f*tip};
                low={40,-14,2};
                high={45,-5,7};
            }
            for(int k=0;k<8;++k)
            {
                const V q=p+V(k&1?d.x:-d.x,k&2?d.y:-d.y,k&4?d.z:-d.z);
                if(q.x<low.x || q.y<low.y || q.z<low.z ||
                   q.x>high.x || q.y>high.y || q.z>high.z)
                    throw std::runtime_error("Animated fauna outside reserved swimming space");
                if(!(Length(ResolveFauna(q,0,{})-q)>1.e-5f))
                    throw std::runtime_error("Animated fauna outside collision envelope");
            }
        }
    }
}
#endif
}
