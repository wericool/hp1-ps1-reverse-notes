#include "actor_update_gate.h"
#include <fstream>
namespace hp1native { namespace {
struct Word {std::uint32_t address,value;};
constexpr Word guards[]={
 {0x36D0Cu,0x3C010008u},
 {0x36D10u,0xAC20D3F8u},
 {0x35D2Cu,0x3C020008u},
 {0x35D30u,0x8C42D3F8u},
 {0x35D3Cu,0x3C010008u},
 {0x35D48u,0xAC22D3F4u},
 {0x35D5Cu,0x8E02009Cu},
 {0x35D60u,0x8E03000Cu},
 {0x35D64u,0x30420004u},
 {0x35D68u,0x3C010008u},
 {0x35D6Cu,0xAC23B590u},
 {0x35D70u,0x10400005u},
 {0x35D74u,0x3C024000u},
 {0x35D78u,0x0C00D457u},
 {0x35D7Cu,0x02002021u},
 {0x35D80u,0x0800D78Du},
 {0x35D84u,0x00000000u},
 {0x35D88u,0x8E0500A0u},
 {0x35D8Cu,0x00000000u},
 {0x35D90u,0x00A21024u},
 {0x35D94u,0x1040000Bu},
 {0x35D98u,0x3C03FFFEu},
 {0x35D9Cu,0x3463777Fu},
 {0x35DA0u,0x3C040001u},
 {0x35DA4u,0x8E0200D8u},
 {0x35DA8u,0x00A31824u},
 {0x35DACu,0xAE0300A0u},
 {0x35DB0u,0x8C4200A0u},
 {0x35DB4u,0x34848880u},
 {0x35DB8u,0x00441024u},
 {0x35DBCu,0x00621825u},
 {0x35DC0u,0xAE0300A0u},
 {0x35DC4u,0x8E0300A0u},
 {0x35DC8u,0x00000000u},
 {0x35DCCu,0x00711024u},
 {0x35DD0u,0x10510018u},
 {0x35DD4u,0x30630880u},
 {0x35DD8u,0x24020880u},
 {0x35DDCu,0x10620015u},
 {0x35DE0u,0x00000000u},
 {0x35DE4u,0x3C020008u},
 {0x35DE8u,0x8C42D3F4u},
 {0x35DECu,0x00000000u},
 {0x35DF0u,0x10400008u},
 {0x35DF4u,0x00000000u},
 {0x35DF8u,0x8E0300A4u},
 {0x35DFCu,0x00000000u},
 {0x35E00u,0x00431024u},
 {0x35E04u,0x14400003u},
 {0x35E08u,0x00000000u},
 {0x35E0Cu,0x14600009u},
 {0x35E10u,0x00000000u},
 {0x35E14u,0x0C00D4D3u},
 {0x35E18u,0x02002021u},
 {0x35E1Cu,0x0C00D62Fu},
 {0x35E20u,0x02002021u},
 {0x35E24u,0x0C00DBB1u},
 {0x35E28u,0x02002021u},
 {0x35E2Cu,0xAE0000E0u},
 {0x35E30u,0xA6000130u},
 {0x35E34u,0x3C100008u},
 {0x35E38u,0x8E10B590u},
 {0x35E3Cu,0x00000000u},
 {0x35E40u,0x1600FFC6u},
 {0x35E44u,0x00000000u},
 {0x35E68u,0x8E02009Cu},
 {0x35E6Cu,0x8E04000Cu},
 {0x35E70u,0x30420004u},
 {0x35E74u,0x3C010008u},
 {0x35E78u,0xAC24B590u},
 {0x35E7Cu,0x10400005u},
 {0x35E80u,0x00000000u},
 {0x35E84u,0x0C00D457u},
 {0x35E88u,0x02002021u},
 {0x35E8Cu,0x0800D7B2u},
 {0x35E90u,0x00000000u},
 {0x35E94u,0x8E0300A0u},
 {0x35E98u,0x00000000u},
 {0x35E9Cu,0x00711024u},
 {0x35EA0u,0x10510003u},
 {0x35EA4u,0x30620880u},
 {0x35EA8u,0x14520003u},
 {0x35EACu,0x00000000u},
 {0x35EB0u,0x0800D7B4u},
 {0x35EB4u,0x00808021u},
 {0x35EB8u,0x0C00D62Fu},
 {0x35EBCu,0x02002021u},
 {0x35EC0u,0x0C00DBB1u},
 {0x35EC4u,0x02002021u},
 {0x35EC8u,0x3C100008u},
 {0x35ECCu,0x8E10B590u},
 {0x35ED0u,0x00000000u},
 {0x35ED4u,0x1600FFE4u},
 {0x35ED8u,0x00000000u}
};
}
bool prepare_actor_update_gate(const std::filesystem::path& path,ActorUpdateGateProfile& out,std::string& error) {
 error.clear();std::ifstream file(path,std::ios::binary);
 if(!file){error="Cannot open original actor update code";return false;}
 for(const auto& guard:guards) {
  file.seekg(0x800+guard.address-0x10000);unsigned char bytes[4]{};
  if(!file.read(reinterpret_cast<char*>(bytes),4)){error="Truncated original actor update code";return false;}
  const std::uint32_t word=std::uint32_t(bytes[0])|(std::uint32_t(bytes[1])<<8)|(std::uint32_t(bytes[2])<<16)|(std::uint32_t(bytes[3])<<24);
  if(word!=guard.value){error="Original actor update source mismatch at "+std::to_string(guard.address);return false;}
 }
 out.ready=true;return true;
}
bool initialize_actor_update_category_mask(const ActorUpdateGateProfile& p,std::uint32_t& out) noexcept {
 if(!p.ready)return false;
 out=0;return true;
}
ActorUpdateDecision evaluate_actor_update_gate(const ActorUpdateGateProfile& profile,const ActorUpdateObservation& o) noexcept {
 ActorUpdateDecision r;r.flags_a0=o.flags_a0;
 if(!profile.ready)return r;
 if(o.flags_9c&4u){r.admission=ActorUpdateAdmission::DeleteActor;return r;}
 if(!o.special&&(o.flags_a0&0x40000000u)) {
  if(!o.parent_flags_known){r.admission=ActorUpdateAdmission::MissingParentFlags;return r;}
  r.flags_a0=(o.flags_a0&0xFFFE777Fu)|(o.parent_flags_a0&0x00018880u);
 }
 if((r.flags_a0&0x18000u)==0x18000u||(r.flags_a0&0x880u)==0x880u){r.admission=ActorUpdateAdmission::SkipActor;return r;}
 if(!o.special) {
  if(!o.category_mask_known){r.admission=ActorUpdateAdmission::MissingCategoryMask;return r;}
  if(o.category_mask) {
   if(!o.category_known){r.admission=ActorUpdateAdmission::MissingCategory;return r;}
   if(o.category&&!(o.category_mask&o.category)){r.admission=ActorUpdateAdmission::SkipActor;return r;}
  }
 }
 r.admission=ActorUpdateAdmission::UpdateActor;r.tick_animation=!o.special;
 r.dispatch_messages=r.dispatch_script=true;r.clear_normal_transients=!o.special;return r;
}
}
