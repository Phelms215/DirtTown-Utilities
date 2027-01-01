#include "known.h"
#include <cstdint>
#include <cstring>
#include <windows.h>

namespace game {
static const struct { const char* id; uint32_t store; } LISTS[] = { { "8bc760ee0dcf", 0x20952E0 }, { "d92831bb5c11", 0x1E3F3E0 } };      // where each version of the game has the list of all it can make
struct Row { const char *name, *title, *low; uint8_t kind, made, pad[6]; };
static_assert(sizeof(Row) == 0x20);
bool Known(const MLApi* ml, const char* item) {
    for (const auto& l : LISTS) if (ml->game_id && !strcmp(ml->game_id, l.id)) {
        __try {
            const uintptr_t at = (uintptr_t)ml->game + l.store;
            const Row* rows = *(const Row* const*)at;
            const uint64_t n = *(const uint64_t*)(at + 8);
            if (!rows || !n || n > 8192) return true;
            for (uint64_t i = 0; i < n; i++) if (rows[i].name && !strcmp(rows[i].name, item)) return true;
            return false;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return true; }
    }
    return true;
}
}
