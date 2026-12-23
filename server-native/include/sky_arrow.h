// The rubble that falls from the sky in the raid of the Eochaid (sky_arrow.cpp).
#pragma once

namespace sky {
// Switches the launchers of the map with this name. `each_once`: the first round goes over all of them.
void rain(const char* manager, bool on, bool each_once);
}
