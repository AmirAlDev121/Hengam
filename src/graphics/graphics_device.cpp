#include "graphics_device.hpp"
#include <initializer_list>
namespace hengam {
bool GraphicsDevice::Initialize(HINSTANCE){
    for(auto type:{D3D_DRIVER_TYPE_HARDWARE,D3D_DRIVER_TYPE_WARP}){
        if(SUCCEEDED(D3D11CreateDevice(nullptr,type,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            nullptr,0,D3D11_SDK_VERSION,&d3dDevice_,nullptr,nullptr))) break;
    }
    return d3dDevice_&&SUCCEEDED(d3dDevice_.As(&dxgiDevice_))&&
        SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory_.GetAddressOf()))&&
        SUCCEEDED(factory_->CreateDevice(dxgiDevice_.Get(),&d2dDevice_))&&
        SUCCEEDED(DCompositionCreateDevice(dxgiDevice_.Get(),IID_PPV_ARGS(&composition_)));
}
void GraphicsDevice::Shutdown(){
    composition_.Reset();d2dDevice_.Reset();factory_.Reset();dxgiDevice_.Reset();d3dDevice_.Reset();
}
}
