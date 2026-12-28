#include "Renderer/Renderer.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace Renderer {
namespace {

constexpr UINT kFrames = 3;
constexpr UINT kMaxInstances = 100000;
constexpr DXGI_FORMAT kColorFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
constexpr DXGI_FORMAT kDepthFormat = DXGI_FORMAT_D32_FLOAT;

const char* kShader = R"(
cbuffer Frame : register(b0) { row_major float4x4 viewProjection; };
Texture2D albedo : register(t0);
SamplerState linearWrap : register(s0);
struct In {
  float3 pos : POSITION; float3 normal : NORMAL; float2 uv : TEXCOORD;
  float4 m0 : MODEL0; float4 m1 : MODEL1; float4 m2 : MODEL2; float4 m3 : MODEL3;
};
struct Out { float4 pos : SV_Position; float3 normal : NORMAL; float2 uv : TEXCOORD; };
Out VSMain(In v) {
  Out o;
  const float4x4 model = float4x4(v.m0, v.m1, v.m2, v.m3);
  o.pos = mul(mul(float4(v.pos, 1), model), viewProjection);
  o.normal = mul(v.normal, (float3x3)model);
  o.uv = v.uv;
  return o;
}
float4 PSMain(Out i) : SV_Target {
  float light = 0.3 + 0.7 * saturate(dot(normalize(i.normal), normalize(float3(-0.4, 0.7, -0.6))));
  return float4(albedo.Sample(linearWrap, i.uv).rgb * light, 1);
}
)";

struct Vertex {
  float position[3];
  float normal[3];
  float uv[2];
};

std::vector<Vertex> CubeVertices() {
  // Face normal and up direction; right = up x (-normal).
  const float faces[6][6] = {{0, 0, -1, 0, 1, 0}, {0, 0, 1, 0, 1, 0}, {-1, 0, 0, 0, 1, 0},
                             {1, 0, 0, 0, 1, 0},  {0, 1, 0, 0, 0, 1}, {0, -1, 0, 0, 0, -1}};
  const float corners[6][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, 1}, {1, -1}, {-1, -1}};
  std::vector<Vertex> out;
  for (const auto& f : faces) {
    const float* n = f;
    const float* up = f + 3;
    const float right[3] = {-(up[1] * n[2] - up[2] * n[1]), -(up[2] * n[0] - up[0] * n[2]),
                            -(up[0] * n[1] - up[1] * n[0])};
    for (const auto& c : corners) {
      Vertex v{};
      for (int i = 0; i < 3; ++i) {
        v.position[i] = n[i] + right[i] * c[0] + up[i] * c[1];
        v.normal[i] = n[i];
      }
      v.uv[0] = c[0] * 0.5f + 0.5f;
      v.uv[1] = 0.5f - c[1] * 0.5f;
      out.push_back(v);
    }
  }
  return out;
}

struct Image {
  UINT width = 0;
  UINT height = 0;
  std::vector<std::vector<std::uint8_t>> mips;  // RGBA8
};

// Loads an image with Windows Imaging Component and builds its mip chain.
bool LoadImageWic(const std::wstring& path, Image& image) {
  ComPtr<IWICImagingFactory> factory;
  ComPtr<IWICBitmapDecoder> decoder;
  ComPtr<IWICBitmapFrameDecode> frame;
  ComPtr<IWICFormatConverter> converter;
  ComPtr<IWICBitmap> bitmap;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) ||
      FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                WICDecodeMetadataCacheOnDemand, &decoder)) ||
      FAILED(decoder->GetFrame(0, &frame)) || FAILED(factory->CreateFormatConverter(&converter)) ||
      FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone,
                                   nullptr, 0.0, WICBitmapPaletteTypeCustom)) ||
      FAILED(factory->CreateBitmapFromSource(converter.Get(), WICBitmapCacheOnLoad, &bitmap)) ||
      FAILED(bitmap->GetSize(&image.width, &image.height))) {
    return false;
  }
  for (UINT w = image.width, h = image.height;; w = std::max(1u, w / 2), h = std::max(1u, h / 2)) {
    ComPtr<IWICBitmapScaler> scaler;
    std::vector<std::uint8_t> pixels(static_cast<size_t>(w) * h * 4);
    if (FAILED(factory->CreateBitmapScaler(&scaler)) ||
        FAILED(scaler->Initialize(bitmap.Get(), w, h, WICBitmapInterpolationModeFant)) ||
        FAILED(scaler->CopyPixels(nullptr, w * 4, static_cast<UINT>(pixels.size()), pixels.data()))) {
      return false;
    }
    image.mips.push_back(std::move(pixels));
    if (w == 1 && h == 1) return true;
  }
}

Image CheckerImage() {
  Image image{2, 2, {}};
  image.mips.push_back({255, 0, 255, 255, 40, 40, 40, 255, 40, 40, 40, 255, 255, 0, 255, 255});
  image.mips.push_back({147, 20, 147, 255});
  return image;
}

D3D12_RESOURCE_BARRIER Transition(ID3D12Resource* resource, D3D12_RESOURCE_STATES before,
                                  D3D12_RESOURCE_STATES after) {
  D3D12_RESOURCE_BARRIER b{};
  b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  b.Transition.pResource = resource;
  b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  b.Transition.StateBefore = before;
  b.Transition.StateAfter = after;
  return b;
}

D3D12_RESOURCE_DESC BufferDesc(UINT64 size) {
  D3D12_RESOURCE_DESC d{};
  d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  d.Width = size;
  d.Height = 1;
  d.DepthOrArraySize = 1;
  d.MipLevels = 1;
  d.SampleDesc.Count = 1;
  d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  return d;
}

}  // namespace

struct Renderer::Impl {
  std::string gpuName;
  std::string error;
  ComPtr<IDXGIFactory6> factory;
  ComPtr<ID3D12Device> device;
  ComPtr<ID3D12InfoQueue> messages;
  ComPtr<ID3D12CommandQueue> queue;
  ComPtr<IDXGISwapChain3> swapChain;
  ComPtr<ID3D12DescriptorHeap> rtvHeap, dsvHeap, srvHeap;
  ComPtr<ID3D12Resource> targets[kFrames];
  ComPtr<ID3D12Resource> depth, vertexBuffer, texture;
  ComPtr<ID3D12CommandAllocator> allocators[kFrames];
  ComPtr<ID3D12GraphicsCommandList> list;
  ComPtr<ID3D12RootSignature> rootSignature;
  ComPtr<ID3D12PipelineState> pipeline;
  ComPtr<ID3D12Fence> fence;
  HANDLE fenceEvent = nullptr;
  UINT64 fenceValues[kFrames]{};
  UINT64 lastSignal = 0;
  UINT frameIndex = 0;
  UINT rtvSize = 0;
  UINT swapFlags = 0;
  HANDLE frameReady = nullptr;
  bool vsync = true;
  bool tearing = false;
  int width = 0;
  int height = 0;
  Math::Mat4 viewProjection = Math::Mat4::Identity();
  D3D12_VERTEX_BUFFER_VIEW vertexView{};
  // One model matrix per cube, one buffer per frame in flight, always mapped.
  ComPtr<ID3D12Resource> instanceBuffers[kFrames];
  Math::Mat4* instances[kFrames]{};
  UINT instanceCount = 0;

  bool Check(HRESULT hr, const char* what) {
    if (SUCCEEDED(hr)) return true;
    if (error.empty()) {
      const HRESULT reason = device ? device->GetDeviceRemovedReason() : S_OK;
      char text[256];
      std::snprintf(text, sizeof(text), "%s failed (HRESULT 0x%08lX, device status 0x%08lX)", what,
                    static_cast<unsigned long>(hr), static_cast<unsigned long>(reason));
      error = text;
    }
    return false;
  }

  void Wait(UINT64 value) {
    if (fence && fence->GetCompletedValue() < value) {
      fence->SetEventOnCompletion(value, fenceEvent);
      WaitForSingleObject(fenceEvent, INFINITE);
    }
  }
  void WaitIdle() { Wait(lastSignal); }

  bool CreateDevice() {
    UINT factoryFlags = 0;
#ifndef NDEBUG
    ComPtr<ID3D12Debug> debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) {
      debug->EnableDebugLayer();
      factoryFlags = DXGI_CREATE_FACTORY_DEBUG;
    }
#endif
    if (!Check(CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&factory)), "CreateDXGIFactory2")) return false;

    // Fastest GPU first, so a graphics card wins over integrated graphics.
    ComPtr<IDXGIAdapter1> adapter;
    for (UINT i = 0; factory->EnumAdapterByGpuPreference(i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                          IID_PPV_ARGS(adapter.ReleaseAndGetAddressOf())) !=
                     DXGI_ERROR_NOT_FOUND;
         ++i) {
      DXGI_ADAPTER_DESC1 desc{};
      adapter->GetDesc1(&desc);
      if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
      if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device)))) {
        char name[256]{};
        WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, sizeof(name) - 1, nullptr, nullptr);
        gpuName = name;
        break;
      }
    }
    if (!device) {
      error = "No DirectX 12 graphics card found";
      return false;
    }
    if (SUCCEEDED(device.As(&messages))) {
      D3D12_MESSAGE_SEVERITY ignored[] = {D3D12_MESSAGE_SEVERITY_INFO, D3D12_MESSAGE_SEVERITY_MESSAGE};
      D3D12_INFO_QUEUE_FILTER filter{};
      filter.DenyList.NumSeverities = 2;
      filter.DenyList.pSeverityList = ignored;
      messages->PushStorageFilter(&filter);
    }
    return true;
  }

  bool CreateTargets() {
    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (UINT i = 0; i < kFrames; ++i) {
      if (!Check(swapChain->GetBuffer(i, IID_PPV_ARGS(&targets[i])), "GetBuffer")) return false;
      device->CreateRenderTargetView(targets[i].Get(), nullptr, rtv);
      rtv.ptr += rtvSize;
    }

    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = static_cast<UINT64>(width);
    desc.Height = static_cast<UINT>(height);
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = kDepthFormat;
    desc.SampleDesc.Count = 1;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    D3D12_CLEAR_VALUE clear{};
    clear.Format = kDepthFormat;
    clear.DepthStencil.Depth = 1.0f;
    if (!Check(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_DEPTH_WRITE,
                                               &clear, IID_PPV_ARGS(&depth)),
               "Create depth buffer")) {
      return false;
    }
    device->CreateDepthStencilView(depth.Get(), nullptr, dsvHeap->GetCPUDescriptorHandleForHeapStart());
    return true;
  }

  bool CreatePipeline() {
    D3D12_DESCRIPTOR_RANGE range{};
    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    range.NumDescriptors = 1;
    D3D12_ROOT_PARAMETER params[2]{};
    params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    params[0].Constants.Num32BitValues = 16;
    params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[1].DescriptorTable.NumDescriptorRanges = 1;
    params[1].DescriptorTable.pDescriptorRanges = &range;
    params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_STATIC_SAMPLER_DESC sampler{};
    sampler.Filter = D3D12_FILTER_ANISOTROPIC;
    sampler.MaxAnisotropy = 16;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    sampler.MaxLOD = D3D12_FLOAT32_MAX;
    sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC root{};
    root.NumParameters = 2;
    root.pParameters = params;
    root.NumStaticSamplers = 1;
    root.pStaticSamplers = &sampler;
    root.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    ComPtr<ID3DBlob> blob, errors, vs, ps;
    if (!Check(D3D12SerializeRootSignature(&root, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors),
               "Serialize root signature") ||
        !Check(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                           IID_PPV_ARGS(&rootSignature)),
               "CreateRootSignature")) {
      return false;
    }
    const auto compile = [&](const char* entry, const char* target, ComPtr<ID3DBlob>& out) {
      ComPtr<ID3DBlob> log;
      const HRESULT hr = D3DCompile(kShader, std::strlen(kShader), "cube", nullptr, nullptr, entry, target,
                                    D3DCOMPILE_ENABLE_STRICTNESS, 0, &out, &log);
      if (FAILED(hr) && log) error = static_cast<const char*>(log->GetBufferPointer());
      return Check(hr, "Shader compile");
    };
    if (!compile("VSMain", "vs_5_1", vs) || !compile("PSMain", "ps_5_1", ps)) return false;

    const D3D12_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"MODEL", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
        {"MODEL", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
        {"MODEL", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1},
        {"MODEL", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1}};
    D3D12_GRAPHICS_PIPELINE_STATE_DESC p{};
    p.pRootSignature = rootSignature.Get();
    p.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
    p.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
    p.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    p.SampleMask = UINT_MAX;
    p.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    p.RasterizerState.CullMode = D3D12_CULL_MODE_BACK;
    p.RasterizerState.DepthClipEnable = TRUE;
    p.DepthStencilState.DepthEnable = TRUE;
    p.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    p.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    p.InputLayout = {layout, 7};
    p.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    p.NumRenderTargets = 1;
    p.RTVFormats[0] = kColorFormat;
    p.DSVFormat = kDepthFormat;
    p.SampleDesc.Count = 1;
    return Check(device->CreateGraphicsPipelineState(&p, IID_PPV_ARGS(&pipeline)), "CreateGraphicsPipelineState");
  }

  bool CreateUploadBuffer(UINT64 size, ComPtr<ID3D12Resource>& out) {
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_UPLOAD;
    const D3D12_RESOURCE_DESC desc = BufferDesc(size);
    return Check(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                                                 D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&out)),
                 "Create upload buffer");
  }

  bool CreateAssets(const std::wstring& texturePath) {
    const std::vector<Vertex> vertices = CubeVertices();
    const UINT bytes = static_cast<UINT>(vertices.size() * sizeof(Vertex));
    void* mapped = nullptr;
    // The cube is tiny, so it can stay in an upload buffer.
    if (!CreateUploadBuffer(bytes, vertexBuffer) || !Check(vertexBuffer->Map(0, nullptr, &mapped), "Map vertices")) {
      return false;
    }
    std::memcpy(mapped, vertices.data(), bytes);
    vertexBuffer->Unmap(0, nullptr);
    vertexView = {vertexBuffer->GetGPUVirtualAddress(), bytes, sizeof(Vertex)};

    for (UINT i = 0; i < kFrames; ++i) {
      void* memory = nullptr;
      if (!CreateUploadBuffer(sizeof(Math::Mat4) * kMaxInstances, instanceBuffers[i]) ||
          !Check(instanceBuffers[i]->Map(0, nullptr, &memory), "Map instances")) {
        return false;
      }
      instances[i] = static_cast<Math::Mat4*>(memory);
    }

    Image image;
    if (!LoadImageWic(texturePath, image)) image = CheckerImage();  // Pink checker means the file was not found.

    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = image.width;
    desc.Height = image.height;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = static_cast<UINT16>(image.mips.size());
    desc.Format = kColorFormat;
    desc.SampleDesc.Count = 1;
    if (!Check(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST,
                                               nullptr, IID_PPV_ARGS(&texture)),
               "Create texture")) {
      return false;
    }

    const UINT count = desc.MipLevels;
    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> footprints(count);
    std::vector<UINT> rows(count);
    std::vector<UINT64> rowBytes(count);
    UINT64 total = 0;
    device->GetCopyableFootprints(&desc, 0, count, 0, footprints.data(), rows.data(), rowBytes.data(), &total);
    ComPtr<ID3D12Resource> upload;
    std::uint8_t* data = nullptr;
    if (!CreateUploadBuffer(total, upload) ||
        !Check(upload->Map(0, nullptr, reinterpret_cast<void**>(&data)), "Map texture")) {
      return false;
    }
    for (UINT mip = 0; mip < count; ++mip) {
      for (UINT row = 0; row < rows[mip]; ++row) {
        std::memcpy(data + footprints[mip].Offset + static_cast<size_t>(row) * footprints[mip].Footprint.RowPitch,
                    image.mips[mip].data() + static_cast<size_t>(row * rowBytes[mip]),
                    static_cast<size_t>(rowBytes[mip]));
      }
    }
    upload->Unmap(0, nullptr);

    if (!Check(list->Reset(allocators[0].Get(), nullptr), "Reset command list")) return false;
    for (UINT mip = 0; mip < count; ++mip) {
      D3D12_TEXTURE_COPY_LOCATION to{};
      to.pResource = texture.Get();
      to.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
      to.SubresourceIndex = mip;
      D3D12_TEXTURE_COPY_LOCATION from{};
      from.pResource = upload.Get();
      from.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
      from.PlacedFootprint = footprints[mip];
      list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
    }
    const auto barrier = Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST,
                                    D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    list->ResourceBarrier(1, &barrier);
    if (!Submit()) return false;
    WaitIdle();  // The upload buffer is released when this function returns.

    device->CreateShaderResourceView(texture.Get(), nullptr, srvHeap->GetCPUDescriptorHandleForHeapStart());
    return true;
  }

  bool Submit() {
    if (!Check(list->Close(), "Close command list")) return false;
    ID3D12CommandList* lists[] = {list.Get()};
    queue->ExecuteCommandLists(1, lists);
    return Check(queue->Signal(fence.Get(), ++lastSignal), "Signal fence");
  }
};

