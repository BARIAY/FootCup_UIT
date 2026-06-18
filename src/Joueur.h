#pragma once
#include <string>

class Joueur {
public:
    std::string nom;
    int buts;
    int cartonsJaunes;
    int cartonsRouges;

    // Constructeur par défaut
    Joueur(std::string n) : nom(n), buts(0), cartonsJaunes(0), cartonsRouges(0) {}
};