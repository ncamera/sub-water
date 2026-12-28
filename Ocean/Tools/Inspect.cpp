// Hardware-only native rendering diagnostic. No editor, swapchain, HUD or presentation.
#define NOMINMAX
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include "Dive.h"

using Microsoft::WRL::ComPtr;
using namespace Sea;

void Check(HRESULT hr, const char* operation)
{
    if (FAILED(hr))
    {
        std::fprintf(stderr,"%s failed (0x%08lx)\n",operation,hr);
        throw std::runtime_error("Inspection stopped.");
    }
}
#define TRY(expr) Check((expr),#expr)

ComPtr<ID3DBlob> Compile(const wchar_t* path, const char* entry, const char* target)
{
    ComPtr<ID3DBlob> code, messages;
    HRESULT hr=D3DCompileFromFile(path,nullptr,D3D_COMPILE_STANDARD_FILE_INCLUDE,entry,target,
        D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&messages);
    if (messages) std::fprintf(stderr,"%s\n",static_cast<char*>(messages->GetBufferPointer()));
    TRY(hr);
    return code;
}

void Png(const wchar_t* name, UINT w, UINT h, D3D11_MAPPED_SUBRESOURCE pixels)
{
    ComPtr<IWICImagingFactory> factory;
    TRY(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
    ComPtr<IWICStream> stream;
    TRY(factory->CreateStream(&stream));
    TRY(stream->InitializeFromFilename(name,GENERIC_WRITE));
    ComPtr<IWICBitmapEncoder> enc;
    TRY(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&enc));
    TRY(enc->Initialize(stream.Get(),WICBitmapEncoderNoCache));
    ComPtr<IWICBitmapFrameEncode> frame;
    TRY(enc->CreateNewFrame(&frame,nullptr));
    TRY(frame->Initialize(nullptr));
    TRY(frame->SetSize(w,h));
    auto format=GUID_WICPixelFormat32bppBGRA;
    TRY(frame->SetPixelFormat(&format));
    if (format!=GUID_WICPixelFormat32bppBGRA) throw std::runtime_error("Unsupported PNG pixel format.");
    TRY(frame->WritePixels(h,pixels.RowPitch,h*pixels.RowPitch,static_cast<BYTE*>(pixels.pData)));
    TRY(frame->Commit());
    TRY(enc->Commit());
}

struct InspectionVertex { Vertex v; float part; V pivot; };
struct Float4 { V v; float w=0; };
struct Interval { ComPtr<ID3D11Query> begin,end; };

