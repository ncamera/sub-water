#include "Garden.h"
#include "Reef.h"

namespace Sea
{
namespace
{
V Around(float a) { return V(std::cos(a),std::sin(a),0); }

// Three rails form a twisted, keeled blade. Each margin sees a different
// normal, so the blade turns from a dark silhouette to a lit strip as it rolls.
void Fold(Mesh& mesh,int row,V center,V tangent,V across,float width,Color tint,Color mid,float glow)
{
    const V normal=Unit(Cross(across,tangent));
    const V ridge=normal*(.36f*width);
    const int k=mesh.Add(center-across*width,Unit(normal-across*.45f),tint,glow);
    mesh.Add(center+ridge,normal,mid,glow*1.4f);
    mesh.Add(center+across*width,Unit(normal+across*.45f),tint,glow);
    if(!row) return;
    for(int a=k;a<k+2;++a)
    {
        mesh.Face(a-3,a-2,a);
        mesh.Face(a,a-2,a+1);
    }
}

Color Pigment(Color from,Color to,float t)
{
    Color c=0;
    for(int shift:{0,8,16})
    {
        const float a=float((from>>shift)&255);
        const float b=float((to>>shift)&255);
        c|=Color(a+(b-a)*t+.5f)<<shift;
    }
    return c;
}

void Leaf(Mesh& mesh,const Plant& plant,int index,float t)
{
    const auto& joint=plant.nodes[index];
    const V rise=Unit(joint.p-plant.nodes[index-1].p);
    const float turn=plant.seed+2.398f*index;
    const V radial=Around(turn);
    const V crosswise=Around(turn+Pi*.5f);
    const float pulse=joint.tension;
    // A single colony shares a hue and a curl. Individual blades vary by age.
    const float family=std::sin(plant.seed*2.81f);
    const bool wine=family<-.68f;
    const float age=.5f+.5f*std::sin(index*2.24f+.76f*plant.seed);
    const float size=plant.size*(.69f+.86f*age)*(1-.33f*pulse);
    const float flutter=t*2.26f+plant.seed+.9f*index;
    const float breadth=.124f+.085f*(1+std::cos(plant.seed*1.63f+.67f*index));
    const float bend=.71f+.29f*std::sin(plant.seed+index);
    const float reach=1.67f-.98f*pulse;
    const Color deep=wine?0x461b34:0x093747;
    const Color moss=wine?0x963a30:family>.54f?0x647137:0x195e53;
    const Color tip=wine?0xe1693d:family>.17f?0xd59b39:0x73a682;
    // Use one tangent plane for the whole blade. A row passing through the
    // hull center must never flip onto the opposite side from its neighbor.
    const V outward=Unit(joint.p-plant.hull);
    constexpr int Cuts=11;
    for(int j=0;j<=Cuts;++j)
    {
        const float u=float(j)/Cuts;
        const float phase=flutter-4.67f*u;
        const float roll=.46f*std::sin(phase)+1.36f*u-.63f+.4f*std::cos(11*u+turn);
        const float droop=wine?.53f:.29f;
        const float arc=Pi*(1-.25f*bend)*u;
        const float h=(.3f+1.19f*pulse)*u+bend*std::sin(arc)+.12f*u*std::sin(phase)-droop*u*u;
        const float run=reach*(u+.095f*std::sin(u*Pi))-(wine?.34f:.13f)*u*u*u;
        const V local=radial*run+rise*h+crosswise*(.23f*u*std::cos(phase));
        const V tangent=Unit(radial*(reach*(1+.298f*std::cos(Pi*u))-(wine?1.02f:.39f)*u*u)+
            rise*(.3f+1.19f*pulse+bend*Pi*(1-.25f*bend)*std::cos(arc)-2*droop*u));
        const V across=Unit(crosswise*std::cos(roll)+Cross(crosswise,tangent)*std::sin(roll));
        const float ripple=1+.126f*std::sin(18*u+turn)+.09f*std::cos(26*u+plant.seed);
        const float width=.008f+breadth*std::sin(Pi*u)*(.81f+.35f*u)*ripple;
        V p=joint.p+local*size;
        // Push the midrib, never the individual margins, out of the local
        // pressure field. Keep the base of the blade attached at the joint.
        const float clearance=1.97f+width*size;
        if(j) p=p+outward*std::max(0.f,clearance-Dot(p-plant.hull,outward));
        const Color side=Pigment(deep,moss,.27f+.69f*u);
        const Color vein=Pigment(moss,tip,.13f+u*u*.83f);
        Fold(mesh,j,p,tangent,across,width*size,side,vein,.028f+.052f*u+.19f*pulse);
        for(size_t k=mesh.vertices.size()-3;k<mesh.vertices.size();++k) mesh.vertices[k].motion=2+u;
    }
}

// The shell stays open while filtering. A disturbance pulls the vanes in
// toward the seed, leaving a small empty husk once it has been gathered.
void Lantern(Mesh& mesh,const Plant& plant,float t)
{
    const auto& tip=plant.nodes[Plant::Links];
    const V axis=Unit(tip.p-plant.nodes[Plant::Links-1].p);
    const V x=Unit(Cross(axis,V(1,.31f,.06f))),y=Cross(axis,x);
    const float pulse=tip.tension;
    const bool alive=plant.life.Alive();
    const bool star=plant.life.id%3==0 || plant.life.id%7==0;
    const int petals=star?8:5;
    const float scale=plant.size*(alive?1.f:.47f);
    const float breath=.5f+.5f*std::sin(t*2.23f+plant.seed);
    if(alive)
    {
        const float r=scale*((star?.24f:.148f)+.02f*breath);
        mesh.Ball(tip.p,V(r,r,r*(star?.74f:1.98f)),star?0xf49d28:0xfd3318,
            .68f+.46f*breath+1.75f*pulse,10,6);
    }
    for(int i=0;i<petals;++i)
    {
        const float a=i*(2*Pi/petals)+plant.seed;
        const float height=(star?.32f:.83f)+.17f*std::sin(3.7f*i+plant.seed);
        const float span=(alive?.47f:.75f)-.24f*pulse+.063f*breath;
        for(int j=0;j<=8;++j)
        {
            const float u=.125f*j;
            const float theta=a+1.18f*u+.16f*std::cos(t+u*2+plant.seed);
            const V radial=x*std::cos(theta)+y*std::sin(theta);
            const V edge=Cross(axis,radial);
            const float arc=std::sin(u*Pi);
            const float radius=star ? .033f+u*(1.07f-.56f*pulse)+.15f*arc
                : .036f+span*arc*(1.16f-.39f*u)+u*u*.11f;
            const float z=height*(u*2-1)+(star?.29f*std::sin(u*4.f)+.32f*pulse*u:0);
            const V p=tip.p+(axis*z+radial*radius)*scale;
            const V tangent=Unit(axis*(height*2)+radial*(span*Pi*std::cos(u*Pi)));
            Fold(mesh,j,p,tangent,edge,scale*(.016f+(star?.18f:.081f)*arc),
                alive ? (star?0x713433:0x0d484a) : 0x254947,j>=6 ? 0xc49a40 : star?0xea8042:0x678853,
                alive?.07f+u*.13f+.48f*pulse:.04f);
        }
    }
}
}

Garden::Garden()
{
    struct Bud { V heart; float size; bool hanging=false; };
    const Bud buds[]={
        {{3.35f,-2.4f,.10f},.95f}, {{5,-4.1f,2.5f},1.28f}, {{8,-5.4f,1.1f},.91f},
        {{-.5f,-5.1f,3.65f},1.14f}, {{1,-6.1f,2.1f},.68f,true}, {{2,-4.6f,5.35f},.93f,true},
        {{-.8f,-4.7f,2.51f},.63f,true}, {{1,-7.3f,4.7f},1.18f},
        {{-.7f,5.4f,-1.01f},1.07f}, {{1.2f,4.2f,-.15f},.83f}, {{5,5.6f,2.14f},1.39f},
        {{5.9f,3.7f,-1.42f},.74f},{{8.3f,6.1f,1.48f},.92f},{{11.5f,7.2f,3.6f},1.38f},
        {{-4.1f,4.85f,.09f},.96f}, {{-4.9f,-4.83f,-1.11f},.72f},
        {{-8.3f,7.8f,2.4f},1.26f}, {{-13.2f,-4.2f,.5f},1.12f},
        {{12,-3.7f,-1.2f},1.06f}, {{13,-6.8f,3.41f},.89f}, {{9,9,6.4f},1.27f},
        {{17,8.3f,1.41f},1.28f}, {{26,10.6f,3.51f},.97f}, {{30,-5.7f,.65f},1.43f},
        {{34,-9,2.6f},1.44f}, {{39,-3,3.14f},1.13f}, {{48,-16.3f,4.62f},1.24f},
        {{50,-14.6f,.48f},.86f}, {{51.5f,-3.9f,4.87f},1.55f},
        {{51,5.1f,2.8f},1.27f}, {{56.59f,9.5f,6.19f},1.18f}, {{59.3f,18.7f,4.98f},1.36f}
    };
    uint32_t id=1000;
    for(const Bud& bud:buds)
    {
        Plant plant;
        plant.life.id=++id;
        plant.seed=2.4f*(id-1000);
        plant.size=bud.size;
        plant.axis=Unit(Around(plant.seed)*.12f+V(0,0,bud.hanging?-1.f:1.f));
        const float depth=Occlusion(bud.heart,-plant.axis,24);
        if(depth<2.2f || depth>=24 || Length(ResolveReef(bud.heart,bud.size*.7f)-bud.heart)>.001f) continue;
        plant.segment=(depth+.12f)/Plant::Links;
        plant.anchor=bud.heart-plant.axis*(depth+.12f);
        for(int i=0;i<=Plant::Links;++i)
        {
            auto& n=plant.nodes[i];
            n.last=n.p=plant.anchor+plant.axis*(plant.segment*i);
        }
        plant.life.position=plant.nodes[Plant::Links].p;
        plants.push_back(plant);
    }
}

void Garden::Tick(const Stimulus& s)
{
    constexpr float dt=1.f/60;
    time+=dt*(s.calm?.29f:1.f);
    for(Plant& plant:plants)
    {
        plant.hull=s.hull;
        const bool hit=s.Hit(plant.life.position,plant.wave);
        plant.alarm=hit?1.f:plant.alarm*.946f;
        const float speed=Length(s.velocity);
        float priorContact=0;
        for(int i=1;i<=Plant::Links;++i)
        {
            auto& n=plant.nodes[i];
            const float u=i/float(Plant::Links);
            const V away=n.p-s.hull;
            const float d=Length(away);
            const float nearHull=std::clamp((5.2f-d)/2.65f,0.f,1.f);
            const float phase=plant.seed+time*1.39f-u*2.68f;
            const V sway=V(std::sin(phase),std::cos(.71f*phase),0)*(s.calm?.21f:1.f);
            // The seed senses sound. Closure travels toward the holdfast one
            // joint at a time. A local touch can also fold the next leaf up.
            const float signal=i==Plant::Links?plant.alarm:plant.nodes[i+1].tension*.96f;
            // Only direct contact travels upward. Feeding the smoothed
            // tension back in both directions would keep a released pair shut.
            const float tension=std::max({nearHull,signal,priorContact*.88f});
            priorContact=nearHull;
            n.tension+=(tension-n.tension)*(tension>n.tension?.19f:.081f);
            const V rest=plant.anchor+plant.axis*(i*plant.segment);
            const V drag=(n.p-n.last)*.952f;
            const V flow=sway*(2.5f+5.7f*u)+plant.axis*2.34f;
            const V wake=(Unit(away)*(12+1.7f*speed)+s.velocity*2.2f)*nearHull*nearHull;
            const V force=flow+wake+(rest-n.p)*11.7f+Around(plant.seed)*plant.alarm*28;
            n.last=n.p;
            n.p=n.p+drag+force*(dt*dt);
        }
        // The holdfast never moves. Project the free links onto their lengths
        // and out of the pressure hull, giving the pod extra room at the tip.
        for(int pass=0;pass<8;++pass)
        {
            for(int i=1;i<=Plant::Links;++i)
            {
                V& a=plant.nodes[i-1].p;
                V& b=plant.nodes[i].p;
                const V axis=b-a;
                const float len=Length(axis);
                const V correction=(len>.0001f?axis/len:plant.axis)*(len-plant.segment);
                if(i!=1) a=a+correction*.5f;
                b=b-correction*(i==1?1.f:.5f);
                const float clearance=2.02f+(i==Plant::Links?.56f*plant.size:0);
                const V gap=b-s.hull;
                if(Dot(gap,gap)<clearance*clearance)
                    b=s.hull+(Length(gap)>.0001f?Unit(gap):Around(plant.seed))*clearance;
            }
        }
        plant.life.position=plant.nodes[Plant::Links].p;
    }
}

void Garden::Draw(Mesh& m) const
{
    for(const Plant& plant:plants)
    {
        const int start=int(m.vertices.size());
        for(int i=0;i<=Plant::Links;++i)
        {
            const V p=plant.nodes[i].p;
            const V axis=Unit(p-plant.nodes[i?i-1:1].p)*(i?1.f:-1.f);
            const V x=Unit(Cross(axis,V(1,.31f,.06f))),y=Cross(axis,x);
            const float r=plant.size*(.098f-.007f*i);
            for(int k=0;k<5;++k)
            {
                const V n=x*std::cos(k*2*Pi/5)+y*std::sin(k*2*Pi/5);
                m.Add(p+n*r,n,k%2?0x173a43:0x556b37,.061f);
                if(!i) continue;
                const int a=start+(i-1)*5+k,b=start+(i-1)*5+(k+1)%5;
                m.Face(a,b,a+5);
                m.Face(a+5,b,b+5);
            }
        }
        for(int i=1;i<Plant::Links;++i) Leaf(m,plant,i,time);
        Lantern(m,plant,time);
    }
}
}
