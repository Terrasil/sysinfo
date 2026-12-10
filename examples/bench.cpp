#include <sysinfo/sysinfo.hpp>
#include <algorithm>
#include <iostream>
#include <vector>
using namespace sysinfo_cpp;
void bench(const char* name,Options o,int n){Sampler s;std::vector<double> times;times.reserve(n);for(int i=0;i<5;++i)(void)s.sample(o);size_t objects=0;for(int i=0;i<n;++i){auto begin=std::chrono::steady_clock::now();auto snap=s.sample(o);auto end=std::chrono::steady_clock::now();objects=snap.cpus.size()+snap.processes.size()+snap.networks.size()+snap.disks.size()+snap.blocks.size();times.push_back(std::chrono::duration<double,std::micro>(end-begin).count());}std::sort(times.begin(),times.end());std::cout<<name<<", "<<n<<", "<<times[n/2]<<", "<<times[(n-1)*95/100]<<", "<<objects<<'\n';}
int main(){std::cout<<"section, samples, median_us, p95_us, objects\n";bench("memory",{Part::memory},300);bench("cpu",{Part::cpu},300);bench("fast",{fast},300);Options o{Part::processes};o.only_pid=current_pid();bench("self",o,300);bench("processes",{Part::processes},100);bench("network",{Part::network},100);bench("block",{Part::block},30);bench("all",{Part::all},20);}
