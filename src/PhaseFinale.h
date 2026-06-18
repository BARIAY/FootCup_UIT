#pragma once
#include <vector>
#include <SFML/Graphics.hpp>
#include "Match.h"
#include "Poule.h"

class PhaseFinale {
public:
    std::vector<Match*> huitiemes;
    std::vector<Match*> quarts;
    std::vector<Match*> demis;
    Match* finale;

    std::vector<Equipe*> classementTroisiemes;
    bool estGenere;

    PhaseFinale();
    ~PhaseFinale();

    // Vérifiez bien que cette ligne est présente :
    void genererDepuisPoules(std::vector<Poule>& poules);
    void genererDirect(std::vector<Equipe*>& toutesLesEquipes);

    void actualiserAvancement();
    void dessinerArbre(sf::RenderWindow& window, sf::Font& font, Match*& selection);

private:
    void dessinerBranche(sf::RenderWindow& win, Match* m, float x, float y, float w, float h, sf::Font& font, Match*& selection);
    void dessinerLigne(sf::RenderWindow& win, float x1, float y1, float x2, float y2);
    void dessinerTableauTroisiemes(sf::RenderWindow& window, sf::Font& font);
};