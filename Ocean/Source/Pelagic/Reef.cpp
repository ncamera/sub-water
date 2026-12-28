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
    return -6.3f+Smooth((std::hypot(x,y)-3.f)*.2f)*relief-20.f*drop;
}

namespace
{
const V Up(0,0,1);
constexpr Color Bronze = 0xb47038, Brass = 0xffc67a, Enamel = 0x205667, Sun = 0xffc673;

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


struct Arc
{
    V right, up;
    float radius, start, end, thickness;
    V Radial(float t) const
    {
        const float a = (start + (end-start)*t) * (Pi/180.f);
        return right * std::cos(a) + up * std::sin(a);
    }
    V Point(float t) const { return Lens + Radial(t)*radius; }
};


// Stitch an axial profile into a continuous surface. The same routine is
// used for eroded basalt, the sponges' rolled lips and the chimney throats.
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
        outline[i]=(axis*x+side*(aspect*y))*(width*random.Next(.81f,1.f)/std::max(std::abs(x),std::abs(y)));
    }
    const Color stone=Blend(0x233040,0x695e5a,random.Next());
    const Color cap=Blend(0x446768,0x9c935d,random.Next());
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
            Basalt(m,random,{x+s*3,y,-30},{x,y,random.Next(-21.f,-5.1f)},random.Next(.58f,2.5f),.64f,1.1f);
        }
    for(int i=0;i<83;++i)
    {
        const V p=V(22,0,0)+Bearing(i*2.4f)*random.Next(52,81);
        Basalt(m,random,p-Up*30,p+Up*random.Next(6,38),random.Next(3,9),.8f,random.Next(0,Pi));
    }
}

// A folded gorgonian net. Radial veins fork towards an uneven, scalloped
// canopy, with lighter cross-links leaving hundreds of genuine windows.
void Lace(Mesh& m,TideRandom& random,V root,float angle,float lean,float h,Color tint)
{
    TideRandom footing{uint32_t((root.x+16)*1729)};
    Basalt(m,footing,{root.x,root.y,-29},root+Up*.18f,.84f,.64f,angle);
    const V side=Bearing(angle),nose=Cross(side,Up);
    const float phase=random.Next(0,2*Pi);
    const int strands=h>3 ? 64 : 32, rows=h>3 ? 27 : 17;
    const size_t first=m.vertices.size();
    std::vector<V> prev(strands,root),next(strands);
    for(int j=1;j<=rows;++j)
    {
        const float t=float(j)/rows;
        for(int i=0;i<strands;++i)
        {
            const float f=float(i)/(strands-1);
            const float a=lean+(f-.5f)*2.76f;
            const float lobe=.84f+.065f*std::cos(31*f+phase)+.056f*std::cos(14*f)+.04f*std::cos(81*f);
            const float s=t*lobe+random.Next(-.011f,.011f);
            const float wave=.086f*std::cos(16*f+phase+3*t)+.033f*std::sin(36*f+t);
            next[i]=root+(side*(std::sin(a)*(.76f+.27f*t)+random.Next(-.014f,.014f))+
                Up*(.31f+.73f*std::cos(a))+nose*(wave+.17f*t*t))*s*h;
            const Color branch=Blend(0x661631,tint,.19f+1.51f*t);
            const float w=h*(i%8==0 ? .004f+.012f*(1-t)*(1-t) : .0029f)*(1.19f-.48f*t);
            const int fork=i%4==0 ? 0 : i%2==0 ? rows/8 : rows/4;
            const V p=j==fork+1 ? prev[i-i%4] : prev[i],q=next[i];
            if(j>fork)
            {
                m.Tube(p,q,w*1.14f,w,branch,.16f+.32f*t,4);
                if(i && j>rows/4 && random.Next()<.72f)
                {
                    const V end=(j+i)%2 ? next[i-1] : prev[i-1];
                    const V offset=Up*(h*.0026f);
                    m.Quad(q-offset,end-offset,end+offset,q+offset,tint,.32f);
                }
                if(j==rows || random.Next()<.14f)
                {
                    const V axis=Unit(q-p)*h*.014f;
                    m.Tube(q,q+axis,w*1.38f,w*.54f,0xffab67,.74f,4);
                }
            }
        }
        prev.swap(next);
    }
    for(size_t i=first;i<m.vertices.size();++i)
        m.vertices[i].motion=.095f*Smooth(Length(m.vertices[i].p-root)/h);
}

void Chalice(Mesh& m,V root,V bend,float h,float width,float phase,Color rim)
{
    const V axis=Unit(Up+bend),side=Across(axis),front=Cross(axis,side);
    const float z[]={0,.13f,.37f,.65f,.83f,.94f,1,1.015f,.991f,.935f,.84f,.62f,.51f};
    const float flare[]={.24f,.31f,.42f,.56f,.78f,.99f,1.11f,1.08f,1.02f,.9f,.64f,.36f,.04f};
    Profile(m,h>2 ? 108 : 60,13,[&](int,int j,float a)
    {
        const float t=z[j];
        const V d=side*std::cos(a)+front*std::sin(a);
        const float folds=.105f*std::cos(6*a+phase)+.063f*std::sin(11*a+phase)+.04f*std::cos(23*a+1.3f*t);
        const float fold=std::cos(a*18+phase+t*2);
        const float r=width*flare[j]*(1+folds*t+.035f*fold);
        const V p=root+(Up*t+bend*(t*t))*h+d*r+axis*(width*t*t*(folds+.14f*std::sin(3*a)));
        const Color tint=j>=9 ? Blend(0x673544,0xff9d5b,(t-.49f)*1.72f) :
            Blend(0x634451,rim,t*(.83f+.16f*fold)+(j>4 ? .2f : 0));
        m.Add(p,{},tint,j>=6 && j<=8 ? .56f : j>=9 ? .35f : .14f);
    });
    for(int i=0;i<12;++i)
    {
        const float a=2*Pi*i/12;
        const V d=side*std::cos(a)+front*std::sin(a);
        const V start=root+(Up+bend*.58f)*(.58f*h)+d*(width*.21f);
        const V end=root+(Up+bend)*h+d*(width*.52f)+axis*(.18f*width*std::sin(i*2.41f));
        m.Tube(start,end,width*.017f,width*.008f,0xffbb57,.43f,5);
        m.Ball(end,{.033f*width,.033f*width,.063f*width},0xffdf81,1.47f,6,4);
    }
}

// Rosettes of scroll coral nest under the taller colonies. Each continuous
// lamina curls up around a dark throat with a contrasting hairline rim.
void Scrolls(Mesh& m,TideRandom& random,V p)
{
    const V inward(0,p.y>0 ? -1.f : 1.f,0);
    for(int i=0;i<17;++i)
    {
        const float phase=i*2.4f;
        const V center=p+inward*1.26f+Bearing(phase)*random.Next(.24f,1.13f)-Up*random.Next(0,1.57f);
        const float radius=random.Next(.38f,1.24f);
        const Color tint=Blend(0x883238,0xf8963e,random.Next());
        Profile(m,44,6,[&](int,int j,float a)
        {
            const float r=j==5 ? 1 : .04f+.228f*j;
            const float pleat=.14f*std::cos(5*a+phase)+.052f*std::sin(13*a+phase);
            const V d=Bearing(a);
            const V q=center+(d*(1+pleat)+Up*(r*(.38f+pleat)+.32f*Dot(d,inward)))*radius*r;
            m.Add(q,{},j==5 ? 0xffc667 : Blend(0x441a38,tint,r),j==5 ? .6f : .14f);
        });
    }
}

