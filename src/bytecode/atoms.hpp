#pragma once

#include <cstdint>

namespace qthu::bc {
    // QuickJS's built-in atoms, numbered exactly as in quickjs.c: 0 is JS_ATOM_NULL, the rest follow
    // quickjs-atom.h, and js_atom_end is where a bytecode file's own atom table starts.
    enum js_atom : uint32_t {
        js_atom_NULL = 0,
#define DEF(name, str) js_atom_##name,
#include "quickjs-atom.h"
#undef DEF
        js_atom_end,
    };
}
