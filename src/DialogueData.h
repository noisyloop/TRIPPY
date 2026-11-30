#pragma once

#include <string>
#include <unordered_map>

#include "Dialogue.h"
#include "Duel.h"

// The Deep: the second half of the world (canal, observatory, mycelium, channel lanes, arcade,
// attic, the gate and the afterparty). Kept out of Dialogue.cpp / Duel.cpp so those stay readable.
void addDeepDialogue(std::unordered_map<std::string, DialogueTree>& trees);
void addDeepDuels(std::unordered_map<std::string, DuelScript>& duels);
