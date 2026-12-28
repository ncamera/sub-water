#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Metres, X forward, Y starboard, Z up. Convert to Unreal units at the scene boundary.
namespace Sea
{
constexpr float Pi = 3.14159265358979323846f;
using Color = uint32_t;

struct V
{
    float x = 0, y = 0, z = 0;
    V() = default;
    V(float a, float b, float c) : x(a), y(b), z(c) {}
    V operator+(V b) const { return {x+b.x, y+b.y, z+b.z}; }
    V operator-(V b) const { return {x-b.x, y-b.y, z-b.z}; }
    V operator-() const { return {-x,-y,-z}; }
    V operator*(float k) const { return {x*k,y*k,z*k}; }
    V operator/(float k) const { return *this * (1.f/k); }
};
inline V operator*(float k, V v) { return v*k; }
inline float Dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V Cross(V a, V b) { return {a.y*b.z-b.y*a.z, a.z*b.x-b.z*a.x, a.x*b.y-b.x*a.y}; }
inline float Length(V v) { return std::sqrt(Dot(v,v)); }
inline V Unit(V v) { return v/std::max(1.e-8f,Length(v)); }
inline V Across(V v) { return Unit(Cross(v, std::abs(v.z)>.9f ? V(0,1,0) : V(0,0,1))); }

struct Vertex { V p, n; Color rgb; float glow; float motion=0; };
struct Mesh
{
    std::vector<Vertex> vertices;
    std::vector<int> indices;
    std::vector<V> pivots; // Optional shared deformation origin per vertex.
    int Add(V p, V n, Color col, float glow=0)
    {
        vertices.push_back({p,n,col,glow});
        return int(vertices.size())-1;
    }
    void Face(int a,int b,int c)
    {
        indices.push_back(a); indices.push_back(b); indices.push_back(c);
    }
    void Tri(V a,V b,V c,Color col,float glow=0)
    {
        V n=Unit(Cross(b-a,c-a));
        int i=Add(a,n,col,glow);
        Add(b,n,col,glow); Add(c,n,col,glow);
        Face(i,i+1,i+2);
    }
    void Quad(V a,V b,V c,V d,Color col,float glow=0)
    {
        V n=Unit(Cross(c-a,d-b));
        int i=Add(a,n,col,glow);
        Add(b,n,col,glow); Add(c,n,col,glow); Add(d,n,col,glow);
        Face(i,i+1,i+2); Face(i,i+2,i+3);
    }
    void Ball(V center,V radii,Color col,float glow=0,int sides=12,int rings=8);
    void Tube(V from,V to,float r0,float r1,Color col,float glow=0,int sides=8);
    void Ring(V center,V normal,float radius,float thickness,Color col,float glow=0,int segments=40,int sides=6);
    void Path(const std::vector<V>& points,float radius,Color col,float glow=0,int sides=6);
};
}
