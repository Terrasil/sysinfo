#include "inventory_internal.hpp"
#include <algorithm>
namespace te::sysinfo::detail {
namespace {
unsigned le16(std::span<const std::uint8_t> s,size_t p){return unsigned(s[p])|(unsigned(s[p+1])<<8);}
std::uint64_t le32(std::span<const std::uint8_t> s,size_t p){return le16(s,p)|(std::uint64_t(le16(s,p+2))<<16);}
}
void parse_smbios(std::span<const std::uint8_t> data,Inventory& i){
 size_t pos=0; while(data.size()-pos>=4){auto type=data[pos],len=data[pos+1];if(len<4||len>data.size()-pos)break;auto f=data.subspan(pos,len);size_t start=pos+len,end=start;while(end+1<data.size()&&(data[end]||data[end+1]))++end;if(end+1>=data.size())break;
 auto str=[&](size_t offset)->std::string {if(offset>=f.size()||!f[offset])return {};size_t a=start;unsigned n=f[offset];while(n>1&&a<end){while(a<end&&data[a])++a;++a;--n;}if(a>=end||n!=1)return {};size_t b=a;while(b<end&&data[b])++b;return std::string(reinterpret_cast<const char*>(data.data()+a),b-a);};
 if(type==0){i.firmware.vendor=str(4);i.firmware.version=str(5);i.firmware.date=str(8);}
 if(type==1){i.firmware.system_vendor=str(4);i.firmware.system_model=str(5);}
 if(type==2){i.firmware.board_vendor=str(4);i.firmware.board_model=str(5);}
 if(type==17&&len>=0x15){auto size=le16(f,0x0c);if(size!=0){MemoryModule m;m.locator=str(0x10);m.bank=str(0x11);m.manufacturer=str(0x17);m.part=str(0x1a);switch(f[0x12]){case 0x18:m.type="DDR3";break;case 0x1a:m.type="DDR4";break;case 0x1e:m.type="LPDDR4";break;case 0x22:m.type="DDR5";break;case 0x23:m.type="LPDDR5";break;default:m.type="SMBIOS:"+std::to_string(f[0x12]);}if(size==0x7fff){if(len>=0x20)m.bytes=(le32(f,0x1c)&0x7fffffff)*1048576ull;}else if(size!=0xffff)m.bytes=std::uint64_t(size&0x7fff)*(size&0x8000?1024:1048576);auto set16=[&](size_t p,auto& out){if(p+1<len){auto v=le16(f,p);if(v&&v!=0xffff)out=v;}};set16(8,m.total_width_bits);set16(10,m.data_width_bits);set16(0x15,m.speed_mtps);set16(0x20,m.configured_mtps);if(len>=0x58){if(le16(f,0x15)==0xffff&&le32(f,0x54))m.speed_mtps=le32(f,0x54);}if(len>=0x5c){if(le16(f,0x20)==0xffff&&le32(f,0x58))m.configured_mtps=le32(f,0x58);}i.memory_modules.push_back(std::move(m));}}
 if(type==43)i.firmware.tpm=true;pos=end+2;if(type==127)break;
 }
}
void parse_edid(Display& d){auto& b=d.edid;constexpr std::uint8_t magic[]={0,255,255,255,255,255,255,0};if(b.size()<128||!std::equal(std::begin(magic),std::end(magic),b.begin()))return;unsigned sum=0;for(size_t n=0;n<128;++n)sum+=b[n];if(sum%256)return;d.vendor_id=(unsigned(b[8])<<8)|b[9];d.product_id=unsigned(b[10])|(unsigned(b[11])<<8);if(b[21])d.width_mm=b[21]*10;if(b[22])d.height_mm=b[22]*10;for(size_t n=54;n+18<=126;n+=18){if(b[n]==0&&b[n+1]==0&&b[n+2]==0&&b[n+3]==0xfc){d.name.assign(reinterpret_cast<const char*>(b.data()+n+5),13);auto p=d.name.find_first_of("\r\n\0",0,3);if(p!=std::string::npos)d.name.resize(p);while(!d.name.empty()&&d.name.back()==' ')d.name.pop_back();}}}
}
