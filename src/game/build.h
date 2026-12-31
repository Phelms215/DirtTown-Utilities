// Where each version of the game keeps the few things this mod uses. Every routine is checked by its first bytes, so on a version it
// does not know the mod switches itself off and says so, and the game runs as always.
#pragma once
#include <cstdint>
#include <cstring>

struct Routine { uint32_t rva; const char* bytes; };
struct Call { uint32_t site, target; };

struct GameBuild {
    const char* id;

    // of the site
    uint32_t machines, player, items, models;                     // items: the picture's list of things to draw
    uint32_t site_name, site_file, site_save;
    uint32_t poses;                                               // 0x160 bytes for each machine
    uint32_t recovery;                                            // the fee for a machine that is sent back

    // of the figure on foot
    uint32_t heading, look_yaw, look_pitch;

    // drawing
    Routine load_model, alloc, release, free_sized;
    Call frame; Routine frame_fn;                                 // runs once for each picture, after the rocks are in its list

    // the ground
    uint32_t materials, grid;
    Routine ground, cell, set_cell;

    // loose pieces: the game's own rocks, with a shape of ours
    uint32_t rocks, rock_items, physics, carried, density, grip;
    uint32_t squat;                                               // a byte: 1 while the figure bends down for a piece. It loses it when that is cut short
    uint32_t hold;                                                // how far off the hands a carried piece may get, in metres, before it is let go
    Routine rock_make, rock_remove, rock_drop, body_at, body_speed, lift_choose, lift;
    Call prompt; Routine prompt_fn;                               // writes "F  pick up the rock"
    Call stuck; Routine stuck_fn;                                 // is a piece in the ground, and with how many newtons it holds it. Asked before it is lifted

    // machines
    int pos_slot;                                                 // a machine's position, in its table of methods
    Routine foot, send_back;
    Routine make, give;                                           // a new machine out of an item, and whose it is
    Routine place_at;                                             // sets a machine down anywhere, all of it. The figure on foot is one too
};

inline const GameBuild kBuilds[] = {
    { "8bc760ee0dcf",
      0x15760, 0x15C14, 0x16CB0, 0x11A58,
      0x5C78, 0x5D20, 0x5DA0,
      0x171B0,
      0x2CB8,

      0x1190, 0x1210, 0x1214,

      { 0xF7D020, "4157415641554154555756534881ec68" },
      { 0x1CFAA80, "5756534883ec20488d42ff4889d34831" },
      { 0x1CFA980, "4883ec28ff15aea65c00904883c428c3" },
      { 0x1CFA990, "e9dbffffff9090909090909090909090" },
      { 0xEACF04, 0xF0E630 }, { 0xF0E630, "5756534883ec30c5f9efc04889cec5fa" },

      0x31B8, 0x3978,
      { 0xD19D00, "c5e057db448b81202c0000c5fa10a124" },
      { 0x8F9FB0, "5756534c8b89580800" },
      { 0x914620, "4157415641554154555756534883ec48" },

      0x11B30, 0x16FE0, 0x4A40, 0x1130C, 0x5C58, 0x11310,
      0x11391, 0x13980,
      { 0xD8CD40, "4157415641554154555756534881ec78" },
      { 0x126E500, "5756534883ec20488d1cd24889d7488b" },
      { 0xE11BA0, "4154555756534881ecc00000008bb90c" },
      { 0x4B4180, "534883ec20488b4228488b5038448944" },
      { 0x4AE100, "4883ec38488b4128c4c17a6f00488b48" },
      { 0xE10170, "4157415641554154555756534881ec38" },
      { 0xE112C0, "41564154555756534881ec78010000c5" },
      { 0x128ABBE, 0xE119B0 }, { 0xE119B0, "41565756534883ec384889cb4889d64c" },
      { 0xE1117A, 0x10680C0 }, { 0x10680C0, "4157415641554154555756534881ec28" },

      30,
      { 0xD4E440, "4157415641554154555756534881ec58" },
      { 0x10BF3A0, "5756534883ec404989ca4189d34c89c3" },
      { 0x10B36F0, "415641554154555756534881ec100100" }, { 0x109EEE0, "4157415641554154555756534881ecb8" },
      { 0xFA56B0, "4157415641554154555756534881ec68" } },
};

inline const GameBuild* FindBuild(const char* id) {
    for (const GameBuild& b : kBuilds) if (id && !strcmp(id, b.id)) return &b;
    return nullptr;
}
inline bool Matches(const uint8_t* game, const Routine& r) {
    auto hex = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
    for (int i = 0; r.bytes[i * 2]; i++)
        if (game[r.rva + i] != hex(r.bytes[i * 2]) * 16 + hex(r.bytes[i * 2 + 1])) return false;
    return true;
}
template <class T> T& At(uintptr_t p) { return *reinterpret_cast<T*>(p); }
