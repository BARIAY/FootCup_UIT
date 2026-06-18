#pragma once
#include <vector>
#include <string>
#include "Equipe.h"
#include "Match.h"

class Poule {
public:
    std::string nom;
    std::vector<Equipe*> equipes;
    std::vector<Match> matchs;

    Poule(std::string n);
    void genererMatchs();
};