#include "Reef.h"
#include "ReefContact.h"

namespace Sea
{
namespace
{
float Smooth(float x)
{
    const float s=std::clamp(x,0.f,1.f);
    return s*s*(3-2*s);
}
}

float Bed(float x,float y)
{
    const float fault=std::abs(x-.56f*y-24.f+1.6f*std::sin(.26f*y)+.54f*std::cos(.63f*y));
    const float drop=Smooth((11.f-fault)*.2f);
    const float relief=.42f*std::sin(.33f*x+.17f*y)+.21f*std::cos(.44f*y-.4f*x)+.11f*std::sin(.95f*y+.27f*x);
    // A swept strip of sand feeds the inlet. Keep a continuous glide surface
    // here so a low approach does not bounce from facet to facet at boost.
    const float sand=Smooth((std::abs(y)-2.6f)*.46f);
    const float end=Smooth((x-14.5f)*.32f);
    const float bank=std::max({sand,end,Smooth((-x-3.f)*.3f)});
    return -6.3f+bank*(relief-20.f*drop);
}

namespace
{
const V Up(0,0,1);

struct TideRandom
{
    uint32_t seed;
    float Next(float low = 0.f, float high = 1.f)
    {
        seed = 1664525u * seed + 1013904223u;
        return low + (high-low) * (static_cast<float>(seed >> 8) / 16777216.f);
    }
};

V Bearing(float a) { return V(std::cos(a),std::sin(a),0); }

Color Blend(Color a, Color b, float amount)
{
    amount=std::clamp(amount,0.f,1.f);
    Color result=0;
    for(int shift : {0,8,16})
    {
        const float channel=float((a>>shift)&255);
        result|=Color(channel+(float((b>>shift)&255)-channel)*amount+.5f)<<shift;
    }
    return result;
}


// Stitch a corrugated axial profile, then calculate smooth normals.
template<typename Sample>
void Profile(Mesh& m,int sides,int rows,Sample sample)
{
    const int first=int(m.vertices.size());
    for(int j=0;j<rows;++j)
        for(int i=0;i<sides;++i)
            sample(i,j,2*Pi*i/sides);
    for(int j=0;j<rows;++j)
        for(int i=0;i<sides;++i)
        {
            const int a=first+j*sides+i,b=first+j*sides+(i+1)%sides;
            const V u=m.vertices[b].p-m.vertices[first+j*sides+(i+sides-1)%sides].p;
            const V v=m.vertices[j+1<rows ? a+sides : a].p-m.vertices[j>0 ? a-sides : a].p;
            m.vertices[a].n=Unit(Cross(u,v));
            if(j+1==rows) continue;
            m.Face(a,b,b+sides);
            m.Face(a,b+sides,a+sides);
        }
}

void Rift(Mesh& m)
{
    auto stretch=[](int i)
    {
        const float t=i/130.f;
        return i*.41f+t*t*t*t*t*57.f;
    };
    constexpr int Size=261;
    const int first=int(m.vertices.size());
    for(int i=0;i<Size;++i)
        for(int j=0;j<Size;++j)
        {
            const float x=stretch(i-130)+21, y=stretch(j-130), z=Bed(x,y);
            const V n=Unit(V(Bed(x-.1f,y)-Bed(x+.1f,y),Bed(x,y-.1f)-Bed(x,y+.1f),.2f));
            const float ripple=.085f*std::sin(5*y+1.7f*x+2*std::sin(.57f*x+.24f*y));
            const float pool=.68f+.18f*std::sin(.32f*y-.19f*x)+.13f*std::cos(.66f*x+.2f*y)+ripple;
            const int k=m.Add({x,y,z},n,Blend(0x101a29,0xe5dbb3,n.z*pool*Smooth((z+18)*.09f)));
            if(k>=first+Size && j)
            {
                m.Face(k-Size-1,k-1,k);
                m.Face(k-Size-1,k,k-Size);
            }
        }
}

// Jointed columns with long shear faces, stepped faults and sloping crowns.
// Independent bases and summits let buttresses project over open water.
void Basalt(Mesh& m,TideRandom& random,V foot,V crown,float width,float aspect,float angle)
{
    constexpr int Sides=12;
    const V axis=Bearing(angle),side=Cross(Up,axis);
    V outline[Sides];
    for(int i=0;i<Sides;++i)
    {
        const float a=(i+random.Next(-.18f,.18f))*2*Pi/Sides;
        const float x=std::cos(a),y=std::sin(a);
        outline[i]=(axis*x+side*(aspect*y))*(width*random.Next(.83f,1.1f));
    }
    const Color stone=Blend(0x0a282e,0x325144,random.Next());
    const Color cap=Blend(0x325e5e,0x97a86b,random.Next());
    const float cut=random.Next(.28f,.69f);
    const float levels[]={0,cut-.06f,cut,cut+.025f,.82f,.94f,1,1.002f};
    const float radius[]={1.15f,1,.84f,1,.93f,.87f,.73f,.14f};
    const float tilt=random.Next(-.28f,.28f);
    const int first=int(m.vertices.size());
    Profile(m,Sides,8,[&](int i,int j,float)
    {
        const float f=levels[j];
        const V d=outline[i]*radius[j]*random.Next(.89f,1.07f);
        const V p=foot+(crown-foot)*f+d+Up*(f*(Dot(d,axis)*tilt+random.Next(-.055f,.055f)*width));
        Color tint=Blend(stone,cap,(j-4)*.45f);
        m.Add(p,{},Blend(0x081624,tint,random.Next(.79f,1.1f)*(j==2 ? .42f : j==0 ? .32f : 1.f)));
    });
    const int end=first+7*Sides;
    for(int i=1;i<Sides-1;++i)
    {
        m.Face(end,end+i,end+i+1);
        m.Face(first,first+i+1,first+i);
    }
}

void Escarpments(Mesh& m,TideRandom& random)
{
    struct Crag { V summit,lean; float width,aspect; int splinters; };
    const Crag terrain[]={
        {{-4,-19,18},{5,1,0},7,.68f,11},{{6,-16,13},{2,4,0},4,.93f,12},
        {{5,-9,5},{1,6,0},2.4f,.83f,6},{{1,-8,-2.5f},{1,1,0},2,.64f,5},
        {{9,-12,-.8f},{4,2,0},3.6f,.51f,6},{{12,-6,-4.5f},{3,0,0},1.5f,.71f,5},
        {{3,9,-2.3f},{2,-2,0},3,.84f,5},{{-5,15,8},{3,-6,0},4,.68f,8},
        {{12,15,2},{-2,-4,0},4.5f,.75f,7},{{17,24,13},{-1,-1,0},7,.75f,8},
        {{24,18,10},{1,-3,0},3.6f,.81f,7},{{21,11,-2},{4,-2,0},2.6f,.72f,5},
        {{28,21,7},{-6,-1,0},4,.76f,9},{{32,24,18},{-3,-2,0},5,.7f,7},
        {{17,-23,5},{0,1,0},5,.93f,8},{{30,-28,15},{-2,0,0},6,.65f,9},
        {{32,-11,-3.3f},{-3,5,0},3,.63f,5},{{43,22,3},{2,1,0},4,.78f,6},
        {{-20,6,8},{0,-2,0},6,.66f,10},{{-20,-11,4},{0,0,0},4,.92f,7}
    };
    for(auto& rock:terrain)
    {
        const V p=rock.summit;
        const V foot=V(p.x,p.y,-29)-rock.lean;
        const float a=random.Next(0,Pi);
        Basalt(m,random,foot,p,rock.width,rock.aspect,a);
        for(int i=0;i<rock.splinters;++i)
        {
            const V d=Bearing(i*2.4f)*rock.width;
            const V top=p+d*random.Next(.67f,1.14f)-Up*(rock.width*random.Next(.1f,1.5f));
            Basalt(m,random,foot+d,top,rock.width*random.Next(.16f,.47f),random.Next(.44f,.95f),a+.3f);
        }
    }
    // Serrated rock teeth follow the underside of both fault scarps.
    for(int s:{-1,1})
        for(int i=0;i<60;++i)
        {
            const float y=random.Next(-29,31),x=24+.56f*y+s*random.Next(5.8f,10.f);
            const float top=random.Next(-21.f,-5.1f);
            const bool underInlet=x<18 && std::abs(y)<5;
            Basalt(m,random,{x+s*3,y,-30},{x,y,underInlet ? std::min(top,-10.f) : top},
                random.Next(.58f,2.5f),.64f,1.1f);
        }
    for(int i=0;i<83;++i)
    {
        const V p=V(22,0,0)+Bearing(i*2.4f)*random.Next(52,81);
        Basalt(m,random,p-Up*30,p+Up*random.Next(6,38),random.Next(3,9),.8f,random.Next(0,Pi));
    }
}

// A root sweeps a fluted surface around a cubic spine. Parallel transport
// keeps the furrows continuous even where a branch curls through vertical.
struct Limb
{
    V a,b,c,d;
    V At(float t) const
    {
        const float s=1-t;
        return a*(s*s*s)+b*(3*s*s*t)+c*(3*s*t*t)+d*(t*t*t);
    }
    void Grow(Mesh& mesh,float girth,float tip,Color base,Color crest,float glow=0) const
    {
        constexpr int Sides=18,Steps=28;
        V right=Across(Unit(b-a));
        Profile(mesh,Sides,Steps+1,[&](int i,int j,float angle)
        {
            const float t=j/float(Steps);
            const V tangent=Unit(At(t+.001f)-At(t-.001f));
            if(!i) right=Unit(right-tangent*Dot(right,tangent));
            const float vein=.5f+.5f*std::cos(6*angle+.9f*std::sin(5*t));
            const float radius=(girth+(tip-girth)*t)*(.86f+.14f*vein+.067f*std::sin(19*t+3*angle));
            const float u=angle+1.5f*t;
            const V n=right*std::cos(u)+Cross(tangent,right)*std::sin(u);
            mesh.Add(At(t)+n*radius,{},Blend(base,crest,vein*(.45f+.43f*t)+.17f*n.z),
                glow*(.08f+.92f*vein)*(.25f+.75f*t));
        });
    }
};

void Grove(Mesh& m,TideRandom& rng)
{
    // Dark fork in the near field. The top folds over the approach, with
    // smaller blind tips silhouetted against the shaft of open water.
    const Limb limbs[]={
        {{1,-12,-8},{1,-11,9},{-3,-6,4},{6,.4f,13}},
        {{0,-10,-7},{7,-14,11},{3,-3,13},{9,-8,20}},
        {{2,11,-9},{1,7,2},{6,9,6},{7,17,9}},
        {{8,17,-10},{13,8,13},{20,13,10},{27,7,22}},
        {{30,-20,-13},{27,-21,17},{28,-6,11},{26,-3,18}},
        {{23,19,-10},{21,16,9},{32,10,15},{32,1,16}},
        {{35,-16,-12},{33,-14,8},{36,-4,7},{37,-2,17}},
        {{63,15,-13},{60,19,27},{57,27,19},{54,29,29}},
        {{43,21,-11},{44,29,19},{49,24,18},{48,18,24}}
    };
    for(const Limb& limb:limbs)
    {
        limb.Grow(m,2.24f,.18f,0x0a2024,0x397567,.044f);
        for(int i=0;i<5;++i)
        {
            const float t=.11f+i*.136f;
            const V off=Bearing(i*2.4f)*rng.Next(.8f,1.41f);
            const V split=limb.At(t+.15f)+off;
            Limb{limb.At(t),split+off,limb.At(t+.22f)+off*2,limb.At(t+.31f)}.Grow(
                m,.61f,.13f,0x113634,0x638255,.07f);
        }
    }
    // Colonies of overlapping mineral fans grow along the folds. Sides
    // facing the light have a thin apricot rim, dark undersides hang below.
    for(const Limb& limb:limbs)
        for(int j=0;j<34;++j)
        {
            const float t=rng.Next(.14f,.82f);
            const float scale=rng.Next(.21f,1.17f);
            const float angle=rng.Next(0,6.28f);
            const V dir=Bearing(angle);
            const V p=limb.At(t)+dir*(1.42f*(1-t));
            const Color hue=Blend(0x246555,0xacf078,rng.Next()*.72f);
            Profile(m,24,6,[&](int,int row,float a)
            {
                const float width[]={.14f,.74f,1,.96f,.51f,.07f};
                const float rise[]={-.28f,-.12f,0,.04f,.022f,-.07f};
                const float r=width[row]*(.98f+.13f*std::sin(5*a+angle)+.08f*std::sin(a*8));
                const float fold=.21f*std::cos(a-angle)+.064f*std::sin(a*6+3*t);
                m.Add(p+(Bearing(a)*r+dir*.41f+Up*(rise[row]+fold*r))*scale,{},
                    row==2?0xffbe62:row<2?0x112b2b:hue,row==2?.32f:.06f);
            });
        }
}

// A seed as tall as the vessel. The lantern grows from a buried stalk,
// with asymmetric sepals peeling back from the core. Open seams reveal
// the lit pit. Each population has a different silhouette and spiral.
void Heart(Mesh& m,V p,int site)
{
    const float spread[]={2.1f,2.6f,1.89f};
    const float height[]={3.88f,2.34f,5.19f};
    const int count[]={7,11,6};
    const Color edge[]={0xf2cf72,0xfa7138,0x76f2ca};
    const float h=height[site];
    const V base=p-Up*1.68f;
    Limb{V(p.x,p.y,-28),p+V(2,-2,-12),base+V(-1.7f,1.7f,-3),base}.Grow(
        m,1.49f,.63f,0x132830,0x62816a,.06f);
    m.Ball(p,{1.22f,1.22f,1.61f},0xff9a3a,2.71f,40,24);
    for(int i=0;i<count[site];++i)
    {
        const float a=i*2*Pi/count[site]+.47f*site;
        const float r=spread[site]*(1+.13f*std::sin(a*3));
        const V axis=Bearing(a);
        const V tip=p+Up*(h*(.8f+.31f*std::cos(2*a)))+Bearing(a+1.04f)*(site==1?r*1.23f:r*.36f);
        const Limb bract{base,base+axis*(r*1.39f),p+Up*(h*.48f)+Bearing(a+.46f)*(1.26f*r),tip};
        bract.Grow(m,.42f,.024f,0x182b34,edge[site],.48f);
        m.Ball(bract.At(.81f),{.14f,.14f,.22f},edge[site],1.6f,9,5);
    }
}

// Basalt shelves only touch one side of the stack. The other side erodes
// into recesses, exposing a branching vein of hot mineral.
void Shelves(Mesh& m,TideRandom& rng)
{
    for(V p:{V(47,-21,16),V(58,-13,21),V(60,-23,27),V(38,-23,10),
        V(51,-31,29),V(69,-7,17),V(36,-33,23),V(72,-18,26),V(64,-1,8),
        V(65,13,26),V(64,25,19),V(71,20,31),V(48,32,28),V(59,36,34),V(40,17,12),
        V(43,11,18),V(37,21,25),V(69,4,21),V(77,29,24),V(34,34,32),V(72,39,16)})
    {
        const bool warm=p.y<0;
        const float w=rng.Next(1.56f,2.21f);
        const V bottom(p.x,p.y,-11);
        const Color edge=warm?0xff6e27:0x63cfa4;
        const Limb tower{bottom,bottom+Up*9+Bearing(p.x)*2,p-Up*8+Bearing(p.y)*2,p};
        tower.Grow(m,w*1.62f,.34f,0x132537,warm?0x7a3730:0x36636c,.19f);
        for(float t=.28f;t<.96f;t+=rng.Next(.045f,.175f))
        {
            const V center=tower.At(t);
            const float azimuth=rng.Next(0,2*Pi);
            const float size=w*rng.Next(.53f,1.05f);
            Profile(m,43,8,[&](int,int j,float a)
            {
                const float rim[]={.06f,.32f,.54f,.98f,1,.91f,.41f,.031f};
                const float layer[]={-.99f,-.71f,-.28f,-.04f,0,.051f,.15f,.19f};
                const float tooth=.073f*std::sin(7*a+t)+.097f*std::sin(3*a+azimuth);
                const float lip=rim[j];
                const V q=center+(Bearing(a)*(lip*(1+tooth))+Bearing(azimuth)*.73f+
                    Up*(layer[j]+lip*(tooth+.21f*std::cos(a+azimuth))))*size;
                const Color tint=j<3?0x0c1525:j==4?edge:warm?0x954336:0x3f8177;
                m.Add(q,{},tint,j==4?.84f:.054f);
            });
        }
    }
}

void Sculpt(Mesh& m)
{
    m.vertices.reserve(335000);
    m.indices.reserve(1640000);
    TideRandom random{82615};
    Rift(m);
    Escarpments(m,random);
    Grove(m,random);
    Heart(m,Lens,0);
    Heart(m,Meridian,1);
    Heart(m,Spire,2);
    Shelves(m,random);
}

const ReefContact& ContactIndex(const Mesh* reef=nullptr)
{
    // Gameplay normally builds the mesh before it ticks. Headless navigation
    // may query it first, in which case the temporary render data is discarded.
    static const ReefContact index=[reef]()
    {
        if(reef) return ReefContact(*reef);
        Mesh source;
        Sculpt(source);
        return ReefContact(source);
    }();
    return index;
}
}

void BuildReef(Mesh& m)
{
    if(m.vertices.empty())
    {
        Sculpt(m);
        ContactIndex(&m);
        return;
    }
    Mesh reef;
    Sculpt(reef);
    ContactIndex(&reef);
    const int offset=int(m.vertices.size());
    m.vertices.insert(m.vertices.end(),reef.vertices.begin(),reef.vertices.end());
    for(int i:reef.indices) m.indices.push_back(i+offset);
}

V ResolveReef(V p,float radius)
{
    const ReefContact& index=ContactIndex();
    for(int i=0;i<12;++i)
    {
        const V delta=index.Correction(p,radius);
        p=p+delta;
        if(Dot(delta,delta)<1.e-10f) break;
    }
    return p;
}

float Occlusion(V p,V aim,float maxDistance)
{
    return ContactIndex().Distance(p,aim,maxDistance);
}
}
