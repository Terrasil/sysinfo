# sysinfo 0.2.0

Native system-information library for C++20 and later, designed for selective, inexpensive telemetry in real-time applications. Static library; no third-party dependency, no shell commands, no background worker and no required elevation. Uses system libraries on Windows and macOS. Target desktop OSes: Linux, Windows 10+, macOS (SDK with kIOMainPortDefault). Linux has been built and tested; Windows and macOS implementations are experimental and have not been compiled or run in the development environment. The included CI workflow is provided but has not been run.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

On Linux run `./build/sysinfo_example` and `./build/sysinfo_bench`; on Windows multi-config generators, use `build/Release/sysinfo_example.exe` and `build/Release/sysinfo_bench.exe`.

Embed in another project:

```cmake
set(SYSINFO_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SYSINFO_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(external/sysinfo)
target_link_libraries(MyEngine PRIVATE te::sysinfo)
```

The header is `<sysinfo/sysinfo.hpp>` and the C++ namespace is `te::sysinfo` (avoids collisions with Linux's global `sysinfo()` function). The library requires C++20 so it is usable from C++23/C++26 projects without imposing experimental compiler features. You can set `CMAKE_CXX_STANDARD=26` in your own supported toolchain. Static linking does not eliminate OS system libraries or drivers.

## API

```cpp
#include <sysinfo/sysinfo.hpp>
#include <iostream>
using namespace te::sysinfo;

int main() {
    auto hardware = query({Part::os | Part::cpu_static | Part::gpu});
    std::cout << hardware.cpu_info.model << '\n';

    Sampler monitor;
    auto snapshot = monitor.sample(); // CPU + memory by default
    // Call again at your own interval. No sleep in the library.
    snapshot = monitor.sample();
    if (snapshot.cpu_percent)
        std::cout << *snapshot.cpu_percent << "%\n";
}
```

For one process:

```cpp
te::sysinfo::Options options{te::sysinfo::Part::processes};
options.only_pid = te::sysinfo::current_pid();
options.process_paths = true;
auto snapshot = te::sysinfo::query(options);
```

`query()` requests all modules by default and creates a fresh sampler. `Sampler::sample()` defaults to CPU and memory. `Part` flags can be combined with `|`. `implemented_parts()` describes which modules have backend code, not which individual fields are supported on the hardware. `Snapshot::inventory.reports` reports the status of requested extended modules. `Snapshot::refreshed` is the requested mask, not a success indicator. Each snapshot owns its contents; unrequested modules are empty. This version does not cache static information across snapshots automatically; retain a separate static snapshot. A Sampler owns the preceding counters and is not safe for concurrent calls on that same object. Use one per polling thread. Calls can throw on allocation failure. No promises of realtime deadlines: disks, NSS, drivers and OS APIs can block.

Numeric values use `std::optional` to distinguish unknown from zero. Empty strings/vectors indicate unavailable or empty results, not distinct error codes. Empty hardware collections can be genuine (e.g. no battery) or a failed/unsupported query. `implemented_parts` does not disambiguate permissions or transient failures. Extended inventory reports distinguish unsupported backends from observed data and unavailable data; unavailable can mean an empty collection, access denial or a failed query. No privileged driver or vendor SDK is shipped. The library never terminates processes or changes system settings.

## Units and counters

- Bytes, hertz, seconds, nanoseconds, watts, watt-hours, Celsius, bytes/second, bits/second for link speed, percentages 0–100 (except process CPU).
- Process CPU percent uses one logical CPU as 100%; a multithreaded process can exceed 100%. Start tokens are opaque, platform-specific process identities, not portable timestamps. Rate calculation detects backwards counters and changed process start tokens. Changing PID filters discards history for unselected PIDs.
- First sample has no CPU utilization or throughput; no forced sleep. Use a sustained interval of about 250–1000 ms, not tight-loop readings. Aggregate CPU and per-core are computed from cumulative busy/idle counters. Windows falls back to GetSystemTimes if the native per-core query fails (on >64 logical processors fallback may cover only one processor group). Per-section timestamps reduce error from unrelated modules; full process scans still have measurement skew.
- Network/block counters are totals since device initialization; devices removed or reset can invalidate deltas. macOS getifaddrs interface counters may be 32-bit and wrap; backward deltas are discarded rather than guessed. Linux diskstats includes partitions and stacked devices, so do not sum blindly. Linux disk I/O sectors are 512-byte accounting units. Windows per-process I/O is generic transfer I/O, not necessarily physical disk I/O. Other platforms expose different process I/O accounting.
- Linux CPU feature list is the first reported CPU's flags, not a guaranteed intersection across heterogeneous CPUs. Linux cache list is the CPU0 view, not an inventory of every cache. Frequency is best effort on Linux in cpu_static; use a different collector for high-frequency DVFS monitoring. macOS available RAM is an approximation (not the same semantics as Linux MemAvailable); Windows available RAM is OS-reported. Linux memory limit only supports visible cgroup v2 under the conventional /sys/fs/cgroup mount. Memory fields are not interchangeable with Windows commit or swap accounting.
- A process can exit or PID can be reused during enumeration. A snapshot is not an atomic OS-wide transaction. Access-restricted data remains absent. Linux args are opt-in and may contain private credentials; do not log them automatically. Windows/macOS process argument lists are not implemented. User/group enumeration may reach OS-configured account services.

## Feature coverage (implementation, not a claim of platform validation)

| Feature | Linux | Windows | macOS |
|---|---|---|---|
| OS, host, uptime | native | native | native |
| Machine, board, firmware | sysfs | registry (best effort) | model only |
| CPU model, count, caches | native | native | native |
| Per-logical-CPU topology/frequency | Linux sysfs | not filled | not filled |
| CPU load, per-core | /proc/stat | native API/fallback | Mach |
| Memory, swap, limits | meminfo/cgroup v2 | RAM/commit only | Mach/sysctl |
| Process list, RSS, CPU time | procfs | Toolhelp/PSAPI | libproc |
| Process args | optional | not implemented | not implemented |
| Mounted volumes | mountinfo/statvfs | volume APIs | getmntinfo |
| Block device I/O | diskstats/sysfs | SetupAPI/IOCTL, permissions | IOKit, driver-dependent |
| NICs, addresses, counters, rates | native | native | native |
| Users and groups | NSS | local names only | libc |
| Battery | sysfs | system battery summary | IOKit power sources |
| GPU inventory | DRM/sysfs | DXGI | IOAccelerator, best effort |
| GPU load, temperature, VRAM and power | compatible sysfs drivers only | inventory/VRAM capacity only | inventory only |
| Temperature, fans, voltage, energy | hwmon | not implemented | not implemented |

## Extended inventory (0.2.0)

```cpp
using namespace te::sysinfo;
auto data = query({Part::devices | Part::firmware | Part::displays});
for (const auto& device : data.inventory.devices) {
    // device.id, device.name, device.kind, device.properties
}
```

| Module | Linux | Windows | macOS |
|---|---|---|---|
| Devices | PCI/USB/sysfs classes | SetupAPI present devices | IOKit selected classes |
| Displays | DRM connectors, EDID base block and modes | desktop display modes | CoreGraphics current mode |
| Firmware | DMI, EFI, Secure Boot, TPM best effort | SMBIOS, firmware type, Secure Boot registry | model/board/firmware properties |
| RAM modules | SMBIOS when readable | SMBIOS | unsupported |
| Energy | powercap energy, derived watts | unsupported | unsupported |
| Services | systemd unit files, not runtime state | SCM service/driver enumeration and state | launchd plist inventory, not runtime state |
| Software | dpkg/pacman | uninstall registry | selected application directories |
| Connections | TCP/UDP IPv4/IPv6, current network namespace, inode but not PID | TCP/UDP IPv4/IPv6 with PID | unsupported |
| Threads | procfs | Toolhelp, optional CPU time | libproc, optional state/name |
| Physical storage | sysfs geometry, model, transport | physical drive geometry and descriptor, indices 0–127 | IOMedia |
| Environment | locale/timezone/elevation, limited container hints | locale/timezone/elevation | locale/timezone/elevation |

Windows and macOS code in this table is uncompiled and untested in this environment. Device classes overlap and may represent multiple interfaces of one device. Software/service lists are intentionally not exhaustive. Linux EDID parsing does not interpret CTA HDR extensions; the Windows and macOS display collectors do not populate raw EDID. Energy rates assume at most one counter wrap and stable domain identity between samples. No CPU/GPU vendor SDKs, privileged drivers, SMART/NVMe health, SPD timing, PMU, complete security, or BSD/mobile backends are included. Unsupported values are not fabricated. The library is not a complete hardware diagnostic suite.


## Performance design and verification

Separate static information from frequently sampled metrics. Avoid WMI, external commands and per-frame discovery. Linux uses native procfs/sysfs data with buffered reads and `from_chars` for integers. Windows uses native APIs; macOS uses Mach/libproc/sysctl/IOKit. CPU rate history is a sorted vector, while PID and device history use hash maps. Snapshots still allocate dynamic strings/vectors; no claim of allocation-free or fastest-in-class performance. For a renderer, poll CPU+RAM outside the render thread, poll detailed data much less frequently, and publish the resulting snapshot via the application’s existing synchronization.

`benchmark-linux.csv` is the measured result of `sysinfo_bench` in a Linux container (Debian 13, GCC 14.2, Release, 5 logical CPUs visible, about 17 processes, 2 network interfaces). The measured operation is sample creation, not destruction, and times are wall-clock medians/p95 in microseconds. The tight loop measures collection overhead, not meaningful CPU usage. Hardware and virtualization strongly affect the numbers. No comparison to Rust sysinfo or other libraries was performed. CTest passed under Release and ASan/UBSan on this Linux environment. CI tests are smoke/integration tests with synthetic EDID/SMBIOS fixtures and 2,000 deterministic malformed-input parser exercises, not exhaustive hardware coverage.

## API references

- Rust sysinfo feature reference: https://docs.rs/sysinfo/latest/sysinfo/
- Windows system API: https://learn.microsoft.com/en-us/windows/win32/api/sysinfoapi/
- Windows disk enumeration: https://learn.microsoft.com/en-us/windows/win32/fileio/disk-enumeration
- Apple sysctl: https://developer.apple.com/documentation/kernel/1387446-sysctlbyname
