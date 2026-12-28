#include "Reef.h"

namespace Sea
{
float Bed(float x, float y)
{
    const float bank = std::clamp((std::abs(y + 1.8f * std::sin(x * .17f)) - 4.f) / 17.f, 0.f, 1.f);
    return -6.4f + 2.2f * bank * bank + .48f * std::cos(.19f*x + .12f*y)
        + .24f * std::sin(.51f*y - .16f*x) + .10f * std::cos(x + .48f*y);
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

struct Outcrop
{
    V top;
    float height, radius;
};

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

struct Capsule
{
    V a, b;
    float radius;
};

// Radius runs through the middle of the voussoirs. The absent blocks
// in a fallen span are also omitted from its collision contour.
struct Arcade
{
    V spring, side;
    float radius;
    int missingFrom, missingTo;
    static constexpr int Count=27;
    bool Intact(int i) const { return i<missingFrom || i>=missingTo; }
    V Radial(float i) const { return side*std::cos(i*Pi/Count)+Up*std::sin(i*Pi/Count); }
    V Seat(float i) const { return spring+Radial(i)*radius; }
};

const Arcade Ruins[] = {
    {Meridian+Up*.8f,Unit(V(.46f,1,0)),6.7f,0,0},
    {{37,5,3.4f},Unit(V(-.29f,1,0)),12,15,23},
    {{30,24,5},Unit(V(.72f,1,0)),9.4f,4,11},
    {{18,-27,2},Unit(V(.93f,.42f,0)),10,0,0},
    {{63,24,6},Unit(V(1,-.15f,0)),9.6f,10,22},
    {{-14,21,3},Unit(V(.93f,-.5f,0)),7,4,14}
};

// Terrain scatter and navigation share the same layout, independent of mesh detail.
struct ReefLayout
{
    std::vector<Outcrop> rocks;
    std::vector<Arc> arcs;
    std::vector<Capsule> spars;

    std::vector<Capsule> architecture;
    ReefLayout()
    {
        TideRandom rand{91746};
        for (float side : {-1.f, 1.f})
        {
            for (int row=0; row<3; ++row)
            {
                const float spacing = row==0 ? 4.6f : (row==1 ? 6.2f : 8.f);
                for (float x=-48; x<92; x+=spacing)
                {
                    const float px = x + rand.Next(-2,2);
                    const float y = side * (9.f + row*9.f + rand.Next(-1.2f,2.8f)
                        + 2.f*std::sin(.26f*px + side));
                    const V footprint(px,y,0);
                    if (Length(footprint-Lens)<9.f || Length(footprint-Meridian)<11.f
                        || Length(footprint-Spire)<12.f) continue;
                    const float width = rand.Next(2.1f,3.7f) + row*1.25f;
                    const float band = .5f+.5f*std::sin(.27f*px+side+row);
                    const float h = 1.f + band*2.3f + rand.Next(.2f,1.45f)
                        + row*row*rand.Next(.45f,3.9f);
                    rocks.push_back({V(px,y,Bed(px,y)+h),h+2.5f,width});
                }
            }
        }
        for (int i=0; i<54; ++i)
        {
            const V p = Bearing(i*2*Pi/54.f) * rand.Next(48,78) + V(14,0,0);
            if (Length(p-Meridian)<16 || Length(p-Spire)<17) continue;
            const float height = rand.Next(6,31);
            rocks.push_back({p+Up*(Bed(p.x,p.y)+height),height+3,rand.Next(3,9)});
        }
        for(const Arcade& span : Ruins)
        {
            const float depth=span.radius*.15f;
            for(int i : {0,Arcade::Count})
            {
                const V top=span.Seat(float(i));
                architecture.push_back({V(top.x,top.y,-8),top,depth});
            }
            for(int i=0;i<Arcade::Count;++i)
                if(span.Intact(i))
                    architecture.push_back({span.Seat(float(i)),span.Seat(float(i+1)),depth});
        }
        architecture.push_back({Meridian-Up*2,Meridian+Up*7.5f,1.18f});
        architecture.push_back({Spire-Up*13,Spire-Up*3.3f,2.5f});
        architecture.push_back({Spire-Up*3.3f,Spire+Up*3.1f,1.85f});
        for(int i=0;i<3;++i)
        {
            const V d=Bearing(2*Pi*i/3);
            const V foot=Spire+d*4.4f, tip=Spire+d*3.3f;
            architecture.push_back({foot-Up*13,tip+Up*(5.f-i*.95f),.74f});
        }
        // The broken dial, tilted ecliptic and counterweight share a single lens.
        const V axis = Unit(V(.12f,1,.08f));
        const V normal = Unit(Cross(axis,V(.19f,0,1)));
        const V north = Cross(normal,axis);
        arcs = {
            {axis,north,5.38f,-103,108,.27f},
            {axis,north,5.38f,129,242,.27f},
            {axis,north,6.04f,109,211,.115f},
            {axis,north,4.72f,-71,61,.09f},
            {Unit(V(.75f,1,0)),Up,4.12f,0,360,.128f},
            {axis,Unit(Cross(Unit(Cross(axis,V(1,0,-.36f))),axis)),4.45f,0,360,.106f},
            {axis,north,2.58f,-153,138,.065f}
        };
        for (const Arc& arc : arcs)
            for (int i=0; i<32; ++i)
                spars.push_back({arc.Point(i/32.f),arc.Point((i+1)/32.f),arc.thickness+.10f});
        spars.push_back({Lens-Up*2.5f,Lens+Up*2.5f,1.15f});
        spars.push_back({Lens-Up*5,Lens-Up*2.5f,.55f});
    }
};

const ReefLayout& Layout()
{
    static const ReefLayout layout;
    return layout;
}

void Sand(Mesh& m)
{
    auto stretched=[](int i)
    {
        const float t=i/110.f;
        return i*.49f+t*t*t*t*t*68;
    };
    // Shared vertices give the sand a continuous falloff into the reef.
    constexpr int Size=221;
    const int start=int(m.vertices.size());
    for(int i=0;i<Size;++i)
        for(int j=0;j<Size;++j)
        {
            const float x=stretched(i-110)+19, y=stretched(j-110);
            const V n=Unit(V(Bed(x-.1f,y)-Bed(x+.1f,y),Bed(x,y-.1f)-Bed(x,y+.1f),.2f));
            float light=.94f-.048f*std::abs(y+2*std::sin(.19f*x))
                +.13f*std::cos(.64f*x-.46f*y)+.06f*std::sin(x+.94f*y);
            for(const Outcrop& rock : Layout().rocks)
            {
                const V offset=V(x,y,rock.top.z)-rock.top;
                const float r=rock.radius+2.5f;
                if(Dot(offset,offset)<r*r)
                    light=std::min(light,(Length(offset)-rock.radius+.55f)/3.f);
            }
            const int k=m.Add({x,y,Bed(x,y)},n,Blend(0x243d46,0xd9cc9e,light));
            if(k>=start+Size && j) { m.Face(k-Size-1,k-1,k); m.Face(k-Size-1,k,k-Size); }
        }
}

void Basalt(Mesh& m, TideRandom& rand, const Outcrop& rock)
{
    constexpr int Sides=15;
    V rim[Sides];
    const float phase=rand.Next(0,Pi);
    const V shear=Bearing(rand.Next(0,Pi*2));
    const Color moss=Blend(0x4c7864,0x838363,rand.Next());
    const Color slate=Blend(0x455358,0x675548,rand.Next());
    for(int i=0;i<Sides;++i)
    {
        const float a=phase+(i+rand.Next(-.14f,.14f))*2*Pi/Sides;
        rim[i]=Bearing(a)*(rand.Next(.68f,.89f)+.11f*std::sin(3*a+phase));
    }
    const float strata[]={1.f,.7f,.52f,.46f,.41f,.25f,.15f,.065f,.018f,0.f};
    const float radii[]={.99f,.96f,.91f,.8f,.94f,.96f,.9f,.79f,.57f,.3f};
    const float tilt=rand.Next(.11f,.34f);
    const int first=int(m.vertices.size());
    for(int j=0;j<10;++j)
    {
        for(int i=0;i<Sides;++i)
        {
            const float dz=rock.height*strata[j]*rand.Next(.925f,1.075f);
            const float fracture=tilt*(1.f+Dot(rim[i],shear))*radii[j];
            const V edge=rim[i]*(radii[j]*rand.Next(.83f,1.f));
            const V p=rock.top+edge*rock.radius-Up*(dz+fracture*std::min(rock.radius,rock.height*.35f));
            const Color color=Blend(slate,moss,(j-5)*.24f+rand.Next(-.2f,.2f));
            m.Add(p,{},Blend(0x101c28,color,(j==3 ? .28f : .5f+.062f*j)*rand.Next(.81f,1.11f)));
        }
    }
    const int peak=m.Add(rock.top,{},moss);
    auto facet=[&](int a,int b,int c)
    {
        const V n=Unit(Cross(m.vertices[b].p-m.vertices[a].p,m.vertices[c].p-m.vertices[a].p));
        for(int k : {a,b,c}) m.vertices[k].n=m.vertices[k].n+n;
        m.Face(a,b,c);
    };
    for(int j=0;j<10;++j)
        for(int i=0;i<Sides;++i)
        {
            const int a=first+Sides*j+i, b=first+Sides*j+(i+1)%Sides;
            if(j==9) facet(a,b,peak);
            else { facet(a,b,b+Sides); facet(a,b+Sides,a+Sides); }
        }
    for(int k=first;k<=peak;++k) m.vertices[k].n=Unit(m.vertices[k].n);
}

// Small colonies of folded, lobed coral plates undercut the rock lip.
void Shelf(Mesh& m, V center, float radius, int family, float phase)
{
    constexpr Color flesh[]={0x8e414f,0xad5839,0x815647};
    constexpr Color edge[]={0xe48e71,0xeda65e,0xc19867};
    constexpr int Segments=30;
    const int heart=m.Add(center,Up,0x401f32);
    for(int j=1;j<=4;++j)
        for(int i=0;i<Segments;++i)
        {
            const float t=i*2*Pi/Segments, f=j==4 ? 1.f : .31f*j;
            const float lobe=.14f*std::sin(3*t+phase)+.09f*std::sin(7*t+phase);
            const V radial=Bearing(t);
            const V p=center+(radial*(1+lobe)+Up*(f*(.32f+lobe)+.29f*std::sin(t+phase)))*radius*f;
            const int k=m.Add(p,Unit(Up-radial*(.52f+2*lobe)*f),j==4 ? edge[family] : flesh[family]);
            const int next=i==Segments-1 ? k+1-Segments : k+1;
            if(j==1) m.Face(heart,k,next);
            else { m.Face(k-Segments,k,next); m.Face(k-Segments,next,next-Segments); }
        }
}

// Flat branches fan out in a prevailing current. Alternating pinnules and
// occasional polyps light the edge, leaving small windows through each blade.
void Fan(Mesh& m, TideRandom& rand, V root, V side, float lean, float h, int branchCount, Color tint)
{
    const V toward=Cross(side,Up);
    const float sweep=rand.Next(-.25f,.25f);
    const int parts=branchCount>=8 ? 12 : 8;
    for (int i=0;i<branchCount;++i)
    {
        const float v=2.f*i/(branchCount-1)-1;
        const float angle=lean+v*rand.Next(1.06f,1.47f);
        const float phase=rand.Next(0,2*Pi);
        const float step=h*rand.Next(.81f,1.14f)*(1-.24f*std::abs(v))/parts;
        V p=root, width=side*(h*.027f);
        for(int j=1;j<=parts;++j)
        {
            const float t=float(j)/parts;
            const float a=angle*(1-.56f*t)+sweep*t+.32f*std::sin(7*t+phase);
            const V dir=Up*std::cos(a)+side*std::sin(a)+toward*(.19f*std::sin(4*t+phase));
            const V leafAxis=side*std::cos(a)-Up*std::sin(a);
            const V q=p+dir*step;
            const V w=leafAxis*(h*(.004f+.019f*(1-t)*(1-t)));
            m.Quad(p-width,p+width,q+w,q-w,t<.3f ? 0x67283b : tint,.09f+.32f*t*t);
            if(j>=2)
                for(float s:{-1.f,1.f})
                {
                    const V origin=p+(q-p)*(s<0 ? .22f : .7f);
                    const V bend=leafAxis*s+dir*(.75f+.36f*std::sin(phase+j))+toward*rand.Next(-.53f,.53f);
                    const float scale=h*(.024f+.085f*std::sin(Pi*t))*rand.Next(.62f,1.25f);
                    const V fork=origin+bend*(scale*.64f);
                    const V tip=fork+(dir+bend*.43f)*(.55f*scale);
                    const V span=dir*(.17f*scale);
                    m.Quad(origin-span,origin+span,fork+span,fork-span,tint,.2f+t*.14f);
                    m.Tri(fork+span,fork-span,tip,0xec9964,.23f);
                    m.Tri(fork,origin+bend*(scale*.42f),fork+leafAxis*(s*scale*.42f),tint,.14f);
                    if(rand.Next()<.058f)
                    {
                        const V dot=dir*std::min(.015f*h,.31f*scale);
                        const V l=leafAxis*Length(dot);
                        m.Quad(tip-dot,tip+l,tip+dot,tip-l,0xffbd6a,.65f);
                    }
                }
            p=q;
            width=w;
        }
    }
}

// A twisting crease runs along each blade. Paired strips share the midrib
// so the folded leaves catch the light at different angles in the current.
void Blade(Mesh& m,V base,V reach,V curl,float width,float phase,Color tint,int parts)
{
    const V across=Across(reach);
    const V normal=Unit(Cross(across,reach));
    int prev=0;
    for(int j=0;j<=parts;++j)
    {
        const float t=float(j)/parts;
        const float a=phase+2.3f*t+.26f*std::sin(12*t);
        const V span=across*std::cos(a)+normal*std::sin(a);
        const V n=normal*std::cos(a)-across*std::sin(a);
        const float w=width*(.055f+std::sin(Pi*t)*(.96f+.11f*std::cos(18*t+phase)));
        const V p=base+reach*t+curl*(t*t)+across*(width*t*std::sin(9*t+phase));
        const Color edge=Blend(0x102e36,tint,.24f+.76f*t);
        const int k=m.Add(p-span*w,Unit(n-span*.36f),edge);
        m.Add(p+n*(w*.37f),n,Blend(edge,0x90bb67,.26f));
        m.Add(p+span*w,Unit(n+span*.36f),edge);
        if(j)
            for(int l=0;l<2;++l)
            {
                m.Face(prev+l,prev+l+1,k+l);
                m.Face(k+l,prev+l+1,k+l+1);
            }
        prev=k;
    }
}

void Kelp(Mesh& m,TideRandom& rand,V root,float height)
{
    const auto first=m.vertices.size();
    const bool canopy=height>5.f;
    const Color tint=Blend(0x339681,0xb5ac50,rand.Next());
    for(int i=0;i<(canopy ? 3 : 10);++i)
    {
        const float phase=rand.Next(0,Pi*2), h=height*rand.Next(.53f,1.f);
        const V axis=Bearing(phase);
        if(!canopy)
        {
            Blade(m,root,(Up+axis*rand.Next(.17f,.77f))*h,(V(.24f,.06f,0)-Up*rand.Next(.05f,.54f))*h,
                .081f*h,phase,tint,9);
            continue;
        }
        V last=root;
        for(int j=1;j<=23;++j)
        {
            const float t=j/23.f;
            const V p=root+(Up*t+axis*(t*.16f)+V(.043f,.055f,0)*(std::sin(8*t+phase)-std::sin(phase))
                +V(.15f,.06f,0)*(t*t))*h;
            m.Tube(last,p,.041f,.038f,0x415d38,0,4);
            last=p;
            if(j<3) continue;
            const float azimuth=phase+j*2.64f;
            const V leaf=Bearing(azimuth);
            const float size=(.8f+.55f*std::sin(Pi*t))*rand.Next(.72f,1.12f);
            Blade(m,p,(leaf+Up*(.15f+t))*size,(V(.56f,.12f,0)-Up*.36f)*size,
                size*.155f,azimuth,Blend(0x1c5a55,tint,t),7);
        }
    }
    // Sway increases with stem height. Coincident leaf and stalk vertices stay together.
    for(auto i=first;i<m.vertices.size();++i)
        m.vertices[i].motion=std::clamp((m.vertices[i].p.z-root.z)*.047f,0.f,.55f);
}

void Garden(Mesh& m,TideRandom& rand,const Outcrop& rock)
{
    const V inward(0,rock.top.y>0 ? -1.f : 1.f,0);
    const float size=rand.Next(.62f,1.19f);
    const V base=rock.top-Up*.33f;
    const bool close=std::abs(base.y)<13.f;
    const float type=rand.Next();
    if(type<.27f)
    {
        const int family=static_cast<int>(rand.Next(0,3));
        for(int j=0;j<8;++j)
        {
            const V p=base+inward*(rock.radius*.65f)+V(rand.Next(-1,1),0,-rand.Next(.1f,1.37f));
            Shelf(m,p,size*rand.Next(.38f,.99f),family,rand.Next(0,2*Pi));
        }
    }
    else if(type<.64f)
    {
        const float a=rand.Next(.87f,2.07f);
        Fan(m,rand,base,Bearing(a),rand.Next(-.58f,.38f),size*rand.Next(1.52f,3.4f),
            close ? 12 : 7,type<.5f ? 0xd0563c : 0xbc3c51);
        Fan(m,rand,base+inward*.5f,Bearing(a+.72f),-.51f,size*1.41f,6,0xdc8044);
    }
    if(type>.64f || !close)
        Kelp(m,rand,base-inward*.63f,close ? rand.Next(3,5) : rand.Next(6,14));
    for(int j=0;j<3;++j)
        Kelp(m,rand,base+Bearing(j*2.3f)*rand.Next(.42f,1.1f),rand.Next(.56f,1.68f));
}

// Coral grows on the inner lip of the banks. Give a grove a common
// pigment and local seed, so rock scatter is independent of its details.
void Understory(Mesh& m,const Outcrop& rock)
{
    const V p=rock.top;
    if(std::abs(p.y)>14 || p.x<-12 || p.x>55) return;
    TideRandom rand{uint32_t((p.x+30)*1591)};
    const V inward(0,p.y>0 ? -1.f : 1.f,0);
    const V toe=p+inward*(rock.radius*.62f)-Up*.94f;
    if((p.x<15 && p.x>0) || rand.Next()<.28f)
    {
        const float h=rand.Next(1.93f,3.47f);
        Fan(m,rand,toe,Bearing(1.35f),-.21f,h,13,0xee683f);
        Fan(m,rand,toe+inward*.31f+V(.19f,0,-.4f),Bearing(1.98f),.62f,h*.68f,9,0xfa9e44);
    }
    for(int i=0;i<17;++i)
    {
        const V q=toe+V(rand.Next(-1.71f,1.71f),0,0)+inward*rand.Next(.3f,2.1f);
        const float r=rand.Next(.13f,.61f);
        const V base(q.x,q.y,Bed(q.x,q.y));
        m.Ball(base,{1.35f*r,r,.68f*r},Blend(0x304649,0x776f59,rand.Next()),0,7,4);
        if(i%4==0) Kelp(m,rand,base,r*2.37f);
    }
}

void ArcadeStone(Mesh& m,TideRandom& rand,const Arcade& span)
{
    const V face=Cross(Up,span.side);
    const float r=span.radius*.09f;
    for(int i : {0,Arcade::Count})
    {
        const V top=span.Seat(float(i));
        const V foot(top.x,top.y,-8);
        m.Tube(foot,top,1.42f*r,1.02f*r,0x495858,0,12);
        for(int j=0;j<12;++j)
        {
            const V d=Bearing(2*Pi*j/12);
            m.Tube(foot+d*r*1.33f,top+d*r,.11f*r,.085f*r,0x788676,0,6);
        }
        for(float z : {0.f,-.28f,-1.f,-1.17f})
            m.Tube(top+Up*r*(z-.13f),top+Up*r*z,1.34f*r,1.4f*r,0x787b68,0,12);
    }
    for(int i=0;i<Arcade::Count;++i)
    {
        if(!span.Intact(i)) continue;
        const bool key=i==Arcade::Count/2;
        const Color tint=Blend(0x4a5c59,0x9f987a,rand.Next());
        const float outer=key ? 1.35f : rand.Next(.82f,1.13f);
        // Bevels and a recessed limestone band follow both faces of each block.
        const float profile[][2]={{-.91f,-.83f},{-.72f,-1},{outer-.16f,-1},
            {outer,-.84f},{outer,.84f},{outer-.16f,1},{-.72f,1},{-.91f,.83f}};
        V front[8],back[8];
        for(int j=0;j<8;++j)
        {
            const V depth=face*(r*profile[j][1]);
            const float radial=span.radius+r*profile[j][0];
            front[j]=span.spring+span.Radial(i+.014f)*radial+depth;
            back[j]=span.spring+span.Radial(i+.986f)*radial+depth;
        }
        for(int j=0;j<8;++j)
        {
            const int k=(j+1)%8;
            m.Quad(front[j],front[k],back[k],back[j],j==3 ? 0x446553 : j%2 ? tint : 0x878875);
            if(j>0 && j<7)
            {
                m.Tri(front[0],front[j],front[k],0x28373a);
                m.Tri(back[0],back[k],back[j],0x28373a);
            }
        }
        const V p=span.Seat(i+.5f);
        const V d=span.Radial(i+.5f);
        const V center=p+face*r;
        m.Tube(center-d*r*.49f,center+d*r*.48f,r*.076f,r*.06f,key ? Brass : Bronze,key ? .9f : 0,6);
        if(i%4==1) m.Ring(center,face,.35f*r,.064f*r,0x916e49,0,18);
        if(i%3==0 && d.z>.32f) Kelp(m,rand,p+d*(outer*r-.08f),rand.Next(.76f,2.51f));
    }
}

void Relics(Mesh& m,TideRandom& rand)
{
    for(const Arcade& span : Ruins) ArcadeStone(m,rand,span);
    // A suspended plumb bob marks the meridian. Its fine chain and brass
    // collar are readable against the open water below the keystone.
    m.Tube(Meridian+Up*1.6f,Meridian+Up*7.5f,.085f,.14f,Bronze,0,10);
    for(int i=0;i<8;++i)
        m.Ring(Meridian+Up*(2.1f+i*.61f),Up,.19f,.06f,Brass,.28f,12);
    for(float side : {-1.f,1.f})
    {
        m.Tube(Meridian,Meridian+Up*(side*1.83f),.69f,0,Sun,3.1f,8);
        m.Ring(Meridian+Up*(side*.36f),Up,.91f,.08f,Bronze,.1f);
    }
    m.Ring(Meridian,Cross(Up,Ruins[0].side),1.18f,.076f,Brass,1.5f);
    // Broken trident. Fluted needle towers enclose a furnace-like lens.
    const V base=Spire-Up*3.3f;
    m.Tube(Spire-Up*13,base,2.46f,1.89f,0x436565,0,16);
    m.Tube(base,Spire-Up*1.41f,1.77f,.68f,Bronze,0,16);
    for(int i=0;i<3;++i)
    {
        const V d=Bearing(2*Pi*i/3);
        const V foot=Spire+d*4.4f-Up*13, tip=Spire+d*3.3f+Up*(5.f-i*.95f);
        const V axis=Unit(tip-foot);
        m.Tube(foot,tip,.73f,.35f,0x4d685e,0,8);
        m.Tube(tip-axis*.16f,tip+axis*.69f,.47f,0,Brass,.42f,8);
        m.Tube(foot-d*.72f,tip-d*.34f,.056f,.048f,Sun,1.44f,6);
        for(int j=0;j<4;++j)
            m.Ring(tip-axis*(.27f+j*.33f),axis,.44f,.06f,Bronze,0,18);
    }
    m.Ball(Spire,{.96f,.96f,1.68f},Sun,3.5f,24,16);
    for(int i=-5;i<=5;++i)
        m.Ring(Spire+Up*(i*.48f),Up,1.61f-.042f*i*i,.096f,i%2 ? Bronze : Brass,i%2 ? .12f : .85f);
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

void Observatory(Mesh& m, TideRandom& rand)
{
    constexpr float stepTop=-4.82f;
    for (int i=0;i<5;++i)
    {
        const float z=stepTop-.42f*i, r=1.55f+.6f*i;
        const V p=Lens+Up*z;
        m.Tube(p-Up*(i==4 ? 2.f : .42f),p,r+.15f,r,Enamel,0,16);
        m.Ring(p,Up,r,.076f,Brass,.31f,32,5);
        for (int j=0;j<8;++j)
        {
            const V d=Bearing(j*Pi/4);
            m.Tube(p+d*r,p+d*(r+.47f),.048f,.048f,Sun,1.55f,5);
        }
    }
    for (int i=0;i<16;++i)
    {
        const V d=Bearing(i*Pi/8);
        if (i%3==0)
            Fan(m,rand,Lens+d*2.73f-Up*5.72f,Cross(d,Up),.24f,1.65f,5,0xff7842);
        else
            Shelf(m,Lens+d*3.38f-Up*5.98f,.91f,i%3,rand.Next(0,Pi*2));
    }
    m.Tube(Lens-Up*4.85f,Lens-Up*3.08f,1.45f,.56f,Bronze,0,16);
    m.Tube(Lens-Up*3.08f,Lens-Up*2.4f,.56f,.18f,Brass,.3f,16);
    for (float z : {-4.6f,-4.25f,-3.9f,-3.55f,-3.2f})
        m.Ring(Lens+Up*z,Up,.6f+(-3.08f-z)*.5f,.07f,Sun,1.3f,25,5);
    for (const Arc& arc:Layout().arcs) Dial(m,arc);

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
    m.Ring(Lens,Up,1.25f,.067f,Sun,2.8f,28,6);
    m.Ring(Lens,V(1,0,.19f),1.76f,.034f,Sun,1.4f,40,5);
}
}

void BuildReef(Mesh& m)
{
    TideRandom rand{82615};
    Sand(m);
    Observatory(m,rand);
    Relics(m,rand);
    for (const Outcrop& rock : Layout().rocks)
    {
        Basalt(m,rand,rock);
        if (std::abs(rock.top.y)<24 && rock.top.x>=-27 && rock.top.x<=67 && rock.top.z<5)
            Garden(m,rand,rock);
        Understory(m,rock);
    }
    for(V p : {V(6,-10,0),V(8,11,0),V(16,14,0),V(20,-14,0),V(38,-16,0),V(43,17,0)})
        for(int i=0;i<4;++i)
        {
            const V q=p+Bearing(i*1.65f)*rand.Next(.65f,2.3f);
            Kelp(m,rand,{q.x,q.y,Bed(q.x,q.y)-.12f},rand.Next(8,18));
        }
    for (int i=0;i<400;++i)
    {
        const float x=rand.Next(-24,68),y=rand.Next(-26,26);
        const float r=rand.Next(.075f,.59f);
        const V p(x,y,Bed(x,y)-.06f);
        m.Ball(p,V(r*1.23f,r,r*.55f),i%3 ? 0x426d7b : 0x5e818d,0,6,3);
        if (std::abs(y)>3.3f && i%6==0)
            Kelp(m,rand,p,r*3.72f);
    }
}

V ResolveReef(V p, float radius)
{
    const ReefLayout& layout=Layout();
    for (int pass=0;pass<4;++pass)
    {
        const V before=p;
        auto clearPillar=[&](V top,float r)
        {
            if (p.z>=top.z+radius) return;
            const V away(p.x-top.x,p.y-top.y,0);
            const float distanceSq=Dot(away,away);
            if (distanceSq>=(r+radius)*(r+radius)) return;
            const float distance=std::sqrt(distanceSq);
            const float lift=top.z+radius-p.z;
            if (distance<.0001f || lift<=r+radius-distance)
                p.z=top.z+radius;
            else
                p=p+away*((r+radius-distance)/distance);
        };
        for (const Outcrop& rock:layout.rocks) clearPillar(rock.top,rock.radius);
        auto clearSpar=[&](const Capsule& spar)
        {
            const V s=spar.b-spar.a;
            const float t=std::clamp(Dot(p-spar.a,s)/Dot(s,s),0.f,1.f);
            const V offset=p-(spar.a+s*t);
            const float clearance=spar.radius+radius;
            if (Dot(offset,offset)>=clearance*clearance) return;
            const float dist=Length(offset);
            p=p+(dist>.0001f ? offset/dist : Across(s))*(clearance-dist);
        };
        for (const Capsule& spar:layout.architecture) clearSpar(spar);
        if (Length(p-Lens)<12.f+radius)
        {
            for (int i=0;i<5;++i)
                clearPillar(Lens-Up*(4.82f+.42f*i),1.7f+.6f*i);
            for (const Capsule& spar:layout.spars) clearSpar(spar);
        }
        p.z=std::max(p.z,Bed(p.x,p.y)+radius);
        if (Length(p-before)<.0001f) break;
    }
    return p;
}
}
