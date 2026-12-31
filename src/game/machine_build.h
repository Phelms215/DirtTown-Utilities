// Where each version of the game keeps what machine.cpp uses. As in build.h: every routine, and the code most offsets were read from,
// is checked by its bytes. On a version that is not in this list all of it stays off, and the game runs as always.
#pragma once
#include "build.h"

struct Slot { uint32_t at; Routine fn; };                          // one method in a table of methods

struct MachineBuild {
    const char* id;
    uint32_t machines;                                            // of the site: the list of its machines

    // of a machine
    uint32_t copy;                                                // a byte: another player's game runs it
    uint32_t latches, let_go;                                     // bits: the toggles that are on. The list of those a script let go
    uint32_t spec;                                                // what its item's file says
    uint32_t parts, joints;                                       // a list, 0x100 bytes for each body. The number of joints
    uint32_t levers;                                              // the levers' values
    uint32_t ask, asked, rate, loose;                             // four lists with a place for each joint, which a script fills

    // of what the item's file says: lists
    uint32_t spec_bodies, spec_joints, spec_levers;

    // the game's own face of a machine towards a script: a table of methods
    uint32_t face;
    Slot joint, pressed, speed, occupied, lever;

    // one step of a machine: its script runs in this call, and right after it the game reads the four lists
    Call step; Routine step_fn;
    Routine fill_bytes, fill_floats, alloc, release;
    Routine seen[8];                                              // code the offsets above were read from
};

inline const MachineBuild kMachineBuilds[] = {
    { "8bc760ee0dcf",
      0x15760,

      0xA0, 0x1138, 0x1D58, 0x1D70, 0x1D80, 0x1DA0, 0x1E50,
      0x2B88, 0x2BA0, 0x2BD8, 0x2BF0,

      0x20, 0x38, 0xD00,

      0x1D4BF98,
      { 0x68, { 0x1DFBD0, "4883ec28488b49084c8b81701d00004863d2" } },
      { 0x98, { 0x1D6950, "4c8b4108498b80701d000080b8a00e000000" } },
      { 0xD0, { 0x1D0C90, "534883ec304889cb488d4c2420488b430848" } },
      { 0x120, { 0x1CF770, "488b4108488b90701d000080ba1005000000" } },
      { 0x1B8, { 0x1D5580, "4157415641554154555756534883ec38c5f8" } },

      { 0x2035D6, 0x203290 }, { 0x203290, "56534883ec58488b81701d00004889cb4889d680b8281200" },
      { 0x42BC00, "56534883ec3848c74108000000004889cb4889d648395110" },
      { 0x42BC90, "56534883ec6848c74108000000004889ce4889d3c4e27d18" },
      { 0x1CFA9F0, "534883ec20b8010000004885c9480f45" },
      { 0x1CFA970, "e9ab58cdff" },
      { { 0x2036F7, "488b503849c1e6084280bc32f00000000074dd4531c0483bb3" },      // the loop over the rams: which joint has one
        { 0x20370D, "483bb3a82b0000730f488b83a02b0000803c3000" },                // was it asked
        { 0x20377B, "488b93d82b0000c5fa1004b2488b93882b0000c5fa101cb2" },        // the rate and the ask
        { 0x1EA0A4, "218338110000488b83501e00004a63940fc8000000c7049000000000" },   // letting go of a toggle
        { 0x1EA06A, "483bbb681d00000f84e50100004589084883c7014889bb601d0000" },
        { 0x1DC303, "48c1e6084903b3801d0000c5fe6f4660" },                        // where a body is
        { 0x212F54, "4c8b9b881d0000" },
        { 0x1D3EF3, "488b80701d0000488bb8080d00004885ff7424488b98000d0000" } } },   // a lever by its name
};

inline const MachineBuild* FindMachineBuild(const char* id) {
    for (const MachineBuild& b : kMachineBuilds) if (id && !strcmp(id, b.id)) return &b;
    return nullptr;
}
