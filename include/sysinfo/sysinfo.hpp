#pragma once
#include <chrono>
#include <sysinfo/inventory.hpp>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <unordered_map>

namespace te::sysinfo {
using u64 = std::uint64_t;
template<class T> using opt = std::optional<T>;
struct OS { std::string name, version, kernel, architecture, hostname, machine, board, firmware; opt<u64> uptime_seconds, boot_unix_seconds, page_size; opt<double> load1, load5, load15; };
struct Cpu { int id = -1; opt<int> core, package, numa, efficiency_class; std::string model, vendor; opt<u64> frequency_hz, max_frequency_hz; opt<double> usage_percent; };
struct Cache { unsigned level = 0; std::string type, shared_cpus; u64 bytes = 0; opt<u64> line_bytes; };
struct CpuInfo { std::string model, vendor; opt<unsigned> physical_cores, packages; unsigned logical_cores = 0; std::vector<std::string> features; std::vector<Cache> caches; };
struct Memory { opt<u64> total, available, free, swap_total, swap_free, cached, committed, limit; };
struct Process { u64 pid = 0; opt<u64> parent, threads, rss, virtual_bytes, read_bytes, write_bytes, cpu_time_ns, start_token, user_id; std::string name, executable, state, user; std::vector<std::string> arguments; opt<double> cpu_percent; };
struct Disk { std::string device, mount, filesystem; opt<u64> total, available, free; };
struct BlockDevice { std::string name, model; opt<u64> size, read_bytes, write_bytes, read_operations, write_operations; opt<bool> rotational; opt<double> read_bytes_per_second, write_bytes_per_second; };
struct Network { std::string name, description, mac; unsigned index = 0; std::vector<std::string> addresses; opt<u64> rx_bytes, tx_bytes, rx_packets, tx_packets, rx_errors, tx_errors, mtu, speed_bps; opt<bool> up; opt<double> rx_bytes_per_second, tx_bytes_per_second; };
struct Sensor { std::string name, label, unit; double value = 0; opt<double> critical; };
struct Battery { std::string name, state; opt<double> percent, watts, energy_wh, full_wh, design_wh; opt<bool> ac_online; };
struct Gpu { std::string name, driver, location; opt<u64> vendor_id, device_id, dedicated_bytes, shared_bytes, used_bytes, frequency_hz; opt<double> temperature_c, usage_percent, watts; };
struct Account { std::string name, id, home, shell; };
struct Group { std::string name, id; std::vector<std::string> members; };
enum class Part : unsigned { none=0, os=1, cpu_static=2, cpu=4, memory=8, processes=16, disks=32, block=64, network=128, sensors=256, battery=512, gpu=1024, accounts=2048, devices=4096, displays=8192, firmware=16384, energy=32768, services=65536, software=131072, connections=262144, threads=524288, storage=1048576, environment=2097152, basic_all=4095, all=4194303 };
constexpr Part operator|(Part a,Part b) noexcept { return static_cast<Part>(static_cast<unsigned>(a)|static_cast<unsigned>(b)); }
constexpr bool has(Part a,Part b) noexcept { return (static_cast<unsigned>(a)&static_cast<unsigned>(b))!=0; }
inline constexpr Part fast = Part::cpu|Part::memory;
struct Options { Part parts=fast; bool process_paths=false, process_arguments=false; opt<u64> only_pid; };
struct Snapshot { Inventory inventory; OS os; CpuInfo cpu_info; std::vector<Cpu> cpus; opt<double> cpu_percent; Memory memory; std::vector<Process> processes; std::vector<Disk> disks; std::vector<BlockDevice> blocks; std::vector<Network> networks; std::vector<Sensor> sensors; std::vector<Battery> batteries; std::vector<Gpu> gpus; std::vector<Account> users; std::vector<Group> groups; Part refreshed=Part::none; std::chrono::steady_clock::time_point sampled_at; };
namespace detail { struct Tick { int id; u64 total,idle; }; struct Raw { Snapshot data; std::vector<Tick> ticks; std::chrono::steady_clock::time_point process_at, network_at, block_at; }; Raw collect(const Options&); void collect_inventory(Snapshot&, const Options&); }
// One sampler per thread. Returned snapshots own their data. No implicit I/O on construction.
class Sampler {
 struct ProcPrevious { u64 time,identity; };
 struct CounterPrevious { opt<u64> a,b; };
 std::vector<detail::Tick> cpu_;
 std::unordered_map<u64,ProcPrevious> proc_;
 std::unordered_map<std::string,CounterPrevious> net_,block_;
 std::chrono::steady_clock::time_point pt_{},nt_{},bt_{},et_{};
 std::unordered_map<std::string,CounterPrevious> energy_;
public:
 [[nodiscard]] Snapshot sample(Options options={});
 void reset() noexcept;
};
[[nodiscard]] inline Snapshot query(Options options={Part::all}) { return Sampler{}.sample(options); }
[[nodiscard]] u64 current_pid() noexcept;
[[nodiscard]] constexpr Part implemented_parts() noexcept {
#if defined(_WIN32)
 return static_cast<Part>(static_cast<unsigned>(Part::all) & ~(static_cast<unsigned>(Part::sensors)|static_cast<unsigned>(Part::energy)));
#elif defined(__APPLE__)
 return static_cast<Part>(static_cast<unsigned>(Part::all) & ~(static_cast<unsigned>(Part::sensors)|static_cast<unsigned>(Part::energy)|static_cast<unsigned>(Part::connections)));
#elif defined(__linux__)
 return Part::all;
#else
 return Part::none;
#endif
}
}
