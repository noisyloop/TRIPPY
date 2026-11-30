#include "RoomLoader.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iterator>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>

#include "NPC.h"
#include "UFO.h"

namespace fs = std::filesystem;

namespace {

std::string trim(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// Parses "0:npc_mother 1:npc_shadow" into slot -> id.
std::unordered_map<int, std::string> parseSlotList(const std::string& value) {
    std::unordered_map<int, std::string> out;
    std::istringstream ss(value);
    std::string tok;
    while (ss >> tok) {
        auto colon = tok.find(':');
        if (colon == std::string::npos) continue;
        try {
            out[std::stoi(tok.substr(0, colon))] = tok.substr(colon + 1);
        } catch (const std::exception&) {
            std::cerr << "[rooms] bad slot entry '" << tok << "'\n";
        }
    }
    return out;
}

bool parseDirection(const std::string& s, Direction& out) {
    if (s == "north") out = Direction::North;
    else if (s == "south") out = Direction::South;
    else if (s == "east") out = Direction::East;
    else if (s == "west") out = Direction::West;
    else return false;
    return true;
}

}  // namespace

namespace {

// Room names become file paths under assets/maps, and they arrive from save files and from
// transition/void_to values in .meta files (which can ship inside a downloaded room pack). Only
// allow the characters real room names use, so a name like "../../secret" can't escape the maps
// folder. Every built-in room matches this.
bool safeRoomName(const std::string& name) {
    if (name.empty() || name.size() > 64)
        return false;
    return std::all_of(name.begin(), name.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '_' || c == '-';
    });
}

}  // namespace

