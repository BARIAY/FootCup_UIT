#pragma once
#include "Equipe.h"
#include <string>

class Match {
public:
    Equipe* equipeA;
    Equipe* equipeB;

    int scoreA;
    int scoreB;

    // NOUVEAU : Scores des Tirs au But
    int penaltiesA;
    int penaltiesB;

    bool estTermine;

    std::string buteursA;
    std::string cartonsA;
    std::string buteursB;
    std::string cartonsB;

    Match(Equipe* a, Equipe* b);

    // Mise à jour de la fonction de validation (ajouts pA, pB)
    void validerScore(int sA, int sB, int pA, int pB, std::string bA, std::string cA, std::string bB, std::string cB);

    Equipe* getVainqueur();
};