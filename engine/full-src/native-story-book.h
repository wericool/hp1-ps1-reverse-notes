#pragma once
#include "native-story-image.h"
#include "scene_loader_entry.h"
#include "front_end_heap.h"
#include <memory>
namespace hp1native {
// Immutable render pose, not writable game state. The original156F8 draws
// the animated grid, resets14544 and draws a fixed underlying right page.
struct NativeBookDisplayPose {
    std::uint64_t generation=0,sequence=0;
    std::uint8_t flip_geometry=0;
    std::vector<std::uint8_t> animated_grid,animated_known,base_grid,base_known;
    std::shared_ptr<const NativeStoryImage> upper,lower,page;
};
enum class NativeStoryTextureOperation { LoadUpper,LoadLower,LoadPage,UpperToLower,LowerToUpper };
struct NativeStoryTextureTransfer {
    NativeStoryTextureOperation operation=NativeStoryTextureOperation::LoadUpper;
    std::uint64_t serial=0,sequence=0;
    std::shared_ptr<const NativeStoryImage> image;
};
struct NativeStoryBookSnapshot {
    bool initialized=false,loaded=false;
    std::uint64_t generation=0,sequence=0,grid_allocation_epoch=0,primitive_allocation_epoch=0;
    // Source78E98..78EC3; unknown bytes stay unknown, no backing guest RAM.
    std::array<std::uint8_t,44> bytes{},known{};
    std::vector<std::uint8_t> grid,grid_known;
    std::vector<std::uint8_t> primitive_storage,primitive_known;
    std::shared_ptr<const NativeStoryImage> story,page;
    //124A0 mode0: upper pixels+own CLUT; mode1: lower pixels+own CLUT.
    // Unloaded slices stay unknown (null), never fabricated black images.
    std::shared_ptr<const NativeStoryImage> upper_story,lower_story;
    bool story_chapter_known=false;
    std::uint32_t story_chapter=0;
    std::shared_ptr<const NativeBookDisplayPose> presentation;
    // Ordered source image operations; renderer consumption never erases or
    // rewrites the process owner. Copies include all256rows,not just pixels.
    std::vector<NativeStoryTextureTransfer> texture_transfers;
};
inline bool record_native_story_texture(NativeStoryBookSnapshot& book,NativeStoryTextureOperation operation,
    std::shared_ptr<const NativeStoryImage> image,std::uint64_t sequence,std::string& error){
    if(!book.generation||sequence<book.sequence||book.texture_transfers.size()==UINT64_MAX){error="Book texture transfer owner/order exhausted";return false;}
    try{book.texture_transfers.push_back({operation,book.texture_transfers.size()+1,sequence,std::move(image)});return true;}
    catch(const std::exception& e){error=e.what();return false;}
}
class NativeStoryBookProfile {
    FrontEndHeapProfile heap_;bool ready_=false;
public:
    bool ready()const noexcept{return ready_;}
    const FrontEndHeapProfile& heap()const noexcept{return heap_;}
    friend bool prepare_native_story_book(const std::filesystem::path&,NativeStoryBookProfile&,std::string&);
};
inline bool prepare_native_story_book(const std::filesystem::path& gam,NativeStoryBookProfile& out,std::string& error){
    NativeStoryBookProfile next;if(!prepare_front_end_heap(gam,next.heap_,error)){return false;}next.ready_=true;out=next;return true;
}
inline void story_put(NativeStoryBookSnapshot& s,unsigned offset,unsigned width,std::uint32_t value){
    for(unsigned b=0;b<width;++b){s.bytes[offset+b]=std::uint8_t(value>>(8*b));s.known[offset+b]=1;}
}
inline bool story_read(const NativeStoryBookSnapshot& s,unsigned offset,unsigned width,std::uint32_t& out){
    std::uint32_t value=0;for(unsigned b=0;b<width;++b){if(!s.known[offset+b]){return false;}value|=std::uint32_t(s.bytes[offset+b])<<(8*b);}out=value;return true;
}
inline bool initialize_native_story_book(const NativeStoryBookProfile& profile,const SceneLoaderEntryResult& entry,
    std::uint64_t generation,std::uint64_t sequence,NativeStoryBookSnapshot& out,std::string& error){
    if(!profile.ready()||out.initialized||!generation||!sequence||entry.filename.empty()){error="Book initialization actual scene entry unavailable";return false;}
    NativeStoryBookSnapshot next;next.generation=generation;next.sequence=sequence;
    bool chapter=false,busy=false,mode=false;
    for(const auto& w:entry.writes){
        if(w.pc==0x17880&&w.address==0x78ea8&&w.width==4){story_put(next,0x10,4,w.value);chapter=true;}
        if(w.pc==0x17894&&w.address==0x78eac&&w.width==2){story_put(next,0x14,2,w.value);busy=true;}
        if((w.pc==0x1788c||w.pc==0x178e8)&&w.address==0x78eb4&&w.width==1){story_put(next,0x1c,1,w.value);mode=true;}
        if(w.pc==0x1789c&&w.address==0x78eb9&&w.width==1){story_put(next,0x21,1,w.value);}
    }
    if(!chapter||!busy||!mode){error="Book entry chapter/busy/mode writer receipts missing";return false;}
    next.initialized=true;out=std::move(next);error.clear();return true;
}
// r607: source 0x1437C (ASL 0x203, close the book on chapter n): only while busy 78EAC (signed half) == 0: n % 100 == 0 -> 78EB7 := 1;
// 78EB5 := 1, 78EB8 := 1 (closing), 78EA8 := n, 78EAC := 2048, 78EB6 := 0, 78EB9 := 1; then 14450 (DrawSync + MoveImage lower := upper, mirrored on the slices;
// native presentation adapter). The closing flip itself is the existing per-frame update (native-book-current-update.h).
inline bool native_story_close(std::uint32_t chapter,std::uint64_t sequence,NativeStoryBookSnapshot& book,std::string& error){
    if(!book.initialized||sequence<=book.sequence){error="Book close current owner/order unavailable";return false;}
    std::uint32_t busy=0;if(!story_read(book,0x14,2,busy)){error="Book current busy half unknown";return false;}
    if(busy){error.clear();return true;}
    auto next=book;
    if(chapter%100==0)story_put(next,0x1f,1,1);
    story_put(next,0x1d,1,1);story_put(next,0x20,1,1);story_put(next,0x10,4,chapter);story_put(next,0x14,2,2048);
    story_put(next,0x1e,1,0);story_put(next,0x21,1,1);next.sequence=sequence;
    next.lower_story=next.upper_story; // 14450 MoveImage (768,0,256,256)->(768,256): lower slice := upper (unknown stays unknown)
    if(!record_native_story_texture(next,NativeStoryTextureOperation::UpperToLower,{},sequence,error))return false;
    book=std::move(next);error.clear();return true;
}
// Full actual142C4 chapter0 reset path, with native asset/texture staging in
// place of transient124A0 CD/VRAM transfer. Other chapters need later recovery.
inline bool native_story_command(const NativeStoryBookProfile& profile,std::uint32_t chapter,
    bool levelKnown,std::uint8_t level,const std::filesystem::path& archive,std::uint64_t sequence,
    OwnedFrontEndHeap& heap,NativeStoryBookSnapshot& book,std::string& error){
    if(!profile.ready()||!book.initialized||!heap.snapshot().known||book.generation!=heap.snapshot().generation||
       sequence<=book.sequence||sequence<=heap.snapshot().last_sequence){error="Book command current owner/heap/order unavailable";return false;}
    std::uint32_t busy=0;if(!story_read(book,0x14,2,busy)){error="Book current busy half unknown";return false;}
    if(busy){error.clear();return true;} // Original consumes stack but writes nothing.
    const auto storyFile=archive/("STORY"+std::to_string(chapter)+".IMG"); // source 0x14208 "STORY%d.IMG"
    if(chapter%100!=0){
        // Source 0x142C4 non-reset branch (chapter != multiple of 100): 78EB5=1, 78EA8=chapter, 14208(0) loads only the
        // story image, then 78EB8=0, busy 78EAC=0, 78EB6=1 and (chapter != 100) 78EB9=1. No grid reset, no heap, no PAGE.
        if(!book.loaded||!book.story){error="Book chapter change requires the loaded book owner";return false;}
        try{
            auto next=book;NativeStoryImage story;
            if(!load_native_story_image(storyFile,NativeStoryImageKind::Story,story,error)){return false;}
            story_put(next,0x1d,1,1);story_put(next,0x10,4,chapter);
            story_put(next,0x20,1,0);story_put(next,0x14,2,0);story_put(next,0x1e,1,1);story_put(next,0x21,1,1);
            next.story=std::make_shared<NativeStoryImage>(std::move(story));next.lower_story=next.story;
            next.story_chapter_known=true;next.story_chapter=chapter;next.sequence=sequence;
            if(!record_native_story_texture(next,NativeStoryTextureOperation::LoadLower,next.story,sequence,error))return false;
            book=std::move(next);error.clear();return true;
        }catch(const std::bad_alloc&){error="Book chapter transaction allocation refused";return false;}
    }
    if(!levelKnown){error="Book reset source level unavailable";return false;}
    try{
        auto next=book;auto nextHeap=heap;NativeStoryImage story,page;
        if(!load_native_story_image(storyFile,NativeStoryImageKind::Story,story,error)||
           !load_native_story_image(archive/"PAGE.IMG",NativeStoryImageKind::Page,page,error)){return false;}
        if(sequence>UINT64_MAX-2){error="Book allocation operation clock exhausted";return false;}
        FrontEndHeapResult grid,primitives;
        const auto generation=heap.snapshot().generation;
        if(!execute_front_end_heap(profile.heap(),{true,0x107d4,3432,0,generation,sequence+1,0},nextHeap,grid,error)||
           !execute_front_end_heap(profile.heap(),{true,0x107d4,5280,0,generation,sequence+2,0},nextHeap,primitives,error)){return false;}
        if(std::uint64_t(grid.value)+3432>heap.snapshot().upper||std::uint64_t(primitives.value)+5280>heap.snapshot().upper){error="Book persistent buffers outside native heap capacity";return false;}
        next.grid.assign(3432,0);next.grid_known.assign(3432,0);
        next.primitive_storage.assign(5280,0);next.primitive_known.assign(5280,0);
        //14544 initial reset amplitude0.144A0/5E2E4 only read LUT/math
        //scratch; its scalar result is multiplied by0. Native GTE scratch is
        //not retained. Opaque fourth half remains unknown at every vertex.
        for(unsigned row=0;row<13;++row){for(unsigned column=0;column<33;++column){
            const auto at=8*(33*row+column);const std::array<std::int32_t,3> pos{{-2048+128*std::int32_t(column),0,-768+128*std::int32_t(row)}};
            for(unsigned axis=0;axis<3;++axis){for(unsigned b=0;b<2;++b){next.grid[at+2*axis+b]=std::uint8_t(std::uint16_t(pos[axis])>>(8*b));next.grid_known[at+2*axis+b]=1;}}
        }}
        story_put(next,0x24,4,grid.value);story_put(next,0x28,4,primitives.value);story_put(next,0x22,1,level);
        story_put(next,0,4,level==7?29700u:26520u);story_put(next,4,4,level==7?5900u:1920u);story_put(next,8,4,level==7?22750u:35730u);
        story_put(next,0x1e,1,0);story_put(next,0x20,1,0);story_put(next,0x16,2,0);story_put(next,0x18,2,0);story_put(next,0x1a,2,0);
        story_put(next,0x1d,1,0);story_put(next,0x10,4,chapter);story_put(next,0x1f,1,1);
        story_put(next,0x20,1,0);story_put(next,0x14,2,0);story_put(next,0x1e,1,1);story_put(next,0x21,1,1);
        next.story=std::make_shared<NativeStoryImage>(std::move(story));next.upper_story=next.story;
        next.story_chapter_known=true;next.story_chapter=chapter;
        next.page=std::make_shared<NativeStoryImage>(std::move(page));next.loaded=true;next.sequence=sequence;
        if(!record_native_story_texture(next,NativeStoryTextureOperation::LoadUpper,next.story,sequence,error)||
           !record_native_story_texture(next,NativeStoryTextureOperation::LoadPage,next.page,sequence,error))return false;
        next.grid_allocation_epoch=sequence+1;next.primitive_allocation_epoch=sequence+2;
        if(!publish_front_end_heap_transaction(profile.heap(),heap,sequence,nextHeap,error)){return false;}
        heap=std::move(nextHeap);book=std::move(next);error.clear();return true;
    }catch(const std::bad_alloc&){error="Book native transaction allocation refused";return false;}
}
}
