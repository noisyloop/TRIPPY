#pragma once

#include <algorithm>
#include <string>

// Room, sprite, music and sfx names become file paths under assets/, and they can arrive from
// save files and from .meta files (which may ship inside a downloaded room pack). Only allow the
// characters real names use, so "../../secret", "/etc/x" or "\\host\share" can't leave assets/.
inline bool safeAssetName(const std::string& name) {
    if (name.empty() || name.size() > 64)
        return false;
    return std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')
               || c == '_' || c == '-';
    });
}