Renderer::Renderer() : impl_(std::make_unique<Impl>()) {}

Renderer::~Renderer() {
  impl_->WaitIdle();
  if (impl_->fenceEvent) CloseHandle(impl_->fenceEvent);
  if (impl_->frameReady) CloseHandle(impl_->frameReady);
}

bool Renderer::Initialize(void* window, const std::wstring& texturePath) {
  Impl& r = *impl_;
  const HWND hwnd = static_cast<HWND>(window);
  RECT rect{};
  GetClientRect(hwnd, &rect);
  r.width = std::max(1L, rect.right - rect.left);
  r.height = std::max(1L, rect.bottom - rect.top);
  if (!r.CreateDevice()) return false;

  D3D12_COMMAND_QUEUE_DESC queueDesc{};
  if (!r.Check(r.device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&r.queue)), "CreateCommandQueue")) return false;

  DXGI_SWAP_CHAIN_DESC1 swap{};
  swap.Width = static_cast<UINT>(r.width);
  swap.Height = static_cast<UINT>(r.height);
  swap.Format = kColorFormat;
  swap.SampleDesc.Count = 1;
  swap.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  swap.BufferCount = kFrames;
  swap.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  // Tearing lets VSync-off run past the monitor refresh rate (and use FreeSync).
  BOOL tearing = FALSE;
  r.tearing = SUCCEEDED(r.factory->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tearing,
                                                       sizeof(tearing))) && tearing;
  r.swapFlags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
  if (r.tearing) r.swapFlags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
  swap.Flags = r.swapFlags;
  ComPtr<IDXGISwapChain1> swapChain;
  if (!r.Check(r.factory->CreateSwapChainForHwnd(r.queue.Get(), hwnd, &swap, nullptr, nullptr, &swapChain),
               "CreateSwapChain") ||
      !r.Check(swapChain.As(&r.swapChain), "SwapChain3")) {
    return false;
  }

  r.factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
  r.swapChain->SetMaximumFrameLatency(2);
  r.frameReady = r.swapChain->GetFrameLatencyWaitableObject();

  const auto heap = [&](D3D12_DESCRIPTOR_HEAP_TYPE type, UINT count, D3D12_DESCRIPTOR_HEAP_FLAGS flags,
                        ComPtr<ID3D12DescriptorHeap>& out) {
    D3D12_DESCRIPTOR_HEAP_DESC d{};
    d.Type = type;
    d.NumDescriptors = count;
    d.Flags = flags;
    return r.Check(r.device->CreateDescriptorHeap(&d, IID_PPV_ARGS(&out)), "CreateDescriptorHeap");
  };
  if (!heap(D3D12_DESCRIPTOR_HEAP_TYPE_RTV, kFrames, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, r.rtvHeap) ||
      !heap(D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, r.dsvHeap) ||
      !heap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, r.srvHeap)) {
    return false;
  }
  r.rtvSize = r.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

  for (auto& allocator : r.allocators) {
    if (!r.Check(r.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)),
                 "CreateCommandAllocator")) {
      return false;
    }
  }
  if (!r.Check(r.device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, r.allocators[0].Get(), nullptr,
                                           IID_PPV_ARGS(&r.list)),
               "CreateCommandList") ||
      !r.Check(r.list->Close(), "Close command list") ||
      !r.Check(r.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&r.fence)), "CreateFence")) {
    return false;
  }
  r.fenceEvent = CreateEventA(nullptr, FALSE, FALSE, nullptr);
  if (!r.fenceEvent) return r.Check(E_FAIL, "CreateEvent");

  return r.CreateTargets() && r.CreatePipeline() && r.CreateAssets(texturePath);
}

bool Renderer::Resize(int width, int height) {
  Impl& r = *impl_;
  if (width <= 0 || height <= 0 || (width == r.width && height == r.height)) return true;
  r.WaitIdle();
  for (auto& target : r.targets) target.Reset();
  r.depth.Reset();
  r.width = width;
  r.height = height;
  return r.Check(r.swapChain->ResizeBuffers(kFrames, static_cast<UINT>(width), static_cast<UINT>(height),
                                            kColorFormat, r.swapFlags),
                 "ResizeBuffers") &&
         r.CreateTargets();
}

void Renderer::WaitForFrame() {
  if (impl_->frameReady) WaitForSingleObjectEx(impl_->frameReady, 1000, TRUE);
}

void Renderer::SetVSync(bool enabled) { impl_->vsync = enabled; }
bool Renderer::VSync() const { return impl_->vsync; }

bool Renderer::BeginFrame() {
  Impl& r = *impl_;
  r.frameIndex = r.swapChain->GetCurrentBackBufferIndex();
  r.Wait(r.fenceValues[r.frameIndex]);
  auto& allocator = r.allocators[r.frameIndex];
  if (!r.Check(allocator->Reset(), "Reset allocator") ||
      !r.Check(r.list->Reset(allocator.Get(), r.pipeline.Get()), "Reset command list")) {
    return false;
  }
  const auto barrier = Transition(r.targets[r.frameIndex].Get(), D3D12_RESOURCE_STATE_PRESENT,
                                  D3D12_RESOURCE_STATE_RENDER_TARGET);
  r.list->ResourceBarrier(1, &barrier);

  D3D12_CPU_DESCRIPTOR_HANDLE rtv = r.rtvHeap->GetCPUDescriptorHandleForHeapStart();
  rtv.ptr += static_cast<SIZE_T>(r.frameIndex) * r.rtvSize;
  const D3D12_CPU_DESCRIPTOR_HANDLE dsv = r.dsvHeap->GetCPUDescriptorHandleForHeapStart();
  const float sky[4] = {0.05f, 0.08f, 0.13f, 1.0f};
  r.list->ClearRenderTargetView(rtv, sky, 0, nullptr);
  r.list->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
  r.list->OMSetRenderTargets(1, &rtv, FALSE, &dsv);

  const D3D12_VIEWPORT viewport{0, 0, static_cast<float>(r.width), static_cast<float>(r.height), 0, 1};
  const D3D12_RECT scissor{0, 0, r.width, r.height};
  r.list->RSSetViewports(1, &viewport);
  r.list->RSSetScissorRects(1, &scissor);
  r.list->SetGraphicsRootSignature(r.rootSignature.Get());
  ID3D12DescriptorHeap* heaps[] = {r.srvHeap.Get()};
  r.list->SetDescriptorHeaps(1, heaps);
  r.list->SetGraphicsRootDescriptorTable(1, r.srvHeap->GetGPUDescriptorHandleForHeapStart());
  r.list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  r.list->IASetVertexBuffers(0, 1, &r.vertexView);
  r.instanceCount = 0;
  return true;
}

