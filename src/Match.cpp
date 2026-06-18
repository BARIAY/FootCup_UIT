#include "Match.h"

Match::Match(Equipe* a, Equipe* b)
    : equipeA(a), equipeB(b),
    scoreA(0), scoreB(0),
    penaltiesA(0), penaltiesB(0),
    estTermine(false),
    buteursA(""), cartonsA(""),
    buteursB(""), cartonsB("")
{
}

Equipe* Match::getVainqueur() {
    if (!estTermine) return nullptr;
    if (scoreA > scoreB) return equipeA;
    if (scoreB > scoreA) return equipeB;
    // Si égalité, on regarde les tirs au but
    if (penaltiesA > penaltiesB) return equipeA;
    if (penaltiesB > penaltiesA) return equipeB;
    return nullptr; // Match nul strict sans TAB
}

void Match::validerScore(int sA, int sB, int pA, int pB, std::string bA, std::string cA, std::string bB, std::string cB) {

    // --- ETAPE 1 : SI LE MATCH ETAIT DEJA JOUE, ON ANNULE L'ANCIEN RESULTAT ---
    if (estTermine) {
        // On retire les stats de l'équipe A
        equipeA->matchsJoues--;
        equipeA->butsPour -= scoreA;
        equipeA->butsContre -= scoreB;
        equipeA->diffButs = equipeA->butsPour - equipeA->butsContre;

        if (scoreA > scoreB) { equipeA->points -= 3; equipeA->nbGagnes--; }
        else if (scoreA == scoreB) { equipeA->points -= 1; equipeA->nbNuls--; }
        else { equipeA->nbDefaites--; }

        // On retire les stats de l'équipe B
        equipeB->matchsJoues--;
        equipeB->butsPour -= scoreB;
        equipeB->butsContre -= scoreA;
        equipeB->diffButs = equipeB->butsPour - equipeB->butsContre;

        if (scoreB > scoreA) { equipeB->points -= 3; equipeB->nbGagnes--; }
        else if (scoreB == scoreA) { equipeB->points -= 1; equipeB->nbNuls--; }
        else { equipeB->nbDefaites--; }
    }

    // --- ETAPE 2 : MISE A JOUR DES DONNEES ---
    scoreA = sA;
    scoreB = sB;
    penaltiesA = pA;
    penaltiesB = pB;

    buteursA = bA; cartonsA = cA;
    buteursB = bB; cartonsB = cB;

    estTermine = true;

    // --- ETAPE 3 : APPLICATION DU NOUVEAU RESULTAT ---

    // Equipe A
    equipeA->matchsJoues++;
    equipeA->butsPour += scoreA;
    equipeA->butsContre += scoreB;
    equipeA->diffButs = equipeA->butsPour - equipeA->butsContre;

    if (scoreA > scoreB) { equipeA->points += 3; equipeA->nbGagnes++; }
    else if (scoreA == scoreB) { equipeA->points += 1; equipeA->nbNuls++; }
    else { equipeA->nbDefaites++; }

    // Equipe B
    equipeB->matchsJoues++;
    equipeB->butsPour += scoreB;
    equipeB->butsContre += scoreA;
    equipeB->diffButs = equipeB->butsPour - equipeB->butsContre;

    if (scoreB > scoreA) { equipeB->points += 3; equipeB->nbGagnes++; }
    else if (scoreB == scoreA) { equipeB->points += 1; equipeB->nbNuls++; }
    else { equipeB->nbDefaites++; }
}