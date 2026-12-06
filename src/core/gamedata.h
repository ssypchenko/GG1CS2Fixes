// SPDX-License-Identifier: GPL-3.0-only
// Derived from CS2Fixes v2.2.1 (Copyright 2023-2026 Source2ZE).
// See NOTICE and docs/UPSTREAM.md for attribution.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
namespace gg1 {
bool LoadGameData(const std::string& path, std::string& error);
void* Signature(const char* name, std::string& error);
void* RipRelative(const char* name, std::size_t opcodeSize, std::size_t objectSize, std::string& error);
bool Readable(const void* address, std::size_t size);
bool Writable(const void* address, std::size_t size);
bool ReplaceCodeByte(void* address, std::uint8_t expected, std::uint8_t replacement, std::string& error);
}
