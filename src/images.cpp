#include "presentation.hpp"
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <stdexcept>

namespace mandate {
Image Image::embedded(unsigned id){
    using Microsoft::WRL::ComPtr;
    auto check=[](HRESULT code){
        if(FAILED(code))throw std::runtime_error("Could not decode title artwork");
    };
    const HMODULE module=GetModuleHandleW(nullptr);
    auto resource=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
    if(!resource)throw std::runtime_error("Missing title artwork");
    auto bytes=static_cast<BYTE*>(LockResource(LoadResource(module,resource)));
    if(!bytes)throw std::runtime_error("Could not open title artwork");
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> rgba;
    check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
    check(factory->CreateStream(&stream));
    check(stream->InitializeFromMemory(bytes,SizeofResource(module,resource)));
    check(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,&decoder));
    check(decoder->GetFrame(0,&frame));
    check(factory->CreateFormatConverter(&rgba));
    check(rgba->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,
        nullptr,0,WICBitmapPaletteTypeCustom));
    Image image;
    check(rgba->GetSize(&image.w,&image.h));
    image.data.resize(image.w*image.h);
    check(rgba->CopyPixels(nullptr,4*image.w,4*image.w*image.h,
        reinterpret_cast<BYTE*>(image.data.data())));
    return image;
}

Image Image::crop(meridian::pixels::Rect r) const{
    Image part{r.width,r.height,{}};
    part.data.resize(r.width*r.height);
    for(unsigned y=0;y<r.height;y++)
        std::copy_n(data.data()+(y+r.y)*w+r.x,r.width,part.data.data()+y*r.width);
    return part;
}

// The SDK's nearest-texel overlay is right for terrain but can erase fine type.
// Integrate each output pixel over its area with alpha-weighted RGB. The units
// below are 1/width and 1/height of a source texel, so all overlaps are exact.
std::vector<uint32_t> Image::shrink(unsigned width,unsigned height) const{
    if(width==w && height==h)return data;
    std::vector<uint32_t> out(width*height);
    const auto area=w*h;
    for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++){
        const unsigned l=x*w,r=l+w,t=y*h,b=t+h;
        uint64_t alpha=0,red=0,green=0,blue=0;
        for(unsigned j=t/height;j*height<b;j++){
            const auto dy=std::min(b,(j+1)*height)-std::max(t,j*height);
            for(unsigned i=l/width;i*width<r;i++){
                const auto dx=std::min(r,(i+1)*width)-std::max(l,i*width);
                const auto color=data[j*w+i];
                const uint64_t weight=uint64_t(color>>24)*dx*dy;
                alpha+=weight;
                red+=weight*(color&255);
                green+=weight*((color>>8)&255);
                blue+=weight*((color>>16)&255);
            }
        }
        if(alpha)out[y*width+x]=uint32_t(red/alpha | ((green/alpha)<<8) |
            ((blue/alpha)<<16) | (((alpha+area/2)/area)<<24));
    }
    return out;
}
}

