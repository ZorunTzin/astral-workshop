#pragma once
#include "orb_choice.h"
#include "../evolution_catalog.h"

namespace Evolved {
#include "evolution_bindings.h"
using ActiveFn=bool(*)(void*,unsigned) noexcept;
inline ActiveFn active=OrbChoice::Active;
// Formula evaluation also runs for tooltips, hostile clones and hirelings.
// The combat API resolves the selected mask by player ID and native skill ID.
inline bool enabled(void* u,unsigned id) noexcept {
    if(!Curses::Player(u))return false;
    const auto* skill=Evolution::find(id);
    return skill&&skill->cls==static_cast<unsigned*>(u)[1]&&active(u,id);
}
}
