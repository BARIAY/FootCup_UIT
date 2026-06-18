#include "PhaseFinale.h"
#include <iostream>
#include <algorithm>
#include <cmath> 
#include <random>

PhaseFinale::PhaseFinale() : finale(nullptr), estGenere(false) {}

PhaseFinale::~PhaseFinale() {
    for (auto m : huitiemes) delete m;
    for (auto m : quarts) delete m;
    for (auto m : demis) delete m;
    if (finale) delete finale;
}

// 1. TRI FIFA
bool comparerEquipesFIFA(Equipe* a, Equipe* b) {
    if (a->points != b->points) return a->points > b->points;
    if (a->diffButs != b->diffButs) return a->diffButs > b->diffButs;
    if (a->butsPour != b->butsPour) return a->butsPour > b->butsPour;
    int fpA = 0, fpB = 0;
    for (auto& j : a->mesJoueurs) fpA -= (j.cartonsJaunes + j.cartonsRouges * 3);
    for (auto& j : b->mesJoueurs) fpB -= (j.cartonsJaunes + j.cartonsRouges * 3);
    if (fpA != fpB) return fpA > fpB;
    return a->nom < b->nom;
}

// 2. GENERATION INTELLIGENTE (ADAPTATIVE)
void PhaseFinale::genererDepuisPoules(std::vector<Poule>& poules) {
    if (poules.empty()) return;

    // Reset complet
    for (auto m : huitiemes) delete m; huitiemes.clear();
    for (auto m : quarts) delete m; quarts.clear();
    for (auto m : demis) delete m; demis.clear();
    if (finale) { delete finale; finale = nullptr; }
    estGenere = false;
    classementTroisiemes.clear();

    std::vector<Equipe*> chapeau1, chapeau2, chapeau3;

    // Récupération des équipes (1er et 2ème)
    for (auto& p : poules) {
        std::vector<Equipe*> c = p.equipes;
        std::sort(c.begin(), c.end(), comparerEquipesFIFA);
        if (c.size() >= 1) chapeau1.push_back(c[0]);
        if (c.size() >= 2) chapeau2.push_back(c[1]);
        if (c.size() >= 3) chapeau3.push_back(c[2]);
    }

    // --- CAS SPECIAL : EURO (24 Equipes = 6 Groupes) ---
    if (poules.size() == 6) {
        classementTroisiemes = chapeau3;
        std::vector<Equipe*> best3 = chapeau3;
        // Tri des 3èmes pour prendre les 4 meilleurs
        std::sort(best3.begin(), best3.end(), comparerEquipesFIFA);

        if (chapeau1.size() >= 6 && chapeau2.size() >= 6 && best3.size() >= 4) {
            // Création des 8èmes spécifiques Euro
            for (int i = 0; i < 4; i++) huitiemes.push_back(new Match(chapeau1[i], best3[3 - i])); // 4 meilleurs 1ers vs 3èmes
            huitiemes.push_back(new Match(chapeau1[4], chapeau2[1]));
            huitiemes.push_back(new Match(chapeau1[5], chapeau2[0]));
            huitiemes.push_back(new Match(chapeau2[2], chapeau2[5]));
            huitiemes.push_back(new Match(chapeau2[3], chapeau2[4]));
        }
    }
    // --- CAS : 32 EQUIPES (8 Groupes) -> On remplit les HUITIEMES ---
    else if (poules.size() >= 8) {
        size_t limit = std::min(chapeau1.size(), chapeau2.size());
        for (size_t i = 0; i < limit; i += 2) {
            if (i + 1 < limit) {
                huitiemes.push_back(new Match(chapeau1[i], chapeau2[i + 1]));
                huitiemes.push_back(new Match(chapeau1[i + 1], chapeau2[i]));
            }
        }
    }
    // --- CAS : 16 EQUIPES (4 Groupes) -> On remplit les QUARTS ---
    else if (poules.size() == 4) {
        size_t limit = std::min(chapeau1.size(), chapeau2.size());
        for (size_t i = 0; i < limit; i += 2) {
            if (i + 1 < limit) {
                // On pousse directement dans QUARTS
                quarts.push_back(new Match(chapeau1[i], chapeau2[i + 1]));
                quarts.push_back(new Match(chapeau1[i + 1], chapeau2[i]));
            }
        }
    }
    // --- CAS : 8 EQUIPES (2 Groupes) -> On remplit les DEMIS ---
    else if (poules.size() == 2) {
        if (chapeau1.size() >= 2 && chapeau2.size() >= 2) {
            // On pousse directement dans DEMIS
            demis.push_back(new Match(chapeau1[0], chapeau2[1]));
            demis.push_back(new Match(chapeau1[1], chapeau2[0]));
        }
    }

    // Initialisation des tours suivants (vides) pour éviter les trous
    // On ne remplit que si le tour précédent existe

    // Si on a des 8èmes, on prépare les quarts
    if (!huitiemes.empty()) {
        for (int i = 0; i < 4; i++) quarts.push_back(new Match(new Equipe("?", "?", "", 0), new Equipe("?", "?", "", 0)));
    }

    // Si on a des quarts (soit créés, soit préparés), on prépare les demis
    if (!quarts.empty()) {
        for (int i = 0; i < 2; i++) demis.push_back(new Match(new Equipe("?", "?", "", 0), new Equipe("?", "?", "", 0)));
    }

    // Finale (toujours là)
    finale = new Match(new Equipe("?", "?", "", 0), new Equipe("?", "?", "", 0));
    estGenere = true;
}

// 3. GENERATION DIRECTE (4 équipes)
void PhaseFinale::genererDirect(std::vector<Equipe*>& toutesLesEquipes) {
    if (toutesLesEquipes.size() < 4) return;

    for (auto m : huitiemes) delete m; huitiemes.clear();
    for (auto m : quarts) delete m; quarts.clear();
    for (auto m : demis) delete m; demis.clear();
    if (finale) { delete finale; finale = nullptr; }
    estGenere = false;

    std::vector<Equipe*> copie = toutesLesEquipes;
    std::random_device rd; std::mt19937 g(rd());
    std::shuffle(copie.begin(), copie.end(), g);

    demis.push_back(new Match(copie[0], copie[1]));
    demis.push_back(new Match(copie[2], copie[3]));
    finale = new Match(new Equipe("?", "?", "", 0), new Equipe("?", "?", "", 0));
    estGenere = true;
}

void PhaseFinale::actualiserAvancement() {
    if (!estGenere) return;

    // Avancer Huitièmes -> Quarts
    if (!huitiemes.empty() && !quarts.empty()) {
        for (int i = 0; i < huitiemes.size(); i += 2) {
            if (i + 1 < huitiemes.size() && i / 2 < quarts.size()) {
                if (huitiemes[i]->estTermine) quarts[i / 2]->equipeA = huitiemes[i]->getVainqueur();
                if (huitiemes[i + 1]->estTermine) quarts[i / 2]->equipeB = huitiemes[i + 1]->getVainqueur();
            }
        }
    }

    // Avancer Quarts -> Demis
    if (!quarts.empty() && !demis.empty()) {
        for (int i = 0; i < quarts.size(); i += 2) {
            if (i + 1 < quarts.size() && i / 2 < demis.size()) {
                if (quarts[i]->estTermine) demis[i / 2]->equipeA = quarts[i]->getVainqueur();
                if (quarts[i + 1]->estTermine) demis[i / 2]->equipeB = quarts[i + 1]->getVainqueur();
            }
        }
    }

    // Avancer Demis -> Finale
    if (demis.size() >= 2 && finale) {
        if (demis[0]->estTermine) finale->equipeA = demis[0]->getVainqueur();
        if (demis[1]->estTermine) finale->equipeB = demis[1]->getVainqueur();
    }
}

// 4. DESSIN ARBRE (Adaptatif)
void PhaseFinale::dessinerArbre(sf::RenderWindow& window, sf::Font& font, Match*& selection) {
    float boxW = 210.0f; float boxH = 50.0f;
    float screenW = 1280.0f;

    // Calcul dynamique des positions X selon la profondeur de l'arbre
    // Si pas de 8èmes, on décale tout vers la gauche pour centrer
    bool hasHuitiemes = !huitiemes.empty();
    bool hasQuarts = !quarts.empty();

    float col1 = 30.0f;
    float col2 = 300.0f;
    float col3 = 570.0f;
    float col4 = 840.0f;

    // Recentrage si on commence plus tard
    if (!hasHuitiemes) {
        // Si on commence aux Quarts (16 équipes)
        col1 = -500; // Hors écran
        col2 = (screenW - (3 * boxW + 160)) / 2.0f; // Quarts au début
        col3 = col2 + boxW + 80;
        col4 = col3 + boxW + 80;
    }
    if (!hasHuitiemes && !hasQuarts) {
        // Si on commence aux Demis (4 ou 8 équipes)
        col1 = -500; col2 = -500;
        col3 = (screenW - (2 * boxW + 80)) / 2.0f; // Demis au début (Gauche)
        col4 = col3 + boxW + 80;                   // Finale (Droite)
    }

    std::vector<float> yH, yQ, yD;

    // HUITIEMES
    if (hasHuitiemes) {
        float availableH = 720.0f - 100.0f;
        float gapH = (huitiemes.size() > 1) ? (availableH - huitiemes.size() * boxH) / (huitiemes.size() - 1) : 0; if (gapH > 100) gapH = 100;
        float startYH = 80.0f + (availableH - (huitiemes.size() * boxH + (huitiemes.size() - 1) * gapH)) / 2.0f;
        for (int i = 0; i < huitiemes.size(); i++) {
            float y = startYH + i * (boxH + gapH); yH.push_back(y + boxH / 2.0f);
            dessinerBranche(window, huitiemes[i], col1, y, boxW, boxH, font, selection);
        }
    }

    // QUARTS
    if (hasQuarts) {
        for (int i = 0; i < quarts.size(); i++) {
            float cY;
            if (hasHuitiemes && i * 2 + 1 < yH.size()) {
                cY = (yH[i * 2] + yH[i * 2 + 1]) / 2.0f;
            }
            else {
                // Calcul position verticale si c'est le 1er tour
                float gapQ = 80.0f; // Espace entre quarts
                float totalH = quarts.size() * boxH + (quarts.size() - 1) * gapQ;
                cY = 80.0f + (620.0f - totalH) / 2.0f + i * (boxH + gapQ) + boxH / 2.0f;
            }
            yQ.push_back(cY);
            dessinerBranche(window, quarts[i], col2, cY - boxH / 2.0f, boxW, boxH, font, selection);
            if (hasHuitiemes) {
                dessinerLigne(window, col1 + boxW, yH[i * 2], col2, cY);
                dessinerLigne(window, col1 + boxW, yH[i * 2 + 1], col2, cY);
            }
        }
    }

    // DEMIS
    if (!demis.empty()) {
        for (int i = 0; i < demis.size(); i++) {
            float cY;
            if (hasQuarts && i * 2 + 1 < yQ.size()) {
                cY = (yQ[i * 2] + yQ[i * 2 + 1]) / 2.0f;
            }
            else {
                // Calcul position verticale si c'est le 1er tour (8 équipes)
                cY = 250.0f + i * 200.0f;
            }
            yD.push_back(cY);
            dessinerBranche(window, demis[i], col3, cY - boxH / 2.0f, boxW, boxH, font, selection);
            if (hasQuarts) {
                dessinerLigne(window, col2 + boxW, yQ[i * 2], col3, cY);
                dessinerLigne(window, col2 + boxW, yQ[i * 2 + 1], col3, cY);
            }
        }
    }

    // FINALE
    if (finale && yD.size() >= 2) {
        float cY = (yD[0] + yD[1]) / 2.0f;
        dessinerBranche(window, finale, col4, cY - boxH / 2.0f, boxW + 20, boxH + 10, font, selection);
        dessinerLigne(window, col3 + boxW, yD[0], col4, cY);
        dessinerLigne(window, col3 + boxW, yD[1], col4, cY);
        sf::Text t; t.setFont(font); t.setString("FINALE"); t.setPosition(col4 + 75, cY - boxH / 2.0f - 30);
        t.setCharacterSize(22); t.setFillColor(sf::Color(255, 215, 0)); t.setStyle(sf::Text::Bold); window.draw(t);
    }
}

void PhaseFinale::dessinerTableauTroisiemes(sf::RenderWindow& window, sf::Font& font) {}