void Renderer::SetCamera(const Math::Mat4& view, float fovY) {
  const float aspect = static_cast<float>(impl_->width) / static_cast<float>(impl_->height);
  impl_->viewProjection = view * Math::Mat4::Perspective(fovY, aspect, 0.1f, 1000.0f);
}

void Renderer::DrawCube(const Math::Mat4& model) {
  // Only collected here. EndFrame draws every cube with one draw call.
  Impl& r = *impl_;
  if (r.instanceCount < kMaxInstances) r.instances[r.frameIndex][r.instanceCount++] = model;
}

bool Renderer::EndFrame() {
  Impl& r = *impl_;
  if (r.instanceCount > 0) {
    const D3D12_VERTEX_BUFFER_VIEW view{r.instanceBuffers[r.frameIndex]->GetGPUVirtualAddress(),
                                        r.instanceCount * static_cast<UINT>(sizeof(Math::Mat4)),
                                        static_cast<UINT>(sizeof(Math::Mat4))};
    r.list->IASetVertexBuffers(1, 1, &view);
    r.list->SetGraphicsRoot32BitConstants(0, 16, &r.viewProjection, 0);
    r.list->DrawInstanced(36, r.instanceCount, 0, 0);
  }
  const auto barrier = Transition(r.targets[r.frameIndex].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                                  D3D12_RESOURCE_STATE_PRESENT);
  r.list->ResourceBarrier(1, &barrier);
  if (!r.Submit()) return false;
  r.fenceValues[r.frameIndex] = r.lastSignal;
  const UINT interval = r.vsync ? 1 : 0;
  const UINT flags = !r.vsync && r.tearing ? DXGI_PRESENT_ALLOW_TEARING : 0;
  return r.Check(r.swapChain->Present(interval, flags), "Present");
}

const std::string& Renderer::GpuName() const { return impl_->gpuName; }
const std::string& Renderer::Error() const { return impl_->error; }
unsigned Renderer::DebugMessageCount() const {
  return impl_->messages ? static_cast<unsigned>(impl_->messages->GetNumStoredMessages()) : 0u;
}

}  // namespace Renderer