int wmain(int argc,wchar_t** argv) try
{
    if (argc!=5) throw std::runtime_error("Expected shader path, width, height and time.");
    const UINT w=_wtoi(argv[2]), h=_wtoi(argv[3]);
    Dive dive;
    dive.age=static_cast<float>(_wtof(argv[4]));
    TRY(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
    ComPtr<IDXGIFactory6> factory;
    TRY(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
    ComPtr<IDXGIAdapter1> adapter;
    TRY(factory->EnumAdapterByGpuPreference(0,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,IID_PPV_ARGS(&adapter)));
    DXGI_ADAPTER_DESC1 gpu{};
    TRY(adapter->GetDesc1(&gpu));
    if (gpu.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) throw std::runtime_error("A hardware adapter is required.");
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> c;
    TRY(D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&c));

    auto tex=[&](DXGI_FORMAT format, UINT flags, bool staging=false)
    {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=w; desc.Height=h; desc.ArraySize=desc.MipLevels=desc.SampleDesc.Count=1;
        desc.Format=format; desc.BindFlags=flags;
        if (staging) { desc.Usage=D3D11_USAGE_STAGING; desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ; }
        ComPtr<ID3D11Texture2D> result;
        TRY(device->CreateTexture2D(&desc,nullptr,&result));
        return result;
    };
    auto color=tex(DXGI_FORMAT_B8G8R8A8_UNORM,D3D11_BIND_RENDER_TARGET);
    auto depth=tex(DXGI_FORMAT_D32_FLOAT,D3D11_BIND_DEPTH_STENCIL);
    auto read=tex(DXGI_FORMAT_B8G8R8A8_UNORM,0,true);
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11DepthStencilView> dsv;
    TRY(device->CreateRenderTargetView(color.Get(),nullptr,&rtv));
    TRY(device->CreateDepthStencilView(depth.Get(),nullptr,&dsv));
    c->OMSetRenderTargets(1,rtv.GetAddressOf(),dsv.Get());
    D3D11_VIEWPORT viewport{0,0,float(w),float(h),0,1};
    c->RSSetViewports(1,&viewport);
    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode=D3D11_FILL_SOLID; raster.CullMode=D3D11_CULL_NONE; raster.DepthClipEnable=TRUE;
    ComPtr<ID3D11RasterizerState> rs;
    TRY(device->CreateRasterizerState(&raster,&rs));
    c->RSSetState(rs.Get());

    auto vcode=Compile(argv[1],"VS","vs_5_0"), pcode=Compile(argv[1],"PS","ps_5_0");
    ComPtr<ID3D11VertexShader> vs; ComPtr<ID3D11PixelShader> ps;
    TRY(device->CreateVertexShader(vcode->GetBufferPointer(),vcode->GetBufferSize(),nullptr,&vs));
    TRY(device->CreatePixelShader(pcode->GetBufferPointer(),pcode->GetBufferSize(),nullptr,&ps));
    c->VSSetShader(vs.Get(),nullptr,0);
    c->PSSetShader(ps.Get(),nullptr,0);
    static_assert(sizeof(InspectionVertex)==52);
    D3D11_INPUT_ELEMENT_DESC inputs[]={
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"COLOR",0,DXGI_FORMAT_R32_UINT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TEXCOORD",0,DXGI_FORMAT_R32G32B32_FLOAT,0,28,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TEXCOORD",1,DXGI_FORMAT_R32G32B32_FLOAT,0,40,D3D11_INPUT_PER_VERTEX_DATA,0}};
    ComPtr<ID3D11InputLayout> il;
    TRY(device->CreateInputLayout(inputs,5,vcode->GetBufferPointer(),vcode->GetBufferSize(),&il));
    c->IASetInputLayout(il.Get());
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    std::vector<InspectionVertex> verts;
    std::vector<UINT> indices;
    UINT start[PartCount+1]{};
    for (int i=0;i<PartCount;++i)
    {
        Mesh part;
        BuildPart(part,i);
        if (part.indices.empty() || part.indices.size()%3) throw std::runtime_error("Incomplete mesh.");
        const UINT base=UINT(verts.size());
        for (size_t j=0;j<part.vertices.size();++j)
            verts.push_back({part.vertices[j],float(i),part.pivots.empty()?part.vertices[j].p:part.pivots[j]});
        for (int j:part.indices)
        {
            if (size_t(j)>=part.vertices.size()) throw std::runtime_error("Invalid mesh index.");
            indices.push_back(base+j);
        }
        start[i+1]=UINT(indices.size());
    }
    auto buffer=[&](UINT flags,UINT size,const void* data)
    {
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth=size; bd.BindFlags=flags;
        D3D11_SUBRESOURCE_DATA sd{data,0,0};
        ComPtr<ID3D11Buffer> result;
        TRY(device->CreateBuffer(&bd,data ? &sd : nullptr,&result));
        return result;
    };
    UINT stride=sizeof(InspectionVertex), off=0;
    auto vb=buffer(D3D11_BIND_VERTEX_BUFFER,UINT(verts.size()*stride),verts.data());
    auto ib=buffer(D3D11_BIND_INDEX_BUFFER,UINT(indices.size()*sizeof(UINT)),indices.data());
    auto cb=buffer(D3D11_BIND_CONSTANT_BUFFER,8*sizeof(Float4),nullptr);
    c->IASetVertexBuffers(0,1,vb.GetAddressOf(),&stride,&off);
    c->IASetIndexBuffer(ib.Get(),DXGI_FORMAT_R32_UINT,0);
    c->VSSetConstantBuffers(0,1,cb.GetAddressOf());
    c->PSSetConstantBuffers(0,1,cb.GetAddressOf());

    constexpr int warmup=16, samples=80;
    auto makeQuery=[&](D3D11_QUERY kind,ComPtr<ID3D11Query>& q)
    {
        D3D11_QUERY_DESC d{kind,0};
        TRY(device->CreateQuery(&d,&q));
    };
    auto result=[&](ID3D11Query* query,auto& value)
    {
        const auto deadline=GetTickCount64()+30000;
        HRESULT status;
        while ((status=c->GetData(query,&value,sizeof(value),0))==S_FALSE)
        {
            if (GetTickCount64()>deadline) throw std::runtime_error("Timestamp timeout.");
            Sleep(1);
        }
        TRY(status);
    };
    ComPtr<ID3D11Query> frequency;
    makeQuery(D3D11_QUERY_TIMESTAMP_DISJOINT,frequency);
    Interval timestamps[samples];
    for (auto& q:timestamps)
    {
        makeQuery(D3D11_QUERY_TIMESTAMP,q.begin);
        makeQuery(D3D11_QUERY_TIMESTAMP,q.end);
    }
    char label[256];
    std::snprintf(label,sizeof(label),"%ls",gpu.Description);
    std::ofstream report("gpu.csv");
    report.exceptions(std::ios::badbit|std::ios::failbit);
    report<<"gpu,width,height,time_s,triangles,draws,style,warmup,samples,median_ms,p95_ms\n";
    const V f=dive.Sight(),right=Unit(Cross(V(0,0,1),f));
    const float scale=1/std::tan(83*Pi/360);
    for (int style=0;style<3;++style)
    {
        Float4 params[]={{dive.camera},{f},{right*scale},{Cross(f,right)*(scale*w/h)},
            {dive.sub,1},{dive.Forward()},{dive.RayCenter()},{{dive.age,float(style),0},0}};
        c->UpdateSubresource(cb.Get(),0,nullptr,params,0,0);
        for (int i=-warmup;i<samples;++i)
        {
            if (i==0) c->Begin(frequency.Get());
            if (i>=0) c->End(timestamps[i].begin.Get());
            const float clear[]={0,0,0,1};
            c->ClearRenderTargetView(rtv.Get(),clear);
            c->ClearDepthStencilView(dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
            for (int j=0;j<PartCount;++j) c->DrawIndexed(start[j+1]-start[j],start[j],0);
            if (i>=0) c->End(timestamps[i].end.Get());
        }
        c->End(frequency.Get());
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT clock{};
        result(frequency.Get(),clock);
        if (clock.Disjoint || !clock.Frequency) throw std::runtime_error("GPU clock changed. Run again.");
        std::vector<double> ms;
        for (auto& q:timestamps)
        {
            UINT64 a,b;
            result(q.begin.Get(),a); result(q.end.Get(),b);
            if (b<=a) throw std::runtime_error("Invalid GPU interval.");
            ms.push_back(1000.*(b-a)/clock.Frequency);
        }
        std::sort(ms.begin(),ms.end());
        const double median=(ms[samples/2-1]+ms[samples/2])*.5, p95=ms[(samples*95+99)/100-1];
        c->CopyResource(read.Get(),color.Get());
        D3D11_MAPPED_SUBRESOURCE pixels{};
        TRY(c->Map(read.Get(),0,D3D11_MAP_READ,0,&pixels));
        const wchar_t* names[]={L"Blue.png",L"Jade.png",L"Night.png"};
        Png(names[style],w,h,pixels);
        c->Unmap(read.Get(),0);
        char line[512];
        std::snprintf(line,sizeof(line),"%s,%u,%u,%.3f,%zu,%d,%d,%d,%d,%.4f,%.4f",
            label,w,h,dive.age,indices.size()/3,PartCount,style,warmup,samples,median,p95);
        report<<line<<std::endl;
        std::puts(line);
    }
    return 0;
}
catch (const std::exception& error)
{
    std::fprintf(stderr,"%s\n",error.what());
    return 1;
}
