#pragma once
// Native D3D9 objects expose the SDK vtable. ToGL-only arguments never cross that ABI.
#include "togl/metal/formats.h"
static_assert(sizeof(D3DRECT) == 16 && sizeof(D3DVERTEXELEMENT9) == 8, "D3D9 geometry ABI");
static_assert(sizeof(MetalABI::D3DCAPS9) == 304, "D3D9 caps ABI");
static_assert(__builtin_offsetof(D3DADAPTER_IDENTIFIER9, VendorId) == 1064, "D3D9 adapter ABI");
static_assert(sizeof(D3DPRESENT_PARAMETERS) == 64 && __builtin_offsetof(D3DPRESENT_PARAMETERS, hDeviceWindow) == 32,
              "D3D9 presentation ABI");
static_assert(sizeof(D3DLOCKED_RECT) == 16 && __builtin_offsetof(D3DLOCKED_RECT, pBits) == 8, "D3D9 texture ABI");

void MetalRenderedSize(unsigned width, unsigned height);
unsigned MetalTextureBudget();

struct IUnknown {
protected:
    template<int Slot, typename Result, typename... Args>
    Result call(Args... args) {
        using Method = Result (*)(void *, Args...);
        return reinterpret_cast<Method>((*reinterpret_cast<void ***>(this))[Slot])(this, args...);
    }
public:
    uint32_t AddRef() { return call<1, uint32_t>(); }
    uint32_t Release() { return call<2, uint32_t>(); }
};

struct IDirect3DResource9 : IUnknown {
    D3DRESOURCETYPE GetType() { return call<10, D3DRESOURCETYPE>(); }
    DWORD SetPriority(DWORD PriorityNew) {
        return call<7, DWORD>(PriorityNew);
    }
};

struct IDirect3DBaseTexture9 : IDirect3DResource9 {
    DWORD GetLevelCount() {
        return call<13, DWORD>();
    }
    HRESULT GetLevelDesc(UINT level, D3DSURFACE_DESC *desc) {
        auto hr = call<17, HRESULT>(level, desc);
        if (hr >= 0) desc->Format = EngineFormat(desc->Format);
        return hr;
    }
};

struct IDirect3DTexture9 : IDirect3DBaseTexture9 {
    HRESULT LockRect(UINT Level, D3DLOCKED_RECT* pLockedRect, CONST RECT* pRect, DWORD Flags) {
        return call<19, HRESULT>(Level, pLockedRect, pRect, Flags);
    }
    HRESULT UnlockRect(UINT Level) {
        return call<20, HRESULT>(Level);
    }
    HRESULT GetSurfaceLevel(UINT Level, IDirect3DSurface9** ppSurfaceLevel) {
        return call<18, HRESULT>(Level, ppSurfaceLevel);
    }
};

struct IDirect3DCubeTexture9 : IDirect3DBaseTexture9 {
    HRESULT GetCubeMapSurface(D3DCUBEMAP_FACES FaceType, UINT Level, IDirect3DSurface9** ppCubeMapSurface) {
        return call<18, HRESULT>(FaceType, Level, ppCubeMapSurface);
    }
    HRESULT GetLevelDesc(UINT Level, D3DSURFACE_DESC *pDesc) {
        auto result = call<17, HRESULT>(Level, pDesc);
        if (result >= 0) pDesc->Format = EngineFormat(pDesc->Format);
        return result;
    }
};

struct IDirect3DVolumeTexture9 : IDirect3DBaseTexture9 {
    HRESULT LockBox(UINT Level, D3DLOCKED_BOX* pLockedVolume, CONST D3DBOX* pBox, DWORD Flags) {
        return call<19, HRESULT>(Level, pLockedVolume, pBox, Flags);
    }
    HRESULT UnlockBox(UINT Level) {
        return call<20, HRESULT>(Level);
    }
    HRESULT GetLevelDesc(UINT level, D3DVOLUME_DESC *pDesc) {
        auto result = call<17, HRESULT>(level, pDesc);
        if (result >= 0) pDesc->Format = EngineFormat(pDesc->Format);
        return result;
    }
};