std::unique_ptr<Room> RoomLoader::load(const std::string& name) const {
    if (!safeRoomName(name)) {
        std::cerr << "[rooms] refusing unsafe room name '" << name << "'\n";
        return nullptr;
    }
    fs::path mapPath = fs::path(root_) / "maps" / (name + ".txt");
    std::ifstream mapFile(mapPath);
    if (!mapFile) {
        std::cerr << "[rooms] missing map file " << mapPath << "\n";
        return nullptr;
    }

    std::vector<std::string> lines;
    std::string line;
    size_t width = 0;
    while (std::getline(mapFile, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n'))
            line.pop_back();
        if (line.empty() && lines.empty()) continue;  // leading blank lines
        lines.push_back(line);
        width = std::max(width, line.size());
    }
    while (!lines.empty() && lines.back().empty())
        lines.pop_back();
    if (lines.empty() || width == 0) {
        std::cerr << "[rooms] map " << mapPath << " is empty\n";
        return nullptr;
    }

    const int w = static_cast<int>(width);
    const int h = static_cast<int>(lines.size());
    std::vector<Tile> tiles(static_cast<size_t>(w) * h, Tile::Floor);
    struct Slot { int tx, ty; };
    std::vector<Slot> npcSlots, itemSlots;

    for (int ty = 0; ty < h; ++ty) {
        for (int tx = 0; tx < w; ++tx) {
            char c = tx < static_cast<int>(lines[ty].size()) ? lines[ty][tx] : '#';
            Tile t = Tile::Floor;
            switch (c) {
            case '#': t = Tile::Wall; break;
            case '.': t = Tile::Floor; break;
            case '~': t = Tile::Grass; break;
            case '>': t = Tile::Door; break;
            case 'V': t = Tile::Void; break;
            case 'M': t = Tile::Mirror; break;
            case '^': t = Tile::Warp; break;
            case '=': t = Tile::Stairs; break;
            case 'u': t = Tile::CurrentN; break;
            case 'd': t = Tile::CurrentS; break;
            case 'l': t = Tile::CurrentW; break;
            case 'r': t = Tile::CurrentE; break;
            case 'N': npcSlots.push_back({tx, ty}); break;
            case 'I': itemSlots.push_back({tx, ty}); break;
            case ' ': t = Tile::Wall; break;  // padding outside the room
            default:
                std::cerr << "[rooms] " << name << ": unknown tile '" << c
                          << "' at " << tx << "," << ty << ", treating as floor\n";
            }
            tiles[static_cast<size_t>(ty) * w + tx] = t;
        }
    }

    auto room = std::make_unique<Room>(name, w, h, std::move(tiles));

    // Meta file is optional but a room without one gets defaults only.
    fs::path metaPath = fs::path(root_) / "maps" / (name + ".meta");
    std::ifstream metaFile(metaPath);
    if (!metaFile) {
        std::cerr << "[rooms] note: no meta file for room '" << name << "'\n";
        return room;
    }

    std::unordered_map<int, std::string> npcIds, itemIds;
    std::string wanderers;  // " id id " for a cheap contains check
    while (std::getline(metaFile, line)) {
        std::string t = trim(line);
        if (t.empty() || t[0] == '#' || t[0] == ';') continue;
        auto eq = t.find('=');
        if (eq == std::string::npos) continue;
        std::string key = trim(t.substr(0, eq));
        std::string value = trim(t.substr(eq + 1));

        if (key == "music_mood") {
            room->setMood(value);
        } else if (key == "on_enter_flag") {
            room->setOnEnterFlag(value);
        } else if (key == "trip" || key == "kaleidoscope" || key == "melt" || key == "chroma"
                   || key == "mandala" || key == "ripples") {
            double v = 0;
            try { v = std::clamp(std::stod(value), 0.0, 1.0); }
            catch (const std::exception&) {
                std::cerr << "[rooms] " << name << ": bad " << key << " '" << value << "'\n";
            }
            if (key == "trip") room->setTrip(v);
            else if (key == "melt") room->setMelt(v);
            else if (key == "chroma") room->setChroma(v);
            else if (key == "mandala") room->setMandala(v);
            else if (key == "ripples") room->setRipples(v);
            else room->setKaleidoscope(v);
        } else if (key == "locks" || key == "beam") {
            // locks = north:flag_name    beam = north south
            std::istringstream ss(value);
            std::string tok;
            while (ss >> tok) {
                auto colon = tok.find(':');
                Direction dir;
                if (key == "locks" && colon != std::string::npos
                    && parseDirection(tok.substr(0, colon), dir))
                    room->setLock(dir, tok.substr(colon + 1));
                else if (key == "beam" && parseDirection(tok, dir))
                    room->setBeam(dir);
                else
                    std::cerr << "[rooms] " << name << ": bad " << key << " '" << tok << "'\n";
            }
        } else if (key == "particles") {
            static const char* kinds[] = {"motes", "rain", "spores", "bubbles", "embers", "snow", "eyes", "glyphs"};
            if (std::find_if(std::begin(kinds), std::end(kinds), [&](const char* k) { return value == k; })
                != std::end(kinds))
                room->setParticles(value);
            else
                std::cerr << "[rooms] " << name << ": unknown particles '" << value << "'\n";
        } else if (key == "wander") {
            wanderers = " " + value + " ";
        } else if (key == "void_to") {
            room->setVoidTo(value);
        } else if (key == "transitions") {
            std::istringstream ss(value);
            std::string tok;
            while (ss >> tok) {
                auto colon = tok.find(':');
                Direction dir;
                if (colon != std::string::npos && parseDirection(tok.substr(0, colon), dir))
                    room->setTransition(dir, tok.substr(colon + 1));
                else
                    std::cerr << "[rooms] " << name << ": bad transition '" << tok << "'\n";
            }
        } else if (key == "npcs") {
            npcIds = parseSlotList(value);
        } else if (key == "items") {
            itemIds = parseSlotList(value);
        } else {
            std::cerr << "[rooms] " << name << ": unknown meta key '" << key << "'\n";
        }
    }

    for (size_t i = 0; i < npcSlots.size(); ++i) {
        auto it = npcIds.find(static_cast<int>(i));
        if (it == npcIds.end()) {
            std::cerr << "[rooms] " << name << ": npc slot " << i << " has no id in meta\n";
            continue;
        }
        if (it->second.rfind("ufo_", 0) == 0)
            room->addEntity(std::make_unique<UFO>(it->second, npcSlots[i].tx, npcSlots[i].ty));
        else {
            auto npc = std::make_unique<NPC>(it->second, npcSlots[i].tx, npcSlots[i].ty);
            npc->setWander(wanderers.find(" " + it->second + " ") != std::string::npos);
            room->addEntity(std::move(npc));
        }
    }
    for (size_t i = 0; i < itemSlots.size(); ++i) {
        auto it = itemIds.find(static_cast<int>(i));
        if (it == itemIds.end()) {
            std::cerr << "[rooms] " << name << ": item slot " << i << " has no id in meta\n";
            continue;
        }
        room->addEntity(std::make_unique<Entity>(it->second, EntityKind::Item,
                                                 itemSlots[i].tx, itemSlots[i].ty,
                                                 it->second));
    }
    return room;
}
