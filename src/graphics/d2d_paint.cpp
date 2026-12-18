#include "d2d_paint.hpp"
#include "resource_ids.hpp"
#include <initializer_list>
namespace hengam {
using Microsoft::WRL::ComPtr;
bool D2DPaint::Initialize(GraphicsDevice&,HINSTANCE instance){
    if(FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(writeFactory_.GetAddressOf())))) return false;
    // Embedded font first, then an installed Vazirmatn, otherwise Segoe UI.
    if(!LoadEmbeddedFont(instance)){
        ComPtr<IDWriteFontCollection> installed;
        if(SUCCEEDED(writeFactory_->GetSystemFontCollection(&installed))) SelectFamily(installed.Get());
    }
    return true;
}
bool D2DPaint::SelectFamily(IDWriteFontCollection* fonts){
    for(const wchar_t* family:{L"Vazirmatn UI",L"Vazirmatn"}){
        UINT32 index=0;
        BOOL exists=FALSE;
        if(SUCCEEDED(fonts->FindFamilyName(family,&index,&exists))&&exists){name_=family;return true;}
    }
    return false;
}
bool D2DPaint::LoadEmbeddedFont(HINSTANCE instance){
    HRSRC resource=FindResourceW(instance,MAKEINTRESOURCEW(IDR_VAZIRMATN),RT_RCDATA);
    if(!resource) return false;
    const DWORD size=SizeofResource(instance,resource);
    HGLOBAL memory=LoadResource(instance,resource);
    const void* data=memory?LockResource(memory):nullptr;
    if(!data||size<128) return false;
    ComPtr<IDWriteFactory5> f;
    ComPtr<IDWriteFontFile> file;
    ComPtr<IDWriteFontSetBuilder1> builder;
    ComPtr<IDWriteFontSet> set;
    ComPtr<IDWriteFontCollection1> fonts;
    if(FAILED(writeFactory_.As(&f))||FAILED(f->CreateInMemoryFontFileLoader(&loader_))) return false;
    if(FAILED(f->RegisterFontFileLoader(loader_.Get()))){loader_.Reset();return false;}
    if(FAILED(loader_->CreateInMemoryFontFileReference(f.Get(),data,size,nullptr,&file))||
       FAILED(f->CreateFontSetBuilder(&builder))||FAILED(builder->AddFontFile(file.Get()))||
       FAILED(builder->CreateFontSet(&set))||FAILED(f->CreateFontCollectionFromFontSet(set.Get(),&fonts))||
       !SelectFamily(fonts.Get())) return false;
    fontCollection_=fonts;
    return true;
}
void D2DPaint::Shutdown(){
    fontCollection_.Reset();
    if(loader_&&writeFactory_) writeFactory_->UnregisterFontFileLoader(loader_.Get());
    loader_.Reset();writeFactory_.Reset();name_=L"Segoe UI";
}
IDWriteTextFormat* D2DPaint::CreateFormat(float size,DWRITE_FONT_WEIGHT weight,DWRITE_TEXT_ALIGNMENT align,DWRITE_PARAGRAPH_ALIGNMENT vertical){
    IDWriteTextFormat* fmt=nullptr;
    if(FAILED(writeFactory_->CreateTextFormat(name_.c_str(),fontCollection_.Get(),weight,DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,size,L"fa-IR",&fmt))) return nullptr;
    fmt->SetReadingDirection(DWRITE_READING_DIRECTION_RIGHT_TO_LEFT);
    fmt->SetTextAlignment(align);fmt->SetParagraphAlignment(vertical);fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    return fmt;
}
void D2DPaint::DrawText(ID2D1DeviceContext* c,const std::wstring& s,IDWriteTextFormat* f,D2D1_RECT_F r,D2D1_COLOR_F color){
    ComPtr<ID2D1SolidColorBrush> b;
    if(f&&SUCCEEDED(c->CreateSolidColorBrush(color,&b))) c->DrawTextW(s.c_str(),UINT32(s.size()),f,r,b.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
}
void D2DPaint::FillRoundedRect(ID2D1DeviceContext* c,D2D1_RECT_F r,float radius,D2D1_COLOR_F color){
    ComPtr<ID2D1SolidColorBrush> b;
    if(SUCCEEDED(c->CreateSolidColorBrush(color,&b))) c->FillRoundedRectangle(D2D1::RoundedRect(r,radius,radius),b.Get());
}
void D2DPaint::DrawRoundedRect(ID2D1DeviceContext* c,D2D1_RECT_F r,float radius,D2D1_COLOR_F color,float width){
    ComPtr<ID2D1SolidColorBrush> b;
    if(SUCCEEDED(c->CreateSolidColorBrush(color,&b))) c->DrawRoundedRectangle(D2D1::RoundedRect(r,radius,radius),b.Get(),width);
}
void D2DPaint::DrawLine(ID2D1DeviceContext* c,D2D1_POINT_2F a,D2D1_POINT_2F z,D2D1_COLOR_F color,float width){
    ComPtr<ID2D1SolidColorBrush> b;
    if(SUCCEEDED(c->CreateSolidColorBrush(color,&b))) c->DrawLine(a,z,b.Get(),width);
}
D2D1_SIZE_F D2DPaint::MeasureText(ID2D1DeviceContext*,const std::wstring& s,IDWriteTextFormat* f,float w){
    ComPtr<IDWriteTextLayout> layout;DWRITE_TEXT_METRICS m{};
    if(f&&SUCCEEDED(writeFactory_->CreateTextLayout(s.c_str(),UINT32(s.size()),f,w,10000,&layout))) layout->GetMetrics(&m);
    return {m.width,m.height};
}
namespace {
const Palette kLightPalette{0xf8f6f1,0xe5e0d5,0xe5e0d5,0x2b2b2b,0x8a8a8a,0x777777,0xb08d57,0xc0392b,0xece8de};
const Palette kDarkPalette{0x1e1e1e,0x333333,0x333333,0xe8e8e8,0x9a9a9a,0x9a9a9a,0xc9a86a,0xe06c5a,0x2b2b2b};
}
void D2DPaint::SetAppearance(Theme theme,int textScalePercent){
    theme_=theme;textScalePercent_=ClampTextScale(textScalePercent);
}
const Palette& D2DPaint::Colors() const{
    return theme_==Theme::Dark?kDarkPalette:kLightPalette;
}
}
