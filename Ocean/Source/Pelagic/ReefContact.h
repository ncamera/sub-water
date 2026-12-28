#pragma once

#include "SeaMesh.h"

namespace Sea
{
// The index owns just the positions. Rendering can release its CPU buffers
// after upload. Query both faces so fine perforated surfaces stop the camera.
class ReefContact
{
    struct Triangle
    {
        V a,b,c;
        float motion;
    };
    struct Bounds
    {
        V low{1e6f,1e6f,1e6f}, high{-1e6f,-1e6f,-1e6f};
        void Include(V p)
        {
            low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)};
            high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)};
        }
        bool Near(V p,float radius) const
        {
            const V q(std::clamp(p.x,low.x,high.x),std::clamp(p.y,low.y,high.y),std::clamp(p.z,low.z,high.z));
            return Dot(p-q,p-q)<radius*radius;
        }
        bool Hit(V p,V inv,float range) const
        {
            const V a=low-p,b=high-p;
            auto slab=[&](float l,float h,float i,float& enter)
            {
                enter=std::max(enter,std::min(l*i,h*i));
                range=std::min(range,std::max(l*i,h*i));
                return enter<=range;
            };
            float start=0;
            return slab(a.x,b.x,inv.x,start) && slab(a.y,b.y,inv.y,start) && slab(a.z,b.z,inv.z,start);
        }
    };
    // Depth-first nodes with an escape index let both traversals skip entire
    // subtrees without maintaining a stack or allocating memory during flight.
    struct Node
    {
        Bounds box;
        int escape,begin,end;
    };
    std::vector<Node> nodes;
    std::vector<Triangle> faces;

    void Split(int begin,int end)
    {
        Bounds box;
        float sway=0;
        for(int i=begin;i<end;++i)
        {
            const Triangle& f=faces[i];
            box.Include(f.a);
            box.Include(f.b);
            box.Include(f.c);
            sway=std::max(sway,f.motion);
        }
        const V span=box.high-box.low, margin(sway,sway,sway);
        box.low=box.low-margin;
        box.high=box.high+margin;
        const int index=int(nodes.size());
        nodes.push_back({box,index+1,begin,end});
        if(end-begin<=10) return;
        const int mid=(begin+end)/2;
        const int axis=span.x>span.y ? (span.x>span.z ? 0 : 2) : (span.y>span.z ? 1 : 2);
        auto center=[axis](const Triangle& t)
        {
            const V v=t.a+t.b+t.c;
            return axis==0 ? v.x : axis==1 ? v.y : v.z;
        };
        std::nth_element(faces.begin()+begin,faces.begin()+mid,faces.begin()+end,
            [&](const Triangle& a,const Triangle& b){return center(a)<center(b);});
        Split(begin,mid);
        Split(mid,end);
        nodes[index].escape=int(nodes.size());
        nodes[index].end=begin;
    }

    static V Closest(V p,const Triangle& t)
    {
        // Voronoi regions of the three vertices, three edges and interior.
        const V ab=t.b-t.a,ac=t.c-t.a;
        const float d1=Dot(ab,p-t.a),d2=Dot(ac,p-t.a);
        if(d1<=0 && d2<=0) return t.a;
        const float d3=Dot(ab,p-t.b),d4=Dot(ac,p-t.b);
        if(d3>=0 && d4<=d3) return t.b;
        const float vc=d1*d4-d3*d2;
        if(vc<=0 && d1>=0 && d3<=0 && d1>d3) return t.a+ab*(d1/(d1-d3));
        const float d5=Dot(ab,p-t.c),d6=Dot(ac,p-t.c);
        if(d6>=0 && d5<=d6) return t.c;
        const float vb=d5*d2-d1*d6;
        if(vb<=0 && d2>=0 && d6<=0 && d2>d6) return t.a+ac*(d2/(d2-d6));
        const float va=d3*d6-d5*d4;
        const float q=d4-d3,r=d5-d6;
        if(va<=0 && q>=0 && r>=0 && q+r>0) return t.b+(t.c-t.b)*(q/(q+r));
        return t.a+(ab*vb+ac*vc)/std::max(1.e-25f,va+vb+vc);
    }

public:
    explicit ReefContact(const Mesh& m)
    {
        faces.reserve(m.indices.size()/3);
        for(size_t i=0;i<m.indices.size();i+=3)
        {
            const Vertex& a=m.vertices[m.indices[i]];
            const Vertex& b=m.vertices[m.indices[i+1]];
            const Vertex& c=m.vertices[m.indices[i+2]];
            faces.push_back({a.p,b.p,c.p,1.2f*std::max({a.motion,b.motion,c.motion})});
        }
        nodes.reserve(faces.size()/3);
        Split(0,int(faces.size()));
    }

    V Correction(V p,float radius) const
    {
        V delta;
        float depth=0;
        for(int i=0;i<int(nodes.size());)
        {
            const Node& n=nodes[i++];
            if(!n.box.Near(p,radius-depth)) { i=n.escape; continue; }
            for(int j=n.begin;j<n.end;++j)
            {
                const Triangle& f=faces[j];
                const V d=p-Closest(p,f);
                const float r=radius+f.motion;
                if(Dot(d,d)>=(r-depth)*(r-depth)) continue;
                const float dist=Length(d);
                if(dist>=r-depth) continue;
                depth=r-dist;
                delta=(dist>1.e-6f ? d/dist : Unit(Cross(f.b-f.a,f.c-f.a)))*depth;
            }
        }
        return delta;
    }

    float Distance(V p,V dir,float range) const
    {
        auto inv=[](float s){return std::abs(s)>1.e-12f ? 1.f/s : 1.e16f;};
        const V inverse(inv(dir.x),inv(dir.y),inv(dir.z));
        for(int i=0;i<int(nodes.size());)
        {
            const Node& n=nodes[i++];
            if(!n.box.Hit(p,inverse,range)) { i=n.escape; continue; }
            for(int j=n.begin;j<n.end;++j)
            {
                const Triangle& f=faces[j];
                const V e=f.b-f.a,g=f.c-f.a,h=Cross(dir,g);
                const float det=Dot(e,h);
                if(std::abs(det)<1.e-10f) continue;
                const V s=p-f.a;
                const float u=Dot(s,h)/det;
                if(u<0 || u>1) continue;
                const V q=Cross(s,e);
                const float v=Dot(dir,q)/det;
                if(v<0 || u+v>1) continue;
                const float t=Dot(g,q)/det;
                if(t>1.e-5f && t<range) range=t;
            }
        }
        return range;
    }
};
}
