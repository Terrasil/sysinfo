#pragma once
#include <sysinfo/sysinfo.hpp>
#include <span>
namespace te::sysinfo::detail {
void parse_smbios(std::span<const std::uint8_t>, Inventory&);
void parse_edid(Display&);
inline void report(Inventory& i, const char* name, bool supported, bool found) { i.reports.push_back({name,!supported?Availability::unsupported:found?Availability::observed:Availability::unavailable}); }
}