void Gardens(Mesh& m,TideRandom& random)
{
    TideRandom local{568};
    Lace(m,random,{2.4f,9.5f,-2.9f},.81f,.22f,6.5f,0xf53328);
    Lace(m,random,{1.5f,8.4f,-2.81f},2.12f,.13f,3.12f,0xff7334);
    Lace(m,random,{8,-10.6f,-2.1f},1.83f,.24f,5.2f,0xf84922);
    Lace(m,random,{13,10.8f,-4.8f},1.23f,-.31f,5.1f,0xe95929);
    Lace(m,random,{21,10.2f,-2.4f},1.59f,-.1f,3.94f,0xb92343);
    Lace(m,random,{32,-10.2f,-4},.89f,.14f,3.94f,0xff6442);
    Lace(m,random,{-4,11,1},.47f,.38f,3.2f,0xd42e52);
    for(V p:{V(1.3f,-8.7f,-3),V(9.3f,12,-2.4f),V(15,-11,-6.7f),V(24,15,4),V(30,-11,-5),V(3,12,-3.1f)})
    {
        Basalt(m,local,{p.x,p.y,-29},p+Up*.35f,2.16f,.88f,.84f);
        Scrolls(m,local,p);
        const V toward(0,p.y>0 ? -1.f : 1.f,0);
        for(int i=0;i<8;++i)
        {
            const V d=Bearing(2.4f*i);
            const float h=i==0 ? (p.y<0 && p.x<5 ? 5.2f : local.Next(2.8f,4.52f)) : random.Next(1.2f,3.61f);
            Chalice(m,p+d*(i ? random.Next(.33f,1.41f) : 0.f),toward*.23f+d*.22f-V(.28f,0,0),
                h,h*random.Next(.21f,.34f),i*1.32f,i%3 ? 0xffd196 : 0xfff2dc);
        }
    }
    Scrolls(m,local,{2.8f,7.9f,-2.57f});
    Scrolls(m,local,{7,-9,-2.4f});
}

// Nested dial arcs carry a recessed brass band and dashes at major divisions.
void Dial(Mesh& m, const Arc& arc)
{
    const int steps=static_cast<int>((arc.end-arc.start)/4.f)+1;
    const V front=-Unit(Cross(arc.right,arc.up));
    const bool broad=arc.thickness>.2f;
    const V lip=front*arc.thickness;
    for (int i=0;i<steps;++i)
    {
        const float a=float(i)/steps, b=float(i+1)/steps;
        const V p=arc.Point(a), q=arc.Point(b);
        const V d=arc.Radial(a);
        m.Tube(p,q,arc.thickness,arc.thickness,broad ? Bronze : Brass,.07f,8);
        if (broad || i%4!=3)
            m.Tube(p+lip,q+lip,.038f,.038f,Sun,broad ? 3.2f : 1.45f,5);
        if (broad)
        {
            const bool major=i%5==0;
            const float tooth=major ? .55f : .23f;
            m.Tube(p+d*.21f,p+d*(.21f+tooth),major ? .081f : .032f,
                .028f,major ? Sun : Brass,major ? 2.f : .35f,5);
            if (major)
                m.Ball(p+lip,V(.12f,.12f,.12f),0xffecd3,3.f,7,4);
        }
    }
    if (broad)
        for (float t : {0.f,1.f})
        {
            const V c=arc.Point(t);
            m.Ball(c,V(.4f,.4f,.4f),Brass,.12f,10,6);
            m.Ring(c,front,.47f,.055f,Sun,2.f,16,5);
            m.Ball(c+front*.33f,V(.18f,.18f,.18f),Sun,3.f,7,4);
        }
}



