#include "SeaMesh.h"

namespace Sea
{
void Mesh::Ball(V center,V r,Color col,float glow,int sides,int rings)
{
    const int base=int(vertices.size());
    for(int j=0;j<=rings;++j)
    {
        const float angle=Pi*(float(j)/rings-.5f);
        const float h=std::cos(angle);
        for(int i=0;i<sides;++i)
        {
            const float u=2*Pi*i/sides;
            const V n(h*std::cos(u),h*std::sin(u),std::sin(angle));
            Add(center+V(n.x*r.x,n.y*r.y,n.z*r.z),
                Unit(V(n.x/std::max(.0001f,r.x),n.y/std::max(.0001f,r.y),n.z/std::max(.0001f,r.z))),col,glow);
            if(!j) continue;
            int a=base+(j-1)*sides+i, b=base+(j-1)*sides+(i+1)%sides;
            if(j>1) Face(a,b,a+sides);
            if(j<rings) Face(a+sides,b,b+sides);
        }
    }
}

void Mesh::Tube(V from,V to,float r0,float r1,Color col,float glow,int sides)
{
    float len=Length(to-from);
    if(len<.00001f) return;
    V axis=(to-from)/len, u=Across(axis), v=Cross(axis,u);
    int start=int(vertices.size());
    for(int i=0;i<sides;++i)
    {
        const float a=2*Pi*i/sides;
        V radial=u*std::cos(a)+v*std::sin(a), n=Unit(radial+axis*((r0-r1)/len));
        Add(from+radial*r0,n,col,glow);
        Add(to+radial*r1,n,col,glow);
    }
    for(int i=0;i<sides;++i)
    {
        int a=start+2*i,b=start+2*((i+1)%sides);
        if(r0>0) Face(a,b,a+1);
        if(r1>0) Face(a+1,b,b+1);
    }
    for(int end=0;end<2;++end)
    {
        if((end?r1:r0)<=0.f) continue;
        int cap=int(vertices.size());
        for(int i=0;i<sides;++i)
            Add(vertices[start+2*i+end].p,end?axis:-axis,col,glow);
        for(int i=1;i<sides-1;++i)
            Face(cap,cap+i+1-end,cap+i+end);
    }
}

void Mesh::Ring(V center,V normal,float radius,float thickness,Color col,float glow,int segments,int sides)
{
    V axis=Unit(normal),u=Across(axis),v=Cross(axis,u);
    int base=int(vertices.size());
    for(int i=0;i<segments;++i)
    {
        float t=2*Pi*i/segments;
        V radial=u*std::cos(t)+v*std::sin(t);
        for(int j=0;j<sides;++j)
        {
            float a=2*Pi*j/sides;
            V n=radial*std::cos(a)+axis*std::sin(a);
            Add(center+radial*radius+n*thickness,n,col,glow);
            int a0=base+i*sides, b0=base+((i+1)%segments)*sides, k=(j+1)%sides;
            Face(a0+j,b0+j,a0+k); Face(a0+k,b0+j,b0+k);
        }
    }
}
void Mesh::Path(const std::vector<V>& points,float radius,Color col,float glow,int sides)
{
    for(size_t i=1;i<points.size();++i) Tube(points[i-1],points[i],radius,radius,col,glow,sides);
}
}
