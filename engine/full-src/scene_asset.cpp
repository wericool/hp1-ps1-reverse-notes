#include "scene_asset.h"
#include <windows.h>
#include <wincodec.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <map>
#include <sstream>
#include <utility>

namespace hp1native { namespace {
template<class T> struct Com {
    T* p=nullptr; ~Com(){if(p)p->Release();}
    T** put(){return &p;} T* operator->()const{return p;}
};
bool wic_error(HRESULT hr,const char* where,std::string& error) {
    if(SUCCEEDED(hr))return false;
    char s[128]{}; std::snprintf(s,sizeof(s),"%s: HRESULT 0x%08lX",where,static_cast<unsigned long>(hr));
    error=s; return true;
}
bool load_png(const std::filesystem::path& path,Mesh& mesh,std::string& error) {
    Com<IWICImagingFactory> factory; Com<IWICBitmapDecoder> decoder;
    Com<IWICBitmapFrameDecode> frame; Com<IWICFormatConverter> convert;
    if(wic_error(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
        IID_IWICImagingFactory,reinterpret_cast<void**>(factory.put())),"WIC factory",error))return false;
    if(wic_error(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,
        WICDecodeMetadataCacheOnDemand,decoder.put()),"PNG decoder",error))return false;
    if(wic_error(decoder->GetFrame(0,frame.put()),"PNG frame",error))return false;
    UINT w=0,h=0;
    if(wic_error(frame->GetSize(&w,&h),"PNG size",error))return false;
    if(!w||!h||w>8192||h>8192||static_cast<std::uint64_t>(w)*h>16u*1024u*1024u) {
        error="Texture dimensions exceed the native importer bound";return false;
    }
    if(wic_error(factory->CreateFormatConverter(convert.put()),"PNG converter",error))return false;
    if(wic_error(convert->Initialize(frame.p,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,
        nullptr,0,WICBitmapPaletteTypeCustom),"PNG RGBA",error))return false;
    mesh.rgba.resize(static_cast<std::size_t>(w)*h*4);
    if(wic_error(convert->CopyPixels(nullptr,w*4,static_cast<UINT>(mesh.rgba.size()),mesh.rgba.data()),
        "PNG pixels",error))return false;
    mesh.texture_width=w;mesh.texture_height=h;return true;
}
int obj_index(const std::string& token,std::size_t count) {
    std::size_t used=0; const int n=std::stoi(token,&used);
    if(used!=token.size()||!n||count>static_cast<std::size_t>(std::numeric_limits<int>::max()))return -1;
    const auto i=n>0 ? static_cast<long long>(n)-1:static_cast<long long>(count)+n;
    return i>=0&&i<static_cast<long long>(count)?static_cast<int>(i):-1;
}
} // namespace

bool load_rgba_png(const std::filesystem::path& path,std::vector<std::uint8_t>& pixels,
                   std::uint32_t& width,std::uint32_t& height,std::string& error) {
    Mesh image;
    if(!load_png(path,image,error))return false;
    pixels=std::move(image.rgba);width=image.texture_width;height=image.texture_height;
    return true;
}