void Observatory(Mesh& m)
{
    // Cantilevered from the east rim, with the broken counter-arm trailing
    // below the horizon. Each pair of rails shares an open leaf-shaped web.
    auto boom=[](float t)
    {
        return V(29+1.7f*t,5+15*t,5.4f+6.2f*std::sin(2.5f*t)-2.8f*t);
    };
    for(int i=0;i<48;++i)
    {
        const float a=i/48.f,b=(i+1)/48.f;
        const V p=boom(a),q=boom(b);
        for(float s:{-1.f,1.f})
        {
            const V edge=V(.38f*s,0,1.7f);
            const V u=p+edge*a,v=q+edge*b;
            m.Tube(u,v,.085f+.15f*a,.085f+.15f*b,Bronze,.06f,8);
            m.Tube(u+Up*.13f,v+Up*.13f,.029f,.029f,Brass,.5f,6);
            if(i%3==0) m.Tube(p,v,.043f,.054f,Brass,.22f,6);
            if(i%3==1) m.Tube(u,q,.053f,.041f,Brass,.22f,6);
        }
        m.Tube(p,q,.114f,.114f,Enamel,0,8);
        if(i%4==2)
        {
            const float drop=.71f+2.72f*a;
            const V end=p-Up*drop;
            m.Tube(p,end,.021f,.011f,Brass,.15f,5);
            m.Tube(end,end-Up*.44f,.097f,0,0xffbc4a,1.6f,6);
        }
    }
    m.Tube(boom(0),Lens+Up*2.41f,.13f,.067f,Brass,.1f);
    const V axis=Unit(V(.12f,1,.08f));
    const V normal=Unit(Cross(axis,V(.19f,0,1)));
    const V north=Cross(normal,axis);
    const Arc arcs[]={
        {axis,north,5.38f,-103,108,.27f},
        {axis,north,5.38f,129,242,.27f},
        {axis,north,6.04f,109,211,.115f},
        {axis,north,4.72f,-71,61,.09f},
        {Unit(V(.75f,1,0)),Up,4.12f,0,360,.128f},
        {axis,Unit(Cross(Unit(Cross(axis,V(1,0,-.36f))),axis)),4.45f,0,360,.106f},
        {axis,north,2.58f,-153,138,.065f}
    };
    for(const Arc& arc:arcs) Dial(m,arc);
    for(int i=0;i<26;++i)
    {
        const float a=i/26.f,b=(i+1)/26.f;
        m.Tube(arcs[1].Point(a),arcs[2].Point(b),.033f,.037f,Brass,.23f,5);
    }
    // The spinning instrument is implied by crossed horizon lines at the equator.
    for (int i=0;i<8;++i)
    {
        const V d=Bearing(i*Pi/4);
        const V middle=Lens+d*1.19f;
        for (float side : {-1.f,1.f})
        {
            m.Tube(Lens+Up*(side*2.64f),middle,.072f,.041f,Brass,.46f,5);
            m.Tube(Lens+Up*(side*1.96f),Lens+d*.64f,.02f,.044f,Sun,3.4f,5);
        }
    }
    for (float s : {-1.f,1.f})
    {
        m.Tube(Lens,Lens+Up*(s*1.83f),.55f,0.f,0xffdc8b,5.f,8);
        m.Ring(Lens+Up*(s*.24f),Up,1.13f,.047f,Brass,.73f,28,5);
    }
    m.Ball(Lens,{1.17f,1.17f,1.17f},0xffb441,1.25f,32,24);
    m.Ring(Lens,Up,1.25f,.067f,Sun,2.8f,28,6);
    m.Ring(Lens,V(1,0,.19f),1.76f,.034f,Sun,1.4f,40,5);
}

void Chimney(Mesh& m,TideRandom& random,V top,float width,bool main)
{
    const V base(top.x,top.y,-10);
    const float phase=random.Next(0,2*Pi);
    const V lean=Bearing(phase)*(.32f*width);
    const float z[]={0,.27f,.58f,.71f,.86f,.96f,.998f,1,.98f,.93f};
    const float r[]={1.38f,1.2f,.89f,.94f,.8f,.67f,.64f,.42f,.38f,.03f};
    Profile(m,main ? 48 : 24,10,[&](int,int j,float a)
    {
        const float t=z[j],fold=std::cos(9*a+phase+.31f*j);
        const float offset=.057f*std::sin(4*a+phase)+.082f*fold;
        const V p=base+(top-base)*t+lean*std::sin(t*Pi)+
            (Bearing(a)*(r[j]*(1+offset))+Up*(offset*t))*width;
        const Color tint=Blend(0x1e1928,0x685045,.5f+.48f*fold);
        m.Add(p,{},j>=7 ? 0xff521e : j==6 ? 0xc94725 : tint,j>=7 ? 5.1f : j==6 ? .86f : 0);
    });
    for(int i=0;i<(main ? 10 : 3);++i)
    {
        const float t=.24f+.064f*i+(main ? 0 : .15f*i);
        const V center=base+(top-base)*t+lean*std::sin(t*Pi);
        const float size=width*random.Next(1.09f,1.85f)*(1.21f-.38f*t);
        const float phase2=phase+.81f*i;
        const float flare[]={.43f,.76f,.99f,1,.99f,.91f,.44f};
        const float rise[]={-.34f,-.17f,-.06f,0,.044f,.066f,.17f};
        Profile(m,main ? 42 : 20,7,[&](int,int j,float a)
        {
            const float tooth=.087f*std::sin(a*7+phase2)+.12f*std::sin(3*a+phase2);
            const float lip=flare[j];
            const V p=center+(Bearing(a)*(lip*(1+tooth))+Bearing(phase2)*.26f+
                Up*(rise[j]+lip*(.37f*tooth+.14f*std::cos(a+phase))))*size;
            const Color tint=j<2 ? 0x180f23 : j==2 ? 0xb23d20 : j==3 ? 0xff5522 : j==4 ? 0xcd6228 : 0x73574e;
            m.Add(p,{},tint,j==3 ? 1.74f : j==2 ? .29f : .03f);
        });
    }
}

