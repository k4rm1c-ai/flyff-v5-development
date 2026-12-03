#include <assert.h>
#include "../_PendingPk/World/PkGroundVisual181.h"

int main() {
    const unsigned long fallback=502; // existing v5 GenMatSuitbox item model
    const unsigned long hand=11,basque=30051,sword=21;
    const auto hasModel=[](unsigned long id) {return id==502 || id==21;};
    assert(PkGroundVisual181::Choose(hand,fallback,hasModel)==fallback);
    assert(PkGroundVisual181::Choose(basque,fallback,hasModel)==fallback);
    assert(PkGroundVisual181::Choose(sword,fallback,hasModel)==sword);
}
