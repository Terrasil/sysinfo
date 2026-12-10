#include <sysinfo/sysinfo.hpp>
#include <iostream>
#include <thread>
using namespace sysinfo_cpp;
int main(){auto s=query();std::cout<<s.os.name<<" "<<s.os.version<<" / "<<s.os.architecture<<"\n"<<s.cpu_info.model<<" / "<<s.cpu_info.logical_cores<<" threads\nRAM bytes: "<<s.memory.total.value_or(0)<<"\nProcesses: "<<s.processes.size()<<"\nMounts: "<<s.disks.size()<<"\nNetwork interfaces: "<<s.networks.size()<<"\nGPUs: "<<s.gpus.size()<<"\nSensors: "<<s.sensors.size()<<'\n';Sampler sampler;auto first=sampler.sample();std::this_thread::sleep_for(std::chrono::milliseconds(250));auto second=sampler.sample();if(second.cpu_percent)std::cout<<"CPU usage: "<<*second.cpu_percent<<"%\n";}
