#include "composition_surface.hpp"
namespace hengam {
CompositionSurface::~CompositionSurface(){Shutdown();}
bool CompositionSurface::Initialize(GraphicsDevice& d){
    device_=&d;
    if(FAILED(d.D2DDevice()->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,&context_))) return false;
    context_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    context_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    context_->SetUnitMode(D2D1_UNIT_MODE_PIXELS);
    Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
    Microsoft::WRL::ComPtr<IDXGIFactory2> factory;
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width=desc.Height=desc.SampleDesc.Count=1;
    desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.BufferCount=2;
    desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.Scaling=DXGI_SCALING_STRETCH;
    desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.AlphaMode=DXGI_ALPHA_MODE_PREMULTIPLIED;
    auto dc=d.CompositionDevice();
    return SUCCEEDED(d.DxgiDevice()->GetAdapter(&adapter))&&
        SUCCEEDED(adapter->GetParent(IID_PPV_ARGS(&factory)))&&
        SUCCEEDED(factory->CreateSwapChainForComposition(d.D3DDevice(),&desc,nullptr,&swapChain_))&&
        SUCCEEDED(dc->CreateVisual(&visual_))&&SUCCEEDED(dc->CreateEffectGroup(&effectGroup_))&&
        SUCCEEDED(visual_->SetContent(swapChain_.Get()))&&SUCCEEDED(visual_->SetEffect(effectGroup_.Get()));
}
bool CompositionSurface::BindWindow(HWND w){
    auto d=device_->CompositionDevice();
    return SUCCEEDED(d->CreateTargetForHwnd(w,TRUE,&target_))&&SUCCEEDED(target_->SetRoot(visual_.Get()))&&SUCCEEDED(d->Commit());
}
void CompositionSurface::UnbindWindow(){
    if(target_){target_->SetRoot(nullptr);target_.Reset();device_->CompositionDevice()->Commit();}
}
void CompositionSurface::Shutdown(){
    UnbindWindow();
    if(context_) context_->SetTarget(nullptr);
    targetBitmap_.Reset();context_.Reset();visual_.Reset();effectGroup_.Reset();swapChain_.Reset();
    surfaceWidth_=surfaceHeight_=0;device_=nullptr;
}
bool CompositionSurface::EnsureSurface(int w,int h){
    if(w==Width()&&h==Height()&&targetBitmap_) return true;
    context_->SetTarget(nullptr);targetBitmap_.Reset();
    Microsoft::WRL::ComPtr<IDXGISurface> surface;
    D2D1_BITMAP_PROPERTIES1 props{};
    props.pixelFormat={DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED};
    props.dpiX=props.dpiY=96;
    props.bitmapOptions=D2D1_BITMAP_OPTIONS_TARGET|D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
    if(FAILED(swapChain_->ResizeBuffers(2,w,h,DXGI_FORMAT_UNKNOWN,0))||
       FAILED(swapChain_->GetBuffer(0,IID_PPV_ARGS(&surface)))||
       FAILED(context_->CreateBitmapFromDxgiSurface(surface.Get(),&props,&targetBitmap_))) return false;
    context_->SetTarget(targetBitmap_.Get());surfaceWidth_=w;surfaceHeight_=h;
    return true;
}
}