bool load_scene_asset(const std::filesystem::path& obj,SceneAsset& out,std::string& error) {
    try {
        std::ifstream input(obj); if(!input){error="Cannot open scene OBJ";return false;}
        std::error_code ec; if(std::filesystem::file_size(obj,ec)>64u*1024u*1024u||ec) {
            error="Invalid or oversized scene OBJ";return false;
        }
        SceneAsset result; result.source=obj;
        std::vector<Vec3> positions; std::vector<std::pair<float,float>> texcoords;
        std::map<std::pair<int,int>,std::uint32_t> unique;
        std::string line;
        while(std::getline(input,line)) {
            if(line.size()>16384)throw std::runtime_error("oversized line");
            std::istringstream fields(line);std::string type;fields>>type;
            if(type=="v") {
                Vec3 v; if(!(fields>>v.x>>v.y>>v.z)||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z))
                    throw std::runtime_error("invalid position");
                positions.push_back(v); // source worldY is up, same as assembled HP1 characters
                if(positions.size()>2000000)throw std::runtime_error("too many positions");
            } else if(type=="vt") {
                float u=0,v=0;if(!(fields>>u>>v)||!std::isfinite(u)||!std::isfinite(v))
                    throw std::runtime_error("invalid UV");
                texcoords.emplace_back(u,1.0f-v); // OBJ bottom-up -> D3D top-down
                if(texcoords.size()>2000000)throw std::runtime_error("too many UVs");
            } else if(type=="f") {
                std::vector<std::uint32_t> corners;std::string token;
                while(fields>>token) {
                    const auto slash=token.find('/');
                    if(slash==std::string::npos)throw std::runtime_error("textured face has no UV");
                    const auto second=token.find('/',slash+1);
                    const int pi=obj_index(token.substr(0,slash),positions.size());
                    const int ti=obj_index(token.substr(slash+1,second==std::string::npos ? second:second-slash-1),texcoords.size());
                    if(pi<0||ti<0)throw std::runtime_error("face index outside asset");
                    const auto key=std::make_pair(pi,ti);const auto found=unique.find(key);
                    std::uint32_t id=0;
                    if(found!=unique.end())id=found->second;
                    else {
                        id=static_cast<std::uint32_t>(result.mesh.vertices.size());
                        const auto& p=positions[pi];const auto& t=texcoords[ti];
                        result.mesh.vertices.push_back({p.x,p.y,p.z,t.first,t.second});result.vertex_position.push_back(std::uint32_t(pi));unique.emplace(key,id);
                    }
                    corners.push_back(id);if(corners.size()>4)throw std::runtime_error("only original triangles/quads supported");
                }
                if(corners.size()<3)throw std::runtime_error("face has too few corners");
                for(std::size_t i=1;i+1<corners.size();++i)
                    result.mesh.indices.insert(result.mesh.indices.end(),{corners[0],corners[i],corners[i+1]});
                ++result.source_faces;
                if(result.mesh.indices.size()>12000000)throw std::runtime_error("too many triangles");
            }
        }
        if(input.bad()||positions.empty()||result.mesh.indices.empty()) {
            error="Scene is empty or unreadable";return false;
        }
        result.source_vertices=positions.size();result.positions=positions;result.texcoords=texcoords;result.minimum=result.maximum=positions.front();
        for(const auto& p:positions) {
            result.minimum={std::min(result.minimum.x,p.x),std::min(result.minimum.y,p.y),std::min(result.minimum.z,p.z)};
            result.maximum={std::max(result.maximum.x,p.x),std::max(result.maximum.y,p.y),std::max(result.maximum.z,p.z)};
        }
        auto png=obj;png.replace_extension(L".PNG");
        if(!load_png(png,result.mesh,error))return false;
        out=std::move(result);return true;
    } catch(const std::exception& e){error=std::string("Scene importer: ")+e.what();return false;}
}

bool save_rgba_png(const std::filesystem::path& path,const std::vector<std::uint8_t>& pixels,
                   std::uint32_t width,std::uint32_t height,std::string& error) {
    if(!width||!height||width>8192||height>8192||pixels.size()!=static_cast<std::size_t>(width)*height*4) {
        error="Invalid capture pixel buffer";return false;
    }
    Com<IWICImagingFactory> factory;Com<IWICStream> stream;Com<IWICBitmapEncoder> encoder;
    Com<IWICBitmapFrameEncode> frame;Com<IPropertyBag2> properties;
    if(wic_error(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
        IID_IWICImagingFactory,reinterpret_cast<void**>(factory.put())),"WIC factory",error))return false;
    if(wic_error(factory->CreateStream(stream.put()),"PNG output stream",error))return false;
    if(wic_error(stream->InitializeFromFilename(path.c_str(),GENERIC_WRITE),"PNG output file",error))return false;
    if(wic_error(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,encoder.put()),"PNG encoder",error))return false;
    if(wic_error(encoder->Initialize(stream.p,WICBitmapEncoderNoCache),"PNG initialize",error))return false;
    if(wic_error(encoder->CreateNewFrame(frame.put(),properties.put()),"PNG new frame",error))return false;
    if(wic_error(frame->Initialize(properties.p),"PNG frame initialize",error))return false;
    if(wic_error(frame->SetSize(width,height),"PNG capture size",error))return false;
    WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;
    if(wic_error(frame->SetPixelFormat(&format),"PNG capture format",error))return false;
    if(!IsEqualGUID(format,GUID_WICPixelFormat32bppBGRA)){error="PNG encoder does not accept straight BGRA";return false;}
    std::vector<std::uint8_t> bgra=pixels;
    for(std::size_t i=0;i<bgra.size();i+=4)std::swap(bgra[i],bgra[i+2]);
    if(wic_error(frame->WritePixels(height,width*4,static_cast<UINT>(pixels.size()),
        bgra.data()),"PNG capture pixels",error))return false;
    if(wic_error(frame->Commit(),"PNG frame commit",error))return false;
    if(wic_error(encoder->Commit(),"PNG file commit",error))return false;
    return true;
}
} // namespace hp1native