void PhaseFinale::dessinerBranche(sf::RenderWindow& win, Match* m, float x, float y, float w, float h, sf::Font& font, Match*& selection) {
    sf::RectangleShape box(sf::Vector2f(w, h)); box.setPosition(x, y);
    sf::Color colorBase(30, 35, 45); sf::Color colorBorder(60, 65, 75);
    if (m == selection) { colorBase = sf::Color(40, 50, 65); colorBorder = sf::Color(0, 200, 255); }
    box.setFillColor(colorBase); box.setOutlineColor(colorBorder); box.setOutlineThickness(1);
    sf::Vector2i mPos = sf::Mouse::getPosition(win);
    bool hover = (mPos.x >= x && mPos.x <= x + w && mPos.y >= y && mPos.y <= y + h);
    if (hover) box.setFillColor(sf::Color(40, 50, 70));
    if (hover && sf::Mouse::isButtonPressed(sf::Mouse::Left)) selection = m;
    win.draw(box);
    sf::RectangleShape bar(sf::Vector2f(4, h)); bar.setPosition(x, y);
    if (m->estTermine) bar.setFillColor(sf::Color(40, 180, 60)); else bar.setFillColor(sf::Color(100, 100, 100));
    win.draw(bar);
    sf::Text t; t.setFont(font); t.setCharacterSize(13); t.setStyle(sf::Text::Bold); t.setFillColor(sf::Color::White);
    if (m->equipeA->nom == "?" || m->equipeB->nom == "?") {
        t.setString("En attente..."); t.setFillColor(sf::Color(100, 100, 120)); t.setStyle(sf::Text::Italic);
        sf::FloatRect r = t.getLocalBounds(); t.setOrigin(r.width / 2, r.height / 2); t.setPosition(x + w / 2, y + h / 2 - 2); win.draw(t);
    }
    else {
        sf::Text tA = t; tA.setString(m->equipeA->nom);
        if (tA.getLocalBounds().width > w / 2 - 30) { std::string s = m->equipeA->nom; while (s.size() > 0 && tA.getLocalBounds().width > w / 2 - 35) { s.pop_back(); tA.setString(s + ".."); } }
        tA.setPosition(x + 15, y + h / 2 - 8); win.draw(tA);
        sf::Text tB = t; tB.setString(m->equipeB->nom);
        if (tB.getLocalBounds().width > w / 2 - 30) { std::string s = m->equipeB->nom; while (s.size() > 0 && tB.getLocalBounds().width > w / 2 - 35) { s.pop_back(); tB.setString(s + ".."); } }
        tB.setOrigin(tB.getLocalBounds().width, 0); tB.setPosition(x + w - 15, y + h / 2 - 8); win.draw(tB);
        sf::Text tS = t;
        if (m->estTermine) {
            std::string scoreTxt = std::to_string(m->scoreA) + " - " + std::to_string(m->scoreB);
            tS.setString(scoreTxt); tS.setFillColor(sf::Color(255, 215, 0)); tS.setCharacterSize(16);
            if (m->penaltiesA > 0 || m->penaltiesB > 0) {
                sf::FloatRect rMain = tS.getLocalBounds(); tS.setOrigin(rMain.width / 2, rMain.height / 2); tS.setPosition(x + w / 2, y + h / 2 - 6); win.draw(tS);
                sf::Text tPen = t; tPen.setCharacterSize(10); tPen.setFillColor(sf::Color(150, 150, 150));
                tPen.setString("(" + std::to_string(m->penaltiesA) + "-" + std::to_string(m->penaltiesB) + " tab)");
                sf::FloatRect rPen = tPen.getLocalBounds(); tPen.setOrigin(rPen.width / 2, 0); tPen.setPosition(x + w / 2, y + h / 2 + 4); win.draw(tPen);
            }
            else {
                sf::FloatRect rS = tS.getLocalBounds(); tS.setOrigin(rS.width / 2, rS.height / 2); tS.setPosition(x + w / 2, y + h / 2 - 2); win.draw(tS);
            }
        }
        else {
            tS.setString("vs"); tS.setFillColor(sf::Color(0, 200, 255)); tS.setCharacterSize(12);
            sf::FloatRect rS = tS.getLocalBounds(); tS.setOrigin(rS.width / 2, rS.height / 2); tS.setPosition(x + w / 2, y + h / 2 - 2); win.draw(tS);
        }
    }
}

void PhaseFinale::dessinerLigne(sf::RenderWindow& win, float x1, float y1, float x2, float y2) {
    sf::Color c(60, 70, 80); float mid = (x1 + x2) / 2;
    sf::RectangleShape l1(sf::Vector2f(mid - x1, 2)); l1.setPosition(x1, y1 - 1); l1.setFillColor(c); win.draw(l1);
    sf::RectangleShape l2(sf::Vector2f(2, std::abs(y2 - y1))); l2.setPosition(mid - 1, std::min(y1, y2)); l2.setFillColor(c); win.draw(l2);
    sf::RectangleShape l3(sf::Vector2f(x2 - mid, 2)); l3.setPosition(mid, y2 - 1); l3.setFillColor(c); win.draw(l3);
}