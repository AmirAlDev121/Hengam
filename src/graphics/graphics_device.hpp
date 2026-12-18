#pragma once
#include <windows.h>
#include <d2d1_1.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <wrl/client.h>
namespace hengam {
class GraphicsDevice {
public:
    bool Initialize(HINSTANCE instance);
    void Shutdown();
    // True after a driver reset or update, or if creating the devices failed.
    bool IsLost() const { return !composition_ || FAILED(d3dDevice_->GetDeviceRemovedReason()); }
    ID2D1Factory1* D2DFactory() const { return factory_.Get(); }
    ID2D1Device* D2DDevice() const { return d2dDevice_.Get(); }
    IDXGIDevice* DxgiDevice() const { return dxgiDevice_.Get(); }
    ID3D11Device* D3DDevice() const { return d3dDevice_.Get(); }
    IDCompositionDevice* CompositionDevice() const { return composition_.Get(); }
private:
    Microsoft::WRL::ComPtr<ID2D1Factory1> factory_;
    Microsoft::WRL::ComPtr<ID3D11Device> d3dDevice_;
    Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice_;
    Microsoft::WRL::ComPtr<ID2D1Device> d2dDevice_;
    Microsoft::WRL::ComPtr<IDCompositionDevice> composition_;
};
}  // namespace hengam
