#include <sysinfo/sysinfo.hpp>
#include <algorithm>
namespace te::sysinfo {
namespace { double elapsed(auto a, auto b) { return std::chrono::duration<double>(a-b).count(); }
opt<double> rate(opt<u64> now,opt<u64> old,double dt) { if(now&&old&&*now>=*old&&dt>0) return double(*now-*old)/dt; return {}; } }
Snapshot Sampler::sample(Options o) {
 auto raw=detail::collect(o); auto& s=raw.data; detail::collect_inventory(s,o); s.refreshed=o.parts; s.sampled_at=std::chrono::steady_clock::now();
 if(has(o.parts,Part::cpu)) {
  std::sort(raw.ticks.begin(),raw.ticks.end(),[](auto& a,auto& b){return a.id<b.id;});
  auto previous=cpu_.begin();
  for(const auto& t:raw.ticks) {
   while(previous!=cpu_.end()&&previous->id<t.id)++previous;
   opt<double> usage;
   if(previous!=cpu_.end()&&previous->id==t.id&&t.total>previous->total&&t.idle>=previous->idle) {
    auto d=t.total-previous->total,i=t.idle-previous->idle;
    if(i<=d)usage=100.*double(d-i)/double(d);
   }
   if(t.id<0)s.cpu_percent=usage;
   else { auto c=std::lower_bound(s.cpus.begin(),s.cpus.end(),t.id,[](const Cpu& c,int id){return c.id<id;}); if(c!=s.cpus.end()&&c->id==t.id)c->usage_percent=usage; }
  }
  cpu_=std::move(raw.ticks);
 }
 if(has(o.parts,Part::processes)) { auto dt=elapsed(raw.process_at,pt_); std::unordered_map<u64,ProcPrevious> next; next.reserve(s.processes.size()); for(auto& p:s.processes) if(p.cpu_time_ns&&p.start_token) { if(auto it=proc_.find(p.pid);it!=proc_.end()&&it->second.identity==*p.start_token&&*p.cpu_time_ns>=it->second.time&&pt_!=decltype(pt_){}&&dt>0) p.cpu_percent=100.*double(*p.cpu_time_ns-it->second.time)/(dt*1e9); next.emplace(p.pid,ProcPrevious{*p.cpu_time_ns,*p.start_token}); } proc_.swap(next); pt_=raw.process_at; }
 if(has(o.parts,Part::network)) { auto dt=elapsed(raw.network_at,nt_); decltype(net_) next; next.reserve(s.networks.size()); for(auto& n:s.networks) { auto key=std::to_string(n.index)+":"+n.name+":"+n.mac; if(auto it=net_.find(key);it!=net_.end()) { n.rx_bytes_per_second=rate(n.rx_bytes,it->second.a,dt); n.tx_bytes_per_second=rate(n.tx_bytes,it->second.b,dt); } next.emplace(std::move(key),CounterPrevious{n.rx_bytes,n.tx_bytes}); } net_.swap(next); nt_=raw.network_at; }
 if(has(o.parts,Part::block)) { auto dt=elapsed(raw.block_at,bt_); decltype(block_) next; next.reserve(s.blocks.size()); for(auto& b:s.blocks) { if(auto it=block_.find(b.name);it!=block_.end()) { b.read_bytes_per_second=rate(b.read_bytes,it->second.a,dt); b.write_bytes_per_second=rate(b.write_bytes,it->second.b,dt); } next.emplace(b.name,CounterPrevious{b.read_bytes,b.write_bytes}); } block_.swap(next); bt_=raw.block_at; }
 if(has(o.parts,Part::energy)) { auto now=std::chrono::steady_clock::now(); auto dt=elapsed(now,et_); decltype(energy_) next; for(auto& d:s.inventory.energy) { if(auto it=energy_.find(d.id);it!=energy_.end()&&dt>0&&d.energy_microjoules&&it->second.a) { auto a=*d.energy_microjoules,b=*it->second.a; if(a>=b)d.watts=double(a-b)/dt/1e6; else if(d.range_microjoules&&it->second.b==d.range_microjoules&&b<*d.range_microjoules&&a<*d.range_microjoules)d.watts=(double(*d.range_microjoules-b)+double(a))/dt/1e6; } next.emplace(d.id,CounterPrevious{d.energy_microjoules,d.range_microjoules}); } energy_.swap(next); et_=now; }
 return std::move(s);
}
void Sampler::reset() noexcept { cpu_.clear();proc_.clear();net_.clear();block_.clear();pt_={};nt_={};bt_={};energy_.clear();et_={}; }
}
