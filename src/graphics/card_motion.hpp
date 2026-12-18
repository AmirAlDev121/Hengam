#pragma once
#include <windows.h>
#include <d2d1_1.h>
#include <dcomp.h>
#include <cstdint>
namespace hengam {
class CardMotion {
public:
    enum class Phase : std::uint8_t { Hidden, Showing, Shown, Hiding };
    CardMotion() = default;
    void Attach(IDCompositionDevice* device, IDCompositionVisual* visual, IDCompositionEffectGroup* effects);
    void BeginShow(int slideDistance, int direction, double durationMs = 125.0);
    void BeginHide(int startAlpha, int slideDistance, int direction, double durationMs = 85.0);
    void HideNow();
    bool IsVisible() const { return phase_ != Phase::Hidden; }
    bool IsAnimating() const { return phase_ == Phase::Showing || phase_ == Phase::Hiding; }
    Phase phase() const { return phase_; }
    int alpha() const { return alpha_; }
    void ApplyFrame(int alpha, int offset);
    bool Tick();
private:
    IDCompositionDevice* device_ = nullptr;
    IDCompositionVisual* visual_ = nullptr;
    IDCompositionEffectGroup* effects_ = nullptr;
    Phase phase_ = Phase::Hidden;
    ULONGLONG startTick_ = 0;
    int hideStartAlpha_ = 255;
    int slideDistance_ = 6;
    int direction_ = 1;
    double showDurationMs_ = 125.0;
    double hideDurationMs_ = 85.0;
    int alpha_ = 0;
};
}  // namespace hengam
