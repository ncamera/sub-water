#include "../Shaders/Water.ush"

cbuffer Frame : register(b0)
{
    float4 Eye, Forward, Right, Up, Hull, Aim, RayCenter, State;
};

struct Sample
{
    float4 clip : SV_POSITION;
    float3 world : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float3 color : TEXCOORD2;
    float glow : TEXCOORD3;
    nointerpolation float part : TEXCOORD4;
    float3 local : TEXCOORD5;
};

Sample VS(float3 p : POSITION, float3 n : NORMAL, uint rgb : COLOR, float4 info : TEXCOORD)
{
    Sample o;
    PelagicWater water=(PelagicWater)0;
    o.local = info.z == 4 ? float3(info.y, info.w, 0) : p;
    p += water.Drift(p, info.z, State.x, info.y, State.x, Aim.xyz, float3(0,1,0), 0, Hull.xyz, float4(0,0,0,100), 0);
    if (info.z == 3) p += RayCenter.xyz;
    if (info.z == 1) p += Hull.xyz;
    float3 d = p - Eye.xyz;
    float z = dot(d, Forward.xyz);
    o.clip = float4(dot(d, Right.xyz), dot(d, Up.xyz), z - .06, z);
    o.world = p;
    o.normal = n;
    o.color = float3(rgb >> 16, (rgb >> 8) & 255, rgb & 255) / 255.;
    o.glow = info.x;
    o.part = info.z;
    return o;
}

float4 PS(Sample s) : SV_TARGET
{
    PelagicWater water=(PelagicWater)0;
    float3 x = water.Shade(s.world, Eye.xyz, s.normal, s.color, float2(s.glow,s.part),
        State, Hull, Aim, float4(0,0,0,100), float3(1,2,0), float3(29,5,0), float2(1,1), 1, s.local);
    float3 mapped = saturate(x * (2.51*x + .03) / (x * (2.43*x + .59) + .14));
    return float4(pow(mapped, 1./2.2), 1);
}
