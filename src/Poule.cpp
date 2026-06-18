#include "Poule.h"

Poule::Poule(std::string n) : nom(n) {}

void Poule::genererMatchs() {
    matchs.clear();
    // Simple robin round (tutti contro tutti) pour 4 équipes
    if (equipes.size() == 4) {
        matchs.push_back(Match(equipes[0], equipes[1]));
        matchs.push_back(Match(equipes[2], equipes[3]));
        matchs.push_back(Match(equipes[0], equipes[2]));
        matchs.push_back(Match(equipes[1], equipes[3]));
        matchs.push_back(Match(equipes[0], equipes[3]));
        matchs.push_back(Match(equipes[1], equipes[2]));
    }
}