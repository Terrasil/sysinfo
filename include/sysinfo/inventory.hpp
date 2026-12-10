#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace te::sysinfo {
// Values are read-only observations, not promises of hardware support.
enum class DeviceKind { unknown, pci, usb, hid, keyboard, mouse, gamepad, audio, video, bluetooth, network, storage, display, printer, tpm, power, platform };
struct Property { std::string name, value; };
struct Device { DeviceKind kind{}; std::string id, name, vendor, driver, location, parent; std::optional<std::uint64_t> vendor_id, product_id, class_code; std::vector<Property> properties; };
struct Display { std::string id, name; std::optional<unsigned> width, height, width_mm, height_mm, vendor_id, product_id; std::optional<double> refresh_hz; std::optional<bool> connected, primary, hdr; std::vector<std::string> modes; std::vector<std::uint8_t> edid; };
struct MemoryModule { std::string locator, bank, manufacturer, part, type; std::optional<std::uint64_t> bytes, speed_mtps, configured_mtps, data_width_bits, total_width_bits; };
struct Firmware { std::string vendor, version, date, system_vendor, system_model, board_vendor, board_model; std::optional<bool> uefi, secure_boot, tpm; };
struct EnergyDomain { std::string id, name; std::optional<std::uint64_t> energy_microjoules, range_microjoules, limit_microwatts; std::optional<double> watts; };
struct Service { std::string id, name, state, executable; std::optional<std::uint64_t> pid; };
struct Software { std::string name, version, publisher, source; };
struct Connection { std::string protocol, local_address, remote_address, state; unsigned local_port{}, remote_port{}; std::optional<std::uint64_t> pid, inode; };
struct ThreadInfo { std::uint64_t pid{}, tid{}; std::string name, state; std::optional<std::uint64_t> cpu_time_ns; };
struct StorageInfo { std::string id, model, transport, firmware; std::optional<std::uint64_t> bytes, logical_sector, physical_sector; std::optional<bool> removable, rotational, read_only; };
struct EnvironmentInfo { std::string locale, timezone; std::optional<bool> elevated, virtualized; std::string virtualization; };
enum class Availability { unsupported, unavailable, observed }; // observed = at least one result, not necessarily exhaustive
struct ModuleReport { std::string module; Availability availability{}; };
struct Inventory { std::vector<Device> devices; std::vector<Display> displays; std::vector<MemoryModule> memory_modules; Firmware firmware; std::vector<EnergyDomain> energy; std::vector<Service> services; std::vector<Software> software; std::vector<Connection> connections; std::vector<ThreadInfo> threads; std::vector<StorageInfo> storage; EnvironmentInfo environment; std::vector<ModuleReport> reports; };
}