void MeridianCity(Mesh& m,TideRandom& random)
{
    // The sun weight hangs in the throat between two stacks. Unpaired
    // side flues rise from the same sulfide deposits at different heights.
    for(V p:{V(47,-19,16),V(56,-12,21),V(60,-23,27),V(39,-22,10),
        V(51,-31,29),V(69,-7,17),V(36,-33,23),V(72,-18,26),V(64,-1,8)})
    {
        const float width=random.Next(1.63f,2.34f);
        Chimney(m,random,p,width,true);
        for(int i=0;i<8;++i)
        {
            const V d=Bearing(i*2.4f);
            const V q=p+d*width*random.Next(.86f,1.74f)-Up*random.Next(1.61f,12.1f);
            Chimney(m,random,q,width*random.Next(.24f,.53f),false);
        }
    }
    const V side=Unit(V(.48f,1,0)),face=Cross(Up,side);
    for(V anchor:{V(47,-19,13),V(56,-12,17)})
    {
        V last=anchor;
        for(int i=1;i<=28;++i)
        {
            const float t=i/28.f;
            const V q=anchor+(Meridian+Up*6-anchor)*t-Up*(1.9f*std::sin(t*Pi));
            m.Tube(last,q,.091f,.091f,Bronze,0);
            if(i%2==0) m.Ring(q,q-last,.154f,.054f,Brass,.32f,12);
            last=q;
        }
    }
    m.Tube(Meridian+Up*1.9f,Meridian+Up*6,.079f,.138f,Bronze,0);
    for(float s:{-1.f,1.f})
    {
        m.Tube(Meridian,Meridian+Up*(s*2.14f),.83f,0,0xff682a,4.2f,8);
        m.Ring(Meridian+Up*(s*.36f),Up,.91f,.08f,Bronze,.1f);
    }
    m.Ring(Meridian,face,2.43f,.116f,Brass,1.09f,60);
    for(int i=0;i<48;++i)
    {
        const float a=i*Pi/24;
        const V d=side*std::cos(a)+Up*std::sin(a);
        m.Tube(Meridian+d*2.43f,Meridian+d*(i%4 ? 2.71f : 3.26f),.088f,.01f,0xffab50,1.3f,6);
    }
}

constexpr Color Ice=0x66edff;

void Crystal(Mesh& m,V p,float width,float h,float glow)
{
    for(float s:{-1.f,1.f})
        m.Tube(p,p+Up*(s*h),width,0,s<0 ? 0x368ffa : Ice,glow,5);
}