struct IDirect3DSurface9 : IDirect3DResource9 {
    HRESULT LockRect(D3DLOCKED_RECT* pLockedRect, CONST RECT* pRect, DWORD Flags) {
        return call<13, HRESULT>(pLockedRect, pRect, Flags);
    }
    HRESULT UnlockRect() {
        return call<14, HRESULT>();
    }
    HRESULT GetDesc(D3DSURFACE_DESC *pDesc) {
        auto result = call<12, HRESULT>(pDesc);
        if (result >= 0) pDesc->Format = EngineFormat(pDesc->Format);
        return result;
    }
};

struct IDirect3D9 : IUnknown {
    UINT GetAdapterCount() {
        return call<4, UINT>();
    }
    HRESULT GetDeviceCaps(UINT Adapter, D3DDEVTYPE DeviceType, D3DCAPS9* pCaps) {
        auto result = call<14, HRESULT>(Adapter, DeviceType, pCaps);
        if (result >= 0) { pCaps->MixedSizeTargets = 1; pCaps->CanDoSRGBReadFromRTs = 1; pCaps->FakeSRGBWrite = 0; }
        return result;
    }
    HRESULT GetAdapterIdentifier(UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER9* pIdentifier) {
        *pIdentifier = {};
        auto result = call<5, HRESULT>(Adapter, Flags, pIdentifier);
        if (result >= 0) pIdentifier->VideoMemory = MetalTextureBudget();
        return result;
    }
    HRESULT CheckDeviceFormat(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, DWORD Usage, D3DRESOURCETYPE RType, D3DFORMAT CheckFormat) {
        return call<10, HRESULT>(Adapter, DeviceType, MetalFormat(AdapterFormat), Usage, RType, MetalFormat(CheckFormat));
    }
    UINT GetAdapterModeCount(UINT Adapter, D3DFORMAT Format) {
        return call<6, UINT>(Adapter, MetalFormat(Format));
    }
    HRESULT EnumAdapterModes(UINT Adapter, D3DFORMAT Format, UINT Mode, D3DDISPLAYMODE* pMode) {
        auto result = call<7, HRESULT>(Adapter, MetalFormat(Format), Mode, pMode);
        if (result >= 0) pMode->Format = EngineFormat(pMode->Format);
        return result;
    }
    HRESULT CheckDeviceType(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT AdapterFormat, D3DFORMAT BackBufferFormat, BOOL bWindowed) {
        return call<9, HRESULT>(Adapter, DevType, MetalFormat(AdapterFormat), MetalFormat(BackBufferFormat), bWindowed);
    }
    HRESULT GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE* pMode) {
        auto result = call<8, HRESULT>(Adapter, pMode);
        if (result >= 0) pMode->Format = EngineFormat(pMode->Format);
        return result;
    }
    HRESULT CheckDepthStencilMatch(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, D3DFORMAT RenderTargetFormat, D3DFORMAT DepthStencilFormat) {
        return call<12, HRESULT>(Adapter, DeviceType, MetalFormat(AdapterFormat), MetalFormat(RenderTargetFormat), MetalFormat(DepthStencilFormat));
    }
    HRESULT CheckDeviceMultiSampleType(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT SurfaceFormat, BOOL Windowed, D3DMULTISAMPLE_TYPE MultiSampleType, DWORD* pQualityLevels) {
        return call<11, HRESULT>(Adapter, DeviceType, MetalFormat(SurfaceFormat), Windowed, MultiSampleType, pQualityLevels);
    }
    HRESULT CreateDevice(UINT Adapter, D3DDEVTYPE DeviceType, VD3DHWND hFocusWindow, DWORD BehaviorFlags, D3DPRESENT_PARAMETERS* pPresentationParameters, IDirect3DDevice9** ppReturnedDeviceInterface) {
        auto native = *pPresentationParameters;
        native.BackBufferFormat = MetalFormat(native.BackBufferFormat);
        native.AutoDepthStencilFormat = MetalFormat(native.AutoDepthStencilFormat);
        auto result = call<16, HRESULT>(Adapter, DeviceType, hFocusWindow, BehaviorFlags, &native, ppReturnedDeviceInterface);
        if (result >= 0) MetalRenderedSize(native.BackBufferWidth, native.BackBufferHeight);
        return result;
    }
};

