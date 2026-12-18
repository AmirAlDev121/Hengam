#include "card_motion.hpp"
#include <algorithm>
#include <cmath>
namespace hengam {
namespace {
double duration(double ms){
    BOOL animate=TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animate,0);
    return animate?ms:0;
}
}
void CardMotion::Attach(IDCompositionDevice* d,IDCompositionVisual* v,IDCompositionEffectGroup* g){
    device_=d;visual_=v;effects_=g;HideNow();
}
void CardMotion::ApplyFrame(int alpha,int offset){
    alpha_=alpha;
    if(!device_) return;
    effects_->SetOpacity(alpha/255.f);
    visual_->SetOffsetY(float(direction_*offset));
    device_->Commit();
}
void CardMotion::BeginShow(int distance,int dir,double ms){
    phase_=Phase::Showing;slideDistance_=distance;direction_=dir;
    startTick_=GetTickCount64();showDurationMs_=duration(ms);Tick();
}
void CardMotion::BeginHide(int alpha,int distance,int dir,double ms){
    phase_=Phase::Hiding;slideDistance_=distance;direction_=dir;hideStartAlpha_=alpha;
    startTick_=GetTickCount64();hideDurationMs_=duration(ms);Tick();
}
void CardMotion::HideNow(){phase_=Phase::Hidden;ApplyFrame(0,0);}
bool CardMotion::Tick(){
    if(!IsAnimating()) return true;
    bool show=phase_==Phase::Showing;
    double ms=show?showDurationMs_:hideDurationMs_;
    double t=ms>0?std::clamp(double(GetTickCount64()-startTick_)/ms,0.,1.):1.;
    double eased=1-std::pow(1-t,3);
    double amount=show?eased:1-eased;
    ApplyFrame(int(std::round(amount*(show?255:hideStartAlpha_))),int(std::round((1-amount)*slideDistance_)));
    if(t>=1) phase_=show?Phase::Shown:Phase::Hidden;
    return !IsAnimating();
}
}
