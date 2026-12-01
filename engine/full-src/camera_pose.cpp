#include "camera_pose.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace hp1native {
namespace {
std::uint32_t read_word(const std::vector<std::uint8_t>& data,std::size_t offset) {
    if(offset>data.size()||data.size()-offset<4) throw std::runtime_error("Camera table source extent");
    return std::uint32_t(data[offset])|(std::uint32_t(data[offset+1])<<8)|
           (std::uint32_t(data[offset+2])<<16)|(std::uint32_t(data[offset+3])<<24);
}
std::int16_t half(std::uint32_t bits) {
    const auto value=std::uint16_t(bits);std::int16_t result;std::memcpy(&result,&value,2);return result;
}
std::int32_t signed_bits(std::uint32_t bits) {
    std::int32_t result;std::memcpy(&result,&bits,4);return result;
}
std::int64_t floor_shift(std::int64_t value,unsigned bits) {
    const auto divisor=std::int64_t(1)<<bits;
    return value>=0?value/divisor:-((-value+divisor-1)/divisor);
}
std::int32_t multiply12(std::int32_t a,std::int32_t b) {
    return static_cast<std::int32_t>(floor_shift(std::int64_t(a)*b,12));
}
std::int32_t gpf(std::int32_t ir0,std::int32_t ir) {
    return std::clamp(multiply12(ir0,ir),-32768,32767);
}
std::array<std::int32_t,2> sdk_trig(const SourceCameraTables& tables,std::int16_t angle) {
    //5DD04/5DF44: look up the magnitude, negate only the sine for negative
    //signed half angles. Do not substitute the separate eye's sine table.
    const auto magnitude=angle<0?-std::int32_t(angle):std::int32_t(angle);
    const auto& pair=tables.sdk_sine_cosine[std::uint32_t(magnitude)&4095];
    if(pair[0]<-4096||pair[0]>4096||pair[1]<-4096||pair[1]>4096)
        throw std::runtime_error("Camera SDK trigonometry outside admitted range");
    return {angle<0?-std::int32_t(pair[0]):std::int32_t(pair[0]),pair[1]};
}
std::int32_t sine(const SourceCameraTables& tables,std::int32_t angle) {
    const auto value=tables.eye_sine[std::uint32_t(angle)&4095];
    if(value<-4096||value>4096) throw std::runtime_error("Camera eye trigonometry outside admitted range");
    return value;
}
std::array<std::int16_t,9> sdk_camera_rotation(const SourceCameraTables& tables,
                                             const std::array<std::int16_t,3>& angle) {
    const auto x=sdk_trig(tables,angle[0]),y=sdk_trig(tables,angle[1]),z=sdk_trig(tables,2048);
    const auto sx=x[0],cx=x[1],sy=y[0],cy=y[1],sz=z[0],cz=z[1];
    //Native arithmetic of the four actual GPF operations in5DD04. Each
    //intermediate is original signed IR precision before the later additions.
    const auto t0=gpf(cx,sy),t1=gpf(cx,sz),t2=gpf(cx,cz);
    const auto t3=gpf(sx,sy),t4=gpf(sx,sz),t5=gpf(sx,cz);
    const auto a0=gpf(cy,cz),a1=gpf(t3,cz),a2=gpf(t0,cz);
    const auto b0=gpf(cy,sz),b1=gpf(t3,sz),b2=gpf(t0,sz);
    return {half(std::uint32_t(a0)),half(std::uint32_t(-b0)),half(std::uint32_t(sy)),
        half(std::uint32_t(a1+t1)),half(std::uint32_t(t2-b1)),half(std::uint32_t(-multiply12(cy,sx))),
        half(std::uint32_t(t4-a2)),half(std::uint32_t(t5+b2)),half(std::uint32_t(multiply12(cy,cx)))};
}
void apply_roll(const SourceCameraTables& tables,std::int16_t roll,
                std::array<std::int16_t,9>& rotation) {
    const auto trig=sdk_trig(tables,roll);
    //5DF44([0,0,roll]) and5E1D4: left-multiply the base view by this
    //rotation. GTE MVMVA sums products before its one shift and IR clamp.
    const std::array<std::int32_t,9> left{trig[1],-trig[0],0,trig[0],trig[1],0,0,0,4096};
    auto result=rotation;
    for(unsigned row=0;row<3;++row) for(unsigned col=0;col<3;++col) {
        std::int64_t sum=0;
        for(unsigned k=0;k<3;++k) sum+=std::int64_t(left[row*3+k])*rotation[k*3+col];
        result[row*3+col]=static_cast<std::int16_t>(std::clamp(floor_shift(sum,12),std::int64_t(-32768),std::int64_t(32767)));
    }
    rotation=result;
}
} // namespace

bool load_source_camera_tables(const std::filesystem::path& path,SourceCameraTables& out,std::string& error) {
    error.clear();
    try {
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        if(!file) throw std::runtime_error("Camera table executable open failed");
        const auto bytes=file.tellg();
        if(bytes<0x800||bytes>4*1024*1024) throw std::runtime_error("Camera table executable size");
        std::vector<std::uint8_t> data(static_cast<std::size_t>(bytes));file.seekg(0);
        file.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size()));
        if(!file||std::memcmp(data.data(),"PS-X EXE",8)) throw std::runtime_error("Camera table executable format");
        struct SourceBody {std::uint32_t address,size;std::uint64_t checksum;};
        const SourceBody originals[]={
            {0x240D4,0xF0,0xDDD032396671329BULL},{0x13C90,0x17C,0x4D8E54C91FAA0625ULL},
            {0x5DD04,0x210,0xEA1FA225DB450DEFULL},{0x5DF44,0x28C,0xB57FA066CA57EDACULL},
            {0x5E1D4,0x10C,0x1D76D3160C5B7C69ULL},{0x5DBA4,0x160,0xD5047A825D706BCFULL}};
        for(const auto& body:originals) {
            const auto begin=body.address-0x10000+0x800;
            if(begin>data.size()||body.size>data.size()-begin) throw std::runtime_error("Camera source body extent");
            std::uint64_t checksum=14695981039346656037ULL;
            for(std::uint32_t i=0;i<body.size;++i) checksum=(checksum^data[begin+i])*1099511628211ULL;
            if(checksum!=body.checksum) throw std::runtime_error("Original camera source body differs");
        }
        SourceCameraTables tables;
        for(std::uint32_t i=0;i<4096;++i) {
            //Read each s16 through an in-bounds word, including the final half.
            const auto eye_offset=0x6C940-0x10000+0x800+i*2;
            if(eye_offset+2>data.size()) throw std::runtime_error("Camera eye table extent");
            tables.eye_sine[i]=half(std::uint32_t(data[eye_offset])|(std::uint32_t(data[eye_offset+1])<<8));
            const auto packed=read_word(data,0x7110C-0x10000+0x800+i*4);
            tables.sdk_sine_cosine[i]={half(packed),half(packed>>16)};
            if(tables.eye_sine[i]<-4096||tables.eye_sine[i]>4096||
               tables.sdk_sine_cosine[i][0]<-4096||tables.sdk_sine_cosine[i][0]>4096||
               tables.sdk_sine_cosine[i][1]<-4096||tables.sdk_sine_cosine[i][1]>4096)
                throw std::runtime_error("Camera source table range");
        }
        tables.ready=true;out=tables;return true;
    } catch(const std::exception& ex) {error=ex.what();return false;}
}

static bool prepare_source_camera_view_impl(const SourceCameraTables& tables,const ActorInstancePose& pose,
                                const std::array<std::int32_t,3>* cached_eye,SourceCameraView& out,std::string& error) {
    error.clear();
    try {
        if(!tables.ready) throw std::runtime_error("Camera tables are not ready");
        SourceCameraView view;view.source_pose=pose;
        for(unsigned i=0;i<3;++i) view.euler[i]=half(std::uint32_t(floor_shift(pose.angles_q12[i],12)));
        const auto pitch=std::int32_t(view.euler[0]),yaw=std::int32_t(view.euler[1]);
        const auto cosine_pitch=sine(tables,-pitch+1024),sine_yaw=sine(tables,yaw),cosine_yaw=sine(tables,yaw+1024);
        const std::int32_t offset[]={
            static_cast<std::int32_t>(floor_shift(std::int64_t(sine_yaw)*cosine_pitch,14)),
            static_cast<std::int32_t>(floor_shift(sine(tables,-pitch),2)),
            static_cast<std::int32_t>(floor_shift(std::int64_t(cosine_yaw)*cosine_pitch,14))};
        for(unsigned i=0;i<3;++i) {
            view.eye_source[i]=cached_eye?(*cached_eye)[i]:signed_bits(std::uint32_t(pose.position[i])-std::uint32_t(offset[i]));
            if(view.eye_source[i]==std::numeric_limits<std::int32_t>::min())
                throw std::runtime_error("Original camera split-vector INT_MIN is outside supported extent");
            const auto high=(-std::int64_t(view.eye_source[i]))/32768;
            if(high<-32768||high>32767)
                throw std::runtime_error("Original camera split-vector signed-half high component is outside supported extent");
        }
        view.rotation_q12=sdk_camera_rotation(tables,view.euler);
        if(pose.angles_q12[2]!=0) apply_roll(tables,view.euler[2],view.rotation_q12);
        for(unsigned row=0;row<3;++row) {
            std::int64_t sum=0;
            for(unsigned col=0;col<3;++col)
                sum+=std::int64_t(view.rotation_q12[row*3+col])*(-std::int64_t(view.eye_source[col]));
            view.translation_source[row]=signed_bits(static_cast<std::uint32_t>(floor_shift(sum,12)));
        }
        //The only presentation-axis change is D3D's upward clip-space Y;
        //preserve the original horizontal direction and positive camera depth.
        for(unsigned row=0;row<3;++row) {
            const float sign=row==1?-1.0f:1.0f;
            for(unsigned col=0;col<3;++col)
                view.view[col*4+row]=sign*float(view.rotation_q12[row*3+col])/4096.0f;
            view.view[12+row]=sign*float(view.translation_source[row])/1024.0f;
        }
        view.view[15]=1;
        view.eye={float(view.eye_source[0])/1024.0f,float(view.eye_source[1])/1024.0f,float(view.eye_source[2])/1024.0f};
        view.right={view.view[0],view.view[4],view.view[8]};
        view.up={view.view[1],view.view[5],view.view[9]};
        view.forward={view.view[2],view.view[6],view.view[10]};
        out=view;return true;
    } catch(const std::exception& ex) {error=ex.what();return false;}
}
bool prepare_source_camera_view(const SourceCameraTables& tables,const ActorInstancePose& pose,
    SourceCameraView& out,std::string& error){return prepare_source_camera_view_impl(tables,pose,nullptr,out,error);}
bool prepare_source_camera_view_from_eye(const SourceCameraTables& tables,const ActorInstancePose& pose,
    const std::array<std::int32_t,3>& eye,SourceCameraView& out,std::string& error){
    return prepare_source_camera_view_impl(tables,pose,&eye,out,error);
}
} // namespace hp1native