struct IDirect3DVertexDeclaration9 : IUnknown {
};

struct IDirect3DQuery9 : IDirect3DResource9 {
    HRESULT Issue(DWORD dwIssueFlags) {
        return call<6, HRESULT>(dwIssueFlags);
    }
    HRESULT GetData(void* pData, DWORD dwSize, DWORD dwGetDataFlags) {
        return call<7, HRESULT>(pData, dwSize, dwGetDataFlags);
    }
};

struct IDirect3DVertexBuffer9 : IDirect3DResource9 {
    HRESULT Lock(UINT OffsetToLock, UINT SizeToLock, void** ppbData, DWORD Flags) {
        return call<11, HRESULT>(OffsetToLock, SizeToLock, ppbData, Flags);
    }
    HRESULT Unlock() {
        return call<12, HRESULT>();
    }
    void UnlockActualSize(uint) { Unlock(); }
};

struct IDirect3DIndexBuffer9 : IDirect3DResource9 {
    HRESULT Lock(UINT OffsetToLock, UINT SizeToLock, void** ppbData, DWORD Flags) {
        return call<11, HRESULT>(OffsetToLock, SizeToLock, ppbData, Flags);
    }
    HRESULT Unlock() {
        return call<12, HRESULT>();
    }
    HRESULT GetDesc(D3DINDEXBUFFER_DESC *pDesc) {
        auto result = call<13, HRESULT>(pDesc);
        if (result >= 0) pDesc->Format = EngineFormat(pDesc->Format);
        return result;
    }
    void UnlockActualSize(uint) { Unlock(); }
};

struct IDirect3DPixelShader9 : IDirect3DResource9 {
};

struct IDirect3DVertexShader9 : IDirect3DResource9 {
};

