// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#include "gamedata.h"
#include <vendor/nlohmann/json.hpp>
#include <link.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fstream>
#include <vector>
#include <sstream>
#include <cstring>
#include <charconv>
#include <limits>

namespace gg1 {
using Json = nlohmann::json;
static Json data;
struct Segment { std::uintptr_t begin, end; Elf64_Word flags; std::string library; };
static std::vector<Segment> segments;
static int Collect(dl_phdr_info* info, std::size_t, void*) {
    std::string path = info->dlpi_name ? info->dlpi_name : "";
    auto slash = path.find_last_of('/');
    std::string file = slash == std::string::npos ? path : path.substr(slash+1);
    std::string library;
    if (file == "libserver.so") library = "server";
    else if (file == "libengine2.so") library = "engine";
    else return 0;
    for (int i = 0; i < info->dlpi_phnum; ++i) {
        auto& p = info->dlpi_phdr[i];
        if (p.p_type != PT_LOAD || !p.p_memsz) continue;
        const auto begin = static_cast<std::uintptr_t>(info->dlpi_addr + p.p_vaddr);
        segments.push_back({begin, begin + p.p_memsz, p.p_flags, library});
    }
    return 0;
}
static const Segment* Find(const void* ptr, std::size_t size, Elf64_Word flags) {
    auto p = reinterpret_cast<std::uintptr_t>(ptr);
    for (const auto& s : segments)
        if ((s.flags & flags) == flags && p >= s.begin && p <= s.end && size <= s.end-p) return &s;
    return nullptr;
}
bool Readable(const void* ptr, std::size_t size) { return Find(ptr,size,PF_R) != nullptr; }
bool Writable(const void* ptr, std::size_t size) { return Find(ptr,size,PF_R|PF_W) != nullptr; }
bool LoadGameData(const std::string& path, std::string& error) {
    std::ifstream stream(path);
    if (!stream) { error = "Cannot read game data"; return false; }
    data = Json::parse(stream,nullptr,false,true);
    if (!data.is_object() || !data.contains("Signatures") || !data["Signatures"].is_object()) {
        error = "Invalid game data"; return false;
    }
    segments.clear();
    dl_iterate_phdr(Collect,nullptr);
    return true;
}
void* Signature(const char* name, std::string& error) {
    error = std::string("Missing or invalid signature: ") + name;
    const auto it = data["Signatures"].find(name);
    if (it == data["Signatures"].end() || !it->is_object() ||
        !it->contains("library") || !(*it)["library"].is_string() ||
        !it->contains("linux") || !(*it)["linux"].is_string()) return nullptr;
    const auto library = (*it)["library"].get<std::string>();
    std::istringstream input((*it)["linux"].get<std::string>());
    std::vector<int> bytes;
    std::string token;
    bool fixed = false;
    while (input >> token) {
        if (token == "?" || token == "??") { bytes.push_back(-1); continue; }
        unsigned value = 0;
        auto parsed = std::from_chars(token.data(),token.data()+token.size(),value,16);
        if (token.size()!=2 || parsed.ec != std::errc{} || parsed.ptr != token.data()+token.size() || value>255) return nullptr;
        fixed = true; bytes.push_back(static_cast<int>(value));
    }
    if (!fixed || bytes.empty()) return nullptr;
    void* match = nullptr;
    for (const auto& seg : segments) {
        if (seg.library != library || (seg.flags & (PF_R|PF_X)) != (PF_R|PF_X) || seg.end-seg.begin < bytes.size()) continue;
        const auto* start = reinterpret_cast<const std::uint8_t*>(seg.begin);
        const auto size = seg.end-seg.begin;
        for (std::size_t i=0; i<=size-bytes.size(); ++i) {
            std::size_t j=0;
            for (;j<bytes.size();++j) if (bytes[j]>=0 && start[i+j]!=bytes[j]) break;
            if (j!=bytes.size()) continue;
            if (match) { error = std::string("Ambiguous signature: ") + name; return nullptr; }
            match = const_cast<std::uint8_t*>(start+i);
        }
    }
    if (!match) { error = std::string("Signature not found: ") + name; return nullptr; }
    error.clear(); return match;
}
void* RipRelative(const char* name, std::size_t opcodeSize, std::size_t objectSize, std::string& error) {
    auto* p = static_cast<std::uint8_t*>(Signature(name,error));
    if (!p) return nullptr;
    if (!Readable(p,opcodeSize+4)) { error = "RIP displacement outside readable segment"; return nullptr; }
    std::int32_t displacement;
    std::memcpy(&displacement,p+opcodeSize,sizeof(displacement));
    auto base = reinterpret_cast<std::uintptr_t>(p)+opcodeSize+4;
    auto* target = reinterpret_cast<void*>(base+static_cast<std::intptr_t>(displacement));
    if (!Writable(target,objectSize)) { error = std::string("RIP target outside writable module data: ")+name; return nullptr; }
    return target;
}
bool ReplaceCodeByte(void* address, std::uint8_t expected, std::uint8_t replacement, std::string& error) {
    const auto* seg = Find(address,1,PF_R|PF_X);
    auto* byte = static_cast<std::uint8_t*>(address);
    if (!seg || *byte!=expected) { error="Unexpected original code byte"; return false; }
    const auto size = sysconf(_SC_PAGESIZE);
    if (size<=0) { error="Cannot determine page size"; return false; }
    auto page = reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(address)/static_cast<std::uintptr_t>(size)*static_cast<std::uintptr_t>(size));
    int prot = PROT_READ|PROT_EXEC;
    if (seg->flags & PF_W) prot |= PROT_WRITE;
    if (mprotect(page,static_cast<std::size_t>(size),prot|PROT_WRITE)!=0) { error="Cannot make code page writable"; return false; }
    *byte=replacement;
    __builtin___clear_cache(reinterpret_cast<char*>(byte),reinterpret_cast<char*>(byte+1));
    if (mprotect(page,static_cast<std::size_t>(size),prot)!=0) {
        *byte=expected;
        __builtin___clear_cache(reinterpret_cast<char*>(byte),reinterpret_cast<char*>(byte+1));
        mprotect(page,static_cast<std::size_t>(size),prot);
        error="Cannot restore code page protection"; return false;
    }
    if (*byte!=replacement) { error="Code patch verification failed"; return false; }
    return true;
}
}