void Organ(Mesh& m,TideRandom& random,V p,float width)
{
    const float phase=random.Next(0,Pi*2);
    const V base(p.x,p.y,-10);
    // Exposed pearl ribs alternate with dark recessed channels. Each crest
    // peels away from the stone core to form a crown of tapering lancets.
    auto wall=[&](float t,float a,float r)
    {
        const float curl=phase+a+.4f*t;
        const V bend=Bearing(phase)*std::sin(3.4f*t);
        const float spread=1.22f-.54f*std::sin(2.6f*t);
        return base+(p-base)*t+(Bearing(curl)*r*spread+bend*.79f)*width;
    };
    Profile(m,48,17,[&](int i,int j,float a)
    {
        const float t=j/16.f;
        const float r=j==16 ? .013f : (.83f+.12f*std::cos(12*a));
        m.Add(wall(t,a,r),{},i%4 ? 0x142131 : 0x7395a2);
    });
    for(int i=0;i<12;++i)
    {
        const float a=i*Pi/6;
        const float h=random.Next(.84f,1.19f);
        Profile(m,8,18,[&](int,int j,float b)
        {
            const float t=j*h/17;
            const V q=wall(t,a,.95f+.61f*Smooth((t-.72f)*3));
            const float w=(.014f+.2f*std::sin(.71f+2.41f*j/17))*width;
            m.Add(q+Bearing(b)*w,{},Blend(0x39556d,0xfff2cf,.4f+.49f*t+.24f*std::sin(b)));
        });
        if(i%2) continue;
        const V top=wall(h*.94f,a,1.46f);
        const V mount=wall(h*.94f,a,.94f+.61f*Smooth((h*.94f-.72f)*3));
        m.Tube(mount,top,.041f,.031f,Brass,.38f,6);
        const float length=random.Next(.23f,.83f)*(p.z+3);
        m.Tube(top,top-Up*length,.017f,.012f,Ice,.4f,4);
        for(float z=0;z<length;z+=random.Next(.32f,.84f))
        {
            const float r=random.Next(.037f,.097f);
            Crystal(m,top-Up*z,r,r*2.13f,random.Next(1.32f,4));
        }
        Crystal(m,top-Up*length,.145f,.54f,3);
    }
}

void TideHarp(Mesh& m,TideRandom& random)
{
    for(V p:{V(65,13,26),V(62,25,19),V(71,20,31),V(48,32,28),V(59,36,34),V(40,15,12),
        V(43,10,18),V(37,21,25),V(69,4,21),V(77,29,24),V(34,34,32),V(72,39,16)})
        Organ(m,random,p,random.Next(1.52f,2.36f));
    const V side=Unit(V(-.91f,.42f,0)),front=Cross(side,Up);
    auto bridge=[&](float t,bool upper)
    {
        const float z=upper ? 2.1f+1.83f*std::sin(5.2f*t+.43f)+1.24f*t :
            -4.16f+1.95f*t*t;
        return Spire+side*(5.6f*t-2.8f)+Up*z+front*(.51f*std::sin(4*t));
    };
    for(int i=0;i<=32;++i)
    {
        const float t=i/32.f;
        const V a=bridge(t,false),b=bridge(t,true);
        if(i)
            for(bool upper:{false,true})
            {
                const V p=bridge(t-1/32.f,upper),q=bridge(t,upper);
                m.Tube(p,q,.146f,.146f,0xffefba,.26f,10);
                m.Tube(p+front*.14f,q+front*.14f,.033f,.033f,Ice,2.7f,6);
            }
        if(i%2==0)
        {
            m.Tube(a,b,i==0 || i==32 ? .156f : .023f,.027f,Ice,1.62f,6);
            Crystal(m,a+(b-a)*(.31f+.15f*std::cos(7*t)),.116f,.55f,2.4f);
            if(i%8==0) m.Tube(a-Up*10,a,.37f,.09f,0x798c9c,.05f);
        }
    }
    Crystal(m,Spire,.63f,1.48f,3.68f);
    m.Ring(Spire,front,1.76f,.053f,Ice,2.7f,60);
}


void Sculpt(Mesh& m)
{
    m.vertices.reserve(670000);
    m.indices.reserve(2550000);
    TideRandom random{82615};
    Rift(m);
    Escarpments(m,random);
    Gardens(m,random);
    Observatory(m);
    MeridianCity(m,random);
    TideHarp(m,random);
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