struct IDirect3DDevice9 : IUnknown {
    HRESULT Reset(D3DPRESENT_PARAMETERS* pPresentationParameters) {
        auto native = *pPresentationParameters;
        native.BackBufferFormat = MetalFormat(native.BackBufferFormat);
        native.AutoDepthStencilFormat = MetalFormat(native.AutoDepthStencilFormat);
        auto result = call<16, HRESULT>(&native);
        if (result >= 0) MetalRenderedSize(native.BackBufferWidth, native.BackBufferHeight);
        return result;
    }
    HRESULT SetViewport(CONST D3DVIEWPORT9* pViewport) {
        return call<47, HRESULT>(pViewport);
    }
    HRESULT GetViewport(D3DVIEWPORT9* pViewport) {
        return call<48, HRESULT>(pViewport);
    }
    HRESULT BeginScene() {
        return call<41, HRESULT>();
    }
    HRESULT Clear(DWORD Count, CONST D3DRECT* pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil) {
        return call<43, HRESULT>(Count, pRects, Flags, Color, Z, Stencil);
    }
    HRESULT EndScene() {
        return call<42, HRESULT>();
    }
    HRESULT Present(CONST RECT* pSourceRect, CONST RECT* pDestRect, VD3DHWND hDestWindowOverride, CONST RGNDATA* pDirtyRegion) {
        return call<17, HRESULT>(pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
    }
    HRESULT CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture9** ppTexture, VD3DHANDLE* pSharedHandle, char *debugLabel=NULL) {
        return call<23, HRESULT>(Width, Height, Levels, (Usage & 0x7fffffffu), MetalFormat(Format), Pool, ppTexture, pSharedHandle);
    }
    HRESULT CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DCubeTexture9** ppCubeTexture, VD3DHANDLE* pSharedHandle, char *debugLabel=NULL) {
        return call<25, HRESULT>(EdgeLength, Levels, (Usage & 0x7fffffffu), MetalFormat(Format), Pool, ppCubeTexture, pSharedHandle);
    }
    HRESULT CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DVolumeTexture9** ppVolumeTexture, VD3DHANDLE* pSharedHandle, char *debugLabel=NULL) {
        return call<24, HRESULT>(Width, Height, Depth, Levels, (Usage & 0x7fffffffu), MetalFormat(Format), Pool, ppVolumeTexture, pSharedHandle);
    }
    HRESULT SetTexture(DWORD Stage, IDirect3DBaseTexture9* pTexture) {
        return call<65, HRESULT>(Stage, pTexture);
    }
    HRESULT GetTexture(DWORD Stage, IDirect3DBaseTexture9** ppTexture) {
        return call<64, HRESULT>(Stage, ppTexture);
    }
    HRESULT CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Lockable, IDirect3DSurface9** ppSurface, VD3DHANDLE* pSharedHandle, char *debugLabel=NULL) {
        return call<28, HRESULT>(Width, Height, MetalFormat(Format), MultiSample, MultisampleQuality, Lockable, ppSurface, pSharedHandle);
    }
    HRESULT SetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9* pRenderTarget) {
        return call<37, HRESULT>(RenderTargetIndex, pRenderTarget);
    }
    HRESULT GetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9** ppRenderTarget) {
        return call<38, HRESULT>(RenderTargetIndex, ppRenderTarget);
    }
    HRESULT CreateOffscreenPlainSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DPOOL Pool, IDirect3DSurface9** ppSurface, VD3DHANDLE* pSharedHandle) {
        return call<36, HRESULT>(Width, Height, MetalFormat(Format), Pool, ppSurface, pSharedHandle);
    }
    HRESULT CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Discard, IDirect3DSurface9** ppSurface, VD3DHANDLE* pSharedHandle) {
        return call<29, HRESULT>(Width, Height, MetalFormat(Format), MultiSample, MultisampleQuality, Discard, ppSurface, pSharedHandle);
    }
    HRESULT SetDepthStencilSurface(IDirect3DSurface9* pNewZStencil) {
        return call<39, HRESULT>(pNewZStencil);
    }
    HRESULT GetDepthStencilSurface(IDirect3DSurface9** ppZStencilSurface) {
        return call<40, HRESULT>(ppZStencilSurface);
    }
    HRESULT GetRenderTargetData(IDirect3DSurface9* pRenderTarget, IDirect3DSurface9* pDestSurface) {
        return call<32, HRESULT>(pRenderTarget, pDestSurface);
    }
    HRESULT GetFrontBufferData(UINT iSwapChain, IDirect3DSurface9* pDestSurface) {
        return call<33, HRESULT>(iSwapChain, pDestSurface);
    }
    HRESULT StretchRect(IDirect3DSurface9* pSourceSurface, CONST RECT* pSourceRect, IDirect3DSurface9* pDestSurface, CONST RECT* pDestRect, D3DTEXTUREFILTERTYPE Filter) {
        return call<34, HRESULT>(pSourceSurface, pSourceRect, pDestSurface, pDestRect, Filter);
    }
    HRESULT CreatePixelShader(CONST DWORD* pFunction, IDirect3DPixelShader9** ppShader, const char *pShaderName, char *debugLabel = NULL, const uint32 *pCentroidMask = NULL) {
        return call<106, HRESULT>(pFunction, ppShader);
    }
    HRESULT SetPixelShader(IDirect3DPixelShader9* pShader) {
        return call<107, HRESULT>(pShader);
    }
    HRESULT SetPixelShaderConstantF(UINT StartRegister, CONST float* pConstantData, UINT Vector4fCount) {
        return call<109, HRESULT>(StartRegister, pConstantData, Vector4fCount);
    }
    HRESULT SetPixelShaderConstantB(UINT StartRegister, CONST BOOL* pConstantData, UINT  BoolCount) {
        return call<113, HRESULT>(StartRegister, pConstantData, BoolCount);
    }
    HRESULT SetPixelShaderConstantI(UINT StartRegister, CONST int* pConstantData, UINT Vector4iCount) {
        return call<111, HRESULT>(StartRegister, pConstantData, Vector4iCount);
    }
    HRESULT CreateVertexShader(CONST DWORD* pFunction, IDirect3DVertexShader9** ppShader, const char *pShaderName, char *debugLabel = NULL) {
        return call<91, HRESULT>(pFunction, ppShader);
    }
    HRESULT SetVertexShader(IDirect3DVertexShader9* pShader) {
        return call<92, HRESULT>(pShader);
    }
    HRESULT SetVertexShaderConstantF(UINT StartRegister, CONST float* pConstantData, UINT Vector4fCount) {
        return call<94, HRESULT>(StartRegister, pConstantData, Vector4fCount);
    }
    HRESULT SetVertexShaderConstantB(UINT StartRegister, CONST BOOL* pConstantData, UINT  BoolCount) {
        return call<98, HRESULT>(StartRegister, pConstantData, BoolCount);
    }
    HRESULT SetVertexShaderConstantI(UINT StartRegister, CONST int* pConstantData, UINT Vector4iCount) {
        return call<96, HRESULT>(StartRegister, pConstantData, Vector4iCount);
    }
    HRESULT CreateVertexDeclaration(CONST D3DVERTEXELEMENT9* pVertexElements, IDirect3DVertexDeclaration9** ppDecl) {
        return call<86, HRESULT>(pVertexElements, ppDecl);
    }
    HRESULT SetVertexDeclaration(IDirect3DVertexDeclaration9* pDecl) {
        return call<87, HRESULT>(pDecl);
    }
    HRESULT SetFVF(DWORD FVF) {
        return call<89, HRESULT>(FVF);
    }
    HRESULT GetFVF(DWORD* pFVF) {
        return call<90, HRESULT>(pFVF);
    }
    HRESULT CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, IDirect3DVertexBuffer9** ppVertexBuffer, VD3DHANDLE* pSharedHandle) {
        return call<26, HRESULT>(Length, Usage, FVF, Pool, ppVertexBuffer, pSharedHandle);
    }
    HRESULT SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9* pStreamData, UINT OffsetInBytes, UINT Stride) {
        return call<100, HRESULT>(StreamNumber, pStreamData, OffsetInBytes, Stride);
    }
    HRESULT CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DIndexBuffer9** ppIndexBuffer, VD3DHANDLE* pSharedHandle) {
        return call<27, HRESULT>(Length, Usage, MetalFormat(Format), Pool, ppIndexBuffer, pSharedHandle);
    }
    HRESULT SetIndices(IDirect3DIndexBuffer9* pIndexData) {
        return call<104, HRESULT>(pIndexData);
    }
    HRESULT SetRenderState(D3DRENDERSTATETYPE State, DWORD Value) {
        return call<57, HRESULT>(State, Value);
    }
    HRESULT SetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value) {
        if (Type >= D3DSAMP_ADDRESSU && Type <= D3DSAMP_ADDRESSW) {
            // ToGL stores wrap, clamp and border as 0, 1 and 2.
            switch (Value) {
            case D3DTADDRESS_WRAP: Value = 1; break;
            case D3DTADDRESS_CLAMP: Value = 3; break;
            case D3DTADDRESS_BORDER: Value = 4; break;
            }
        }
        if ((Type == D3DSAMP_MAGFILTER || Type == D3DSAMP_MINFILTER) && Value == D3DTEXF_NONE)
            Value = D3DTEXF_POINT;
        return call<69, HRESULT>(Sampler, Type, Value);
    }
    HRESULT DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount) {
        return call<81, HRESULT>(PrimitiveType, StartVertex, PrimitiveCount);
    }
    HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE PrimitiveType, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex, UINT primCount) {
        return call<82, HRESULT>(PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
    }
    HRESULT DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex, UINT NumVertices, UINT PrimitiveCount, CONST void* pIndexData, D3DFORMAT IndexDataFormat, CONST void* pVertexStreamZeroData, UINT VertexStreamZeroStride) {
        return call<84, HRESULT>(PrimitiveType, MinVertexIndex, NumVertices, PrimitiveCount, pIndexData, MetalFormat(IndexDataFormat), pVertexStreamZeroData, VertexStreamZeroStride);
    }
    BOOL ShowCursor(BOOL bShow) {
        return call<12, BOOL>(bShow);
    }
    HRESULT ValidateDevice(DWORD* pNumPasses) {
        return call<70, HRESULT>(pNumPasses);
    }
    HRESULT SetMaterial(CONST D3DMATERIAL9* pMaterial) {
        return call<49, HRESULT>(pMaterial);
    }
    HRESULT LightEnable(DWORD Index, BOOL Enable) {
        return call<53, HRESULT>(Index, Enable);
    }
    HRESULT SetScissorRect(CONST RECT* pRect) {
        return call<75, HRESULT>(pRect);
    }
    HRESULT CreateQuery(D3DQUERYTYPE Type, IDirect3DQuery9** ppQuery) {
        return call<118, HRESULT>(Type, ppQuery);
    }
    HRESULT GetDeviceCaps(D3DCAPS9* pCaps) {
        auto result = call<7, HRESULT>(pCaps);
        if (result >= 0) { pCaps->MixedSizeTargets = 1; pCaps->CanDoSRGBReadFromRTs = 1; pCaps->FakeSRGBWrite = 0; }
        return result;
    }
    HRESULT TestCooperativeLevel() {
        return call<3, HRESULT>();
    }
    HRESULT EvictManagedResources() {
        return call<5, HRESULT>();
    }
    HRESULT SetLight(DWORD Index, const D3DLIGHT9 *light) {
        return call<51, HRESULT>(Index, light);
    }
    void SetGammaRamp(UINT iSwapChain, DWORD Flags, CONST D3DGAMMARAMP* pRamp) {
        return call<21, void>(iSwapChain, Flags, pRamp);
    }
    HRESULT SetClipPlane(DWORD Index, CONST float* pPlane) {
        return call<55, HRESULT>(Index, pPlane);
    }
    HRESULT SetTransform(D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX* pMatrix) {
        return call<44, HRESULT>(State, pMatrix);
    }
    HRESULT SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value) {
        return call<67, HRESULT>(Stage, Type, Value);
    }
    HRESULT SetRenderStateInline(D3DRENDERSTATETYPE state, DWORD value) { return SetRenderState(state, value); }
    HRESULT SetRenderStateConstInline(D3DRENDERSTATETYPE state, DWORD value) { return SetRenderState(state, value); }
    void SetSamplerStates(DWORD sampler, DWORD u, DWORD v, DWORD w, DWORD minFilter, DWORD magFilter, DWORD mipFilter) {
        SetSamplerState(sampler, D3DSAMP_ADDRESSU, u);
        SetSamplerState(sampler, D3DSAMP_ADDRESSV, v);
        SetSamplerState(sampler, D3DSAMP_ADDRESSW, w);
        SetSamplerState(sampler, D3DSAMP_MINFILTER, minFilter);
        SetSamplerState(sampler, D3DSAMP_MAGFILTER, magFilter);
        SetSamplerState(sampler, D3DSAMP_MIPFILTER, mipFilter);
    }
    // ToGL's explicit context ownership and GLSL link cache are internal to the Metal driver.
    void AcquireThreadOwnership() {}
    void ReleaseThreadOwnership() {}
    void SetMaxUsedVertexShaderConstantsHint(uint) {}
    HRESULT LinkShaderPair(IDirect3DVertexShader9 *, IDirect3DPixelShader9 *) { return S_FALSE; }
    HRESULT QueryShaderPair(int, GLMShaderPairInfo *info) { info->m_status = -1; return S_FALSE; }
};
