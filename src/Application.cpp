#include "Application.h"
#include <iostream>
#include <algorithm>
#include <random>
#include <sstream>
#include <fstream>
#include <filesystem> 
#include <cmath> 

namespace fs = std::filesystem;

// =========================================================
//      PALETTE DE COULEURS "PROFESSIONAL THEME"
// =========================================================
const sf::Color COL_BG(10, 15, 25);
const sf::Color COL_PANEL(20, 30, 45);
const sf::Color COL_BORDER(40, 50, 70);
const sf::Color COL_ACCENT(0, 160, 230);     // Bleu pro
const sf::Color COL_GOLD(218, 165, 32);      // Or "GoldenRod" (plus sobre)
const sf::Color COL_TEXT_MAIN(240, 240, 240);
const sf::Color COL_TEXT_SEC(160, 170, 180);
const sf::Color COL_HOVER(30, 45, 65);

// UTILITAIRES
void adapterTexte(sf::Text& texte, float largeurMax) {
    if (texte.getLocalBounds().width <= largeurMax) return;
    std::string str = texte.getString();
    while (texte.getLocalBounds().width > largeurMax && str.size() > 0) {
        str.pop_back(); texte.setString(str + "...");
    }
}

// =========================================================
// CONSTRUCTEUR & DESTRUCTEUR
// =========================================================
Application::Application()
    : fenetre(sf::VideoMode(1280, 720), "FootCup UIT - Manager", sf::Style::Titlebar | sf::Style::Close),
    etatActuel(ETAT_MENU), etatPrecedent(ETAT_MENU), matchSelectionne(nullptr), pagePoules(0),
    nombreEquipesVoulu(32), indexEdition(0), montrerClassement3emes(false), nomTournoiActuel("MonTournoi"),
    fichierEnRenommage("")
{
    fenetre.setFramerateLimit(60);

    if (!police.loadFromFile("assets/arial.ttf")) {
        if (!police.loadFromFile("C:/Windows/Fonts/segoeui.ttf")) police.loadFromFile("C:/Windows/Fonts/arial.ttf");
    }

    if (textureFond.loadFromFile("assets/stade.jpg")) {
        spriteFond.setTexture(textureFond);
        float sx = 1280.f / textureFond.getSize().x;
        float sy = 720.f / textureFond.getSize().y;
        spriteFond.setScale(sx, sy);
        // Teinte bleu nuit profond pour faire ressortir l'interface
        spriteFond.setColor(sf::Color(40, 45, 60));
    }

    if (textureLogo.loadFromFile("assets/logo.png")) {
        textureLogo.setSmooth(true);
        spriteLogo.setTexture(textureLogo);
        float scaleFactor = 140.0f / textureLogo.getSize().y; // Un peu plus discret
        spriteLogo.setScale(scaleFactor, scaleFactor);
        spriteLogo.setPosition(60, 40);
    }

    boxNomTournoi = new InputBox(440, 300, 400, 50, police, "Ex: Coupe du Monde 2026");
    boxRenommer = new InputBox(0, 0, 300, 50, police, "Nouveau nom...");

    boxNom = new InputBox(440, 220, 400, 40, police, "");
    boxManager = new InputBox(440, 320, 400, 40, police, "");
    boxImage = new InputBox(440, 420, 400, 40, police, "");

    boxScoreA = new InputBox(450, 200, 80, 60, police, "Score");
    boxPenaltiesA = new InputBox(350, 200, 80, 60, police, "T.A.B");
    boxButeursA = new InputBox(200, 320, 400, 40, police, "Buteurs A (ex: Messi:2)");
    boxCartonsA = new InputBox(200, 420, 400, 40, police, "Cartons A (ex: Ramos:J)");

    boxScoreB = new InputBox(750, 200, 80, 60, police, "Score");
    boxPenaltiesB = new InputBox(850, 200, 80, 60, police, "T.A.B");
    boxButeursB = new InputBox(680, 320, 400, 40, police, "Buteurs B");
    boxCartonsB = new InputBox(680, 420, 400, 40, police, "Cartons B");

    chargerHistoriqueGlobal();
}

Application::~Application() {
    for (auto e : toutesLesEquipes) delete e;
    delete boxNomTournoi; delete boxRenommer;
    delete boxNom; delete boxManager; delete boxImage;
    delete boxScoreA; delete boxScoreB; delete boxPenaltiesA; delete boxPenaltiesB;
    delete boxButeursA; delete boxCartonsA; delete boxButeursB; delete boxCartonsB;
}

void Application::run() { while (fenetre.isOpen()) { traiterEvenements(); dessiner(); } }
void Application::changerEtat(EtatJeu etat) { etatPrecedent = etatActuel; etatActuel = etat; }

// =========================================================
// SYSTEME DE FICHIERS & HISTORIQUE
// =========================================================

Equipe* Application::getEquipeParNom(std::string nom) {
    for (auto e : toutesLesEquipes) if (e->nom == nom) return e;
    return nullptr;
}

void Application::chargerHistoriqueGlobal() {
    historiqueGlobal.clear();
    std::ifstream file("champions.txt");
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string segment; std::vector<std::string> v;
            while (std::getline(ss, segment, '|')) v.push_back(segment);
            if (v.size() >= 4) {
                LigneHistorique h;
                h.nomTournoi = v[0]; h.vainqueur = v[1]; h.meilleurButeur = v[2];
                try { h.nbButs = std::stoi(v[3]); }
                catch (...) { h.nbButs = 0; }
                historiqueGlobal.push_back(h);
            }
        }
        file.close();
    }
}

void Application::sauvegarderHistoriqueGlobal() {
    std::ofstream file("champions.txt");
    if (file.is_open()) {
        for (const auto& h : historiqueGlobal) {
            file << h.nomTournoi << "|" << h.vainqueur << "|" << h.meilleurButeur << "|" << h.nbButs << "\n";
        }
        file.close();
    }
}

void Application::ajouterVainqueurAuPalmares() {
    if (!arbre.finale || !arbre.finale->estTermine) return;
    Equipe* winner = arbre.finale->getVainqueur();
    if (!winner || winner->nom == "?") return;

    std::string topScorerName = "Aucun"; int maxGoals = -1;
    for (auto eq : toutesLesEquipes) {
        for (auto& j : eq->mesJoueurs) {
            if (j.buts > maxGoals) { maxGoals = j.buts; topScorerName = j.nom + " (" + eq->nom + ")"; }
        }
    }
    if (maxGoals <= 0) { topScorerName = "N/A"; maxGoals = 0; }

    bool existe = false;
    for (auto& h : historiqueGlobal) {
        if (h.nomTournoi == nomTournoiActuel) {
            h.vainqueur = winner->nom; h.meilleurButeur = topScorerName; h.nbButs = maxGoals;
            existe = true; break;
        }
    }
    if (!existe) {
        LigneHistorique h; h.nomTournoi = nomTournoiActuel; h.vainqueur = winner->nom; h.meilleurButeur = topScorerName; h.nbButs = maxGoals;
        historiqueGlobal.push_back(h);
    }
    sauvegarderHistoriqueGlobal();
}

void Application::sauvegarderTournoi() {
    if (!fs::exists("saves")) fs::create_directory("saves");
    std::string filename = "saves/" + nomTournoiActuel + ".txt";
    std::ofstream file(filename);

    if (file.is_open()) {
        file << "[CONFIG]\n" << etatActuel << "\n" << nombreEquipesVoulu << "\n" << indexEdition << "\n";
        file << "[EQUIPES]\n" << toutesLesEquipes.size() << "\n";
        for (auto eq : toutesLesEquipes) {
            file << eq->nom << "|" << eq->code << "|" << eq->cheminImage << "|"
                << eq->points << "|" << eq->butsPour << "|" << eq->butsContre << "|"
                << eq->matchsJoues << "|" << eq->nbGagnes << "|" << eq->nbNuls << "|" << eq->nbDefaites << "\n";
            file << eq->mesJoueurs.size() << "\n";
            for (auto& j : eq->mesJoueurs) file << j.nom << "|" << j.buts << "|" << j.cartonsJaunes << "|" << j.cartonsRouges << "\n";
        }
        file << "[MATCHS_POULES]\n" << mesPoules.size() << "\n";
        for (auto& p : mesPoules) {
            file << "GROUPE|" << p.nom << "\n";
            for (auto& m : p.matchs) {
                file << m.equipeA->nom << "|" << m.equipeB->nom << "|"
                    << m.scoreA << "|" << m.scoreB << "|" << m.penaltiesA << "|" << m.penaltiesB << "|" << (m.estTermine ? "1" : "0") << "\n";
            }
            file << "FIN_GROUPE\n";
        }
        file << "[PHASE_FINALE]\n" << (arbre.estGenere ? "1" : "0") << "\n";
        if (arbre.estGenere) {
            auto saveMatchs = [&](std::vector<Match*>& liste) {
                file << liste.size() << "\n";
                for (auto m : liste) {
                    file << (m->equipeA ? m->equipeA->nom : "?") << "|" << (m->equipeB ? m->equipeB->nom : "?") << "|"
                        << m->scoreA << "|" << m->scoreB << "|" << m->penaltiesA << "|" << m->penaltiesB << "|" << (m->estTermine ? "1" : "0") << "\n";
                }
                };
            saveMatchs(arbre.huitiemes); saveMatchs(arbre.quarts); saveMatchs(arbre.demis);
            if (arbre.finale) {
                file << "1\n" << (arbre.finale->equipeA ? arbre.finale->equipeA->nom : "?") << "|" << (arbre.finale->equipeB ? arbre.finale->equipeB->nom : "?") << "|"
                    << arbre.finale->scoreA << "|" << arbre.finale->scoreB << "|" << arbre.finale->penaltiesA << "|" << arbre.finale->penaltiesB << "|" << (arbre.finale->estTermine ? "1" : "0") << "\n";
            }
            else file << "0\n";
        }
        file.close();
    }
}

void Application::scannerSauvegardes() {
    listeSauvegardes.clear();
    if (fs::exists("saves")) {
        for (const auto& entry : fs::directory_iterator("saves")) {
            if (entry.path().extension() == ".txt") listeSauvegardes.push_back(entry.path().stem().string());
        }
    }
}

bool Application::chargerTournoi(std::string nomFichier) {
    std::string path = "saves/" + nomFichier + ".txt";
    std::ifstream file(path);
    if (!file.is_open()) return false;

    for (auto e : toutesLesEquipes) delete e;
    toutesLesEquipes.clear(); mesPoules.clear(); indexEdition = 0;
    if (arbre.finale) { delete arbre.finale; arbre.finale = nullptr; }
    arbre.huitiemes.clear(); arbre.quarts.clear(); arbre.demis.clear(); arbre.estGenere = false;

    nomTournoiActuel = nomFichier;
    std::string line;
    Poule* pouleActuelle = nullptr;

    while (std::getline(file, line)) {
        if (line == "[CONFIG]") { int eState; file >> eState >> nombreEquipesVoulu >> indexEdition; etatActuel = (eState > ETAT_POULES) ? ETAT_POULES : (EtatJeu)eState; }
        else if (line == "[EQUIPES]") {
            int nb; file >> nb; file.ignore();
            for (int i = 0; i < nb; i++) {
                std::getline(file, line); std::stringstream ss(line); std::string s; std::vector<std::string> v;
                while (std::getline(ss, s, '|')) v.push_back(s);
                if (v.size() >= 3) {
                    Equipe* e = new Equipe(v[0], v[1], v[2], 80); e->chargerImage();
                    if (v.size() >= 6) { e->points = std::stoi(v[3]); e->butsPour = std::stoi(v[4]); e->butsContre = std::stoi(v[5]); e->diffButs = e->butsPour - e->butsContre; }
                    if (v.size() >= 10) { e->matchsJoues = std::stoi(v[6]); e->nbGagnes = std::stoi(v[7]); e->nbNuls = std::stoi(v[8]); e->nbDefaites = std::stoi(v[9]); }
                    int nbJ; file >> nbJ; file.ignore();
                    for (int k = 0; k < nbJ; k++) {
                        std::getline(file, line); std::stringstream ssJ(line); std::string sJ; std::vector<std::string> vJ;
                        while (std::getline(ssJ, sJ, '|')) vJ.push_back(sJ);
                        if (vJ.size() >= 4) { Joueur j; j.nom = vJ[0]; j.buts = std::stoi(vJ[1]); j.cartonsJaunes = std::stoi(vJ[2]); j.cartonsRouges = std::stoi(vJ[3]); e->mesJoueurs.push_back(j); }
                    }
                    toutesLesEquipes.push_back(e);
                }
            }
        }
        else if (line == "[MATCHS_POULES]") { int nbP; file >> nbP; file.ignore(); }
        else if (line.find("GROUPE|") == 0) { mesPoules.push_back(Poule(line.substr(7))); pouleActuelle = &mesPoules.back(); }
        else if (line == "FIN_GROUPE") { pouleActuelle = nullptr; }
        else if (pouleActuelle != nullptr && line.find("|") != std::string::npos && line.find("[") == std::string::npos) {
            std::stringstream ss(line); std::vector<std::string> v; std::string s;
            while (std::getline(ss, s, '|')) v.push_back(s);
            if (v.size() >= 7) {
                Equipe* eA = getEquipeParNom(v[0]); Equipe* eB = getEquipeParNom(v[1]);
                if (eA && eB) {
                    bool hA = 0; for (auto e : pouleActuelle->equipes) if (e == eA) hA = 1; if (!hA) pouleActuelle->equipes.push_back(eA);
                    bool hB = 0; for (auto e : pouleActuelle->equipes) if (e == eB) hB = 1; if (!hB) pouleActuelle->equipes.push_back(eB);
                    Match m(eA, eB); m.scoreA = std::stoi(v[2]); m.scoreB = std::stoi(v[3]); m.penaltiesA = std::stoi(v[4]); m.penaltiesB = std::stoi(v[5]); m.estTermine = (v[6] == "1");
                    pouleActuelle->matchs.push_back(m);
                }
            }
        }
        else if (line == "[PHASE_FINALE]") {
            std::string gen; std::getline(file, gen);
            if (gen == "1") {
                if (nombreEquipesVoulu == 4) arbre.genererDirect(toutesLesEquipes); else arbre.genererDepuisPoules(mesPoules);
                auto loadV = [&](std::vector<Match*>& vec) {
                    std::string ln; std::getline(file, ln); int nb = 0; try { nb = std::stoi(ln); }
                    catch (...) {}
                    for (int i = 0;i < nb;i++) {
                        std::string ml; std::getline(file, ml);
                        if (i < vec.size()) {
                            std::stringstream ssM(ml); std::vector<std::string> vM; std::string sM;
                            while (std::getline(ssM, sM, '|')) vM.push_back(sM);
                            if (vM.size() >= 7) {
                                Equipe* eA = getEquipeParNom(vM[0]); if (eA) vec[i]->equipeA = eA;
                                Equipe* eB = getEquipeParNom(vM[1]); if (eB) vec[i]->equipeB = eB;
                                vec[i]->scoreA = std::stoi(vM[2]); vec[i]->scoreB = std::stoi(vM[3]);
                                vec[i]->penaltiesA = std::stoi(vM[4]); vec[i]->penaltiesB = std::stoi(vM[5]);
                                vec[i]->estTermine = (vM[6] == "1");
                            }
                        }
                    }
                    };
                loadV(arbre.huitiemes); loadV(arbre.quarts); loadV(arbre.demis);
                std::string lnF; std::getline(file, lnF); int nbF = 0; try { nbF = std::stoi(lnF); }
                catch (...) {}
                if (nbF > 0 && arbre.finale) {
                    std::string ml; std::getline(file, ml); std::stringstream ssM(ml); std::vector<std::string> vM; std::string sM;
                    while (std::getline(ssM, sM, '|')) vM.push_back(sM);
                    if (vM.size() >= 7) {
                        Equipe* eA = getEquipeParNom(vM[0]); if (eA) arbre.finale->equipeA = eA;
                        Equipe* eB = getEquipeParNom(vM[1]); if (eB) arbre.finale->equipeB = eB;
                        arbre.finale->scoreA = std::stoi(vM[2]); arbre.finale->scoreB = std::stoi(vM[3]);
                        arbre.finale->penaltiesA = std::stoi(vM[4]); arbre.finale->penaltiesB = std::stoi(vM[5]);
                        arbre.finale->estTermine = (vM[6] == "1");
                    }
                }
                arbre.actualiserAvancement();
            }
        }
    }
    file.close();
    if (!mesPoules.empty() && etatActuel == ETAT_MENU) etatActuel = ETAT_POULES;
    return true;
}

void Application::actionSupprimer(std::string nom) {
    std::string path = "saves/" + nom + ".txt";
    try { if (fs::remove(path)) scannerSauvegardes(); }
    catch (...) {}
}

void Application::actionRenommer() {
    if (fichierEnRenommage.empty()) return;
    std::string nouveauNom = boxRenommer->getTexte();
    if (nouveauNom.empty()) return;
    std::replace(nouveauNom.begin(), nouveauNom.end(), ' ', '_');
    std::string oldPath = "saves/" + fichierEnRenommage + ".txt";
    std::string newPath = "saves/" + nouveauNom + ".txt";
    try { fs::rename(oldPath, newPath); fichierEnRenommage = ""; boxRenommer->effacer(); scannerSauvegardes(); }
    catch (...) {}
}

// =========================================================
// LOGIQUE METIER
// =========================================================
void Application::validerNomTournoi() {
    std::string nom = boxNomTournoi->getTexte();
    if (nom.empty()) nom = "Tournoi_Sans_Nom";
    std::replace(nom.begin(), nom.end(), ' ', '_');
    nomTournoiActuel = nom;
    changerEtat(ETAT_CONFIG_NB);
}

void Application::traiterTexteStats(Equipe* eq, std::string texteButeurs, std::string texteCartons) {
    if (!eq || eq->nom == "?") return;
    auto estValide = [](std::string& s) -> bool {
        size_t f = s.find_first_not_of(" "); if (f == std::string::npos) return false;
        size_t l = s.find_last_not_of(" "); s = s.substr(f, (l - f + 1));
        return !(s.empty() || s == "-" || s == "." || s == "?" || s == "_");
        };
    std::stringstream ss(texteButeurs); std::string segment;
    while (std::getline(ss, segment, ',')) {
        size_t pos = segment.find(':'); std::string nom = segment; int buts = 1;
        if (pos != std::string::npos) { nom = segment.substr(0, pos); try { buts = std::stoi(segment.substr(pos + 1)); } catch (...) {} }
        if (estValide(nom)) eq->ajouterStatsJoueur(nom, buts, 0, 0);
    }
    std::stringstream ss2(texteCartons);
    while (std::getline(ss2, segment, ',')) {
        size_t pos = segment.find(':'); std::string nom = segment; int j = 0, r = 0;
        if (pos != std::string::npos) { nom = segment.substr(0, pos); char t = segment[pos + 1]; if (t == 'J' || t == 'j') j = 1; if (t == 'R' || t == 'r') r = 1; }
        else { j = 1; }
        if (estValide(nom)) eq->ajouterStatsJoueur(nom, 0, j, r);
    }
}

void Application::validerLeMatch() {
    if (!matchSelectionne) return;
    int sA = 0, sB = 0, pA = 0, pB = 0;
    try {
        if (!boxScoreA->getTexte().empty()) sA = std::stoi(boxScoreA->getTexte());
        if (!boxScoreB->getTexte().empty()) sB = std::stoi(boxScoreB->getTexte());
        if (etatPrecedent == ETAT_PHASE_FINALE) {
            if (!boxPenaltiesA->getTexte().empty()) pA = std::stoi(boxPenaltiesA->getTexte());
            if (!boxPenaltiesB->getTexte().empty()) pB = std::stoi(boxPenaltiesB->getTexte());
        }
    }
    catch (...) {}

    if (matchSelectionne->estTermine) {
        auto retirerStats = [&](Equipe* eq, std::string bStr, std::string cStr) {
            if (!eq || eq->nom == "?") return;
            std::stringstream ss(bStr); std::string seg;
            while (std::getline(ss, seg, ',')) {
                size_t p = seg.find(':'); std::string n = seg; int b = 1;
                if (p != std::string::npos) { n = seg.substr(0, p); try { b = std::stoi(seg.substr(p + 1)); } catch (...) {} }
                eq->ajouterStatsJoueur(n, -b, 0, 0);
            }
            std::stringstream ss2(cStr);
            while (std::getline(ss2, seg, ',')) {
                size_t p = seg.find(':'); std::string n = seg; int j = 0, r = 0;
                if (p != std::string::npos) { n = seg.substr(0, p); char t = seg[p + 1]; if (t == 'J' || t == 'j')j = 1; if (t == 'R' || t == 'r')r = 1; }
                else j = 1;
                eq->ajouterStatsJoueur(n, 0, -j, -r);
            }
            };
        retirerStats(matchSelectionne->equipeA, matchSelectionne->buteursA, matchSelectionne->cartonsA);
        retirerStats(matchSelectionne->equipeB, matchSelectionne->buteursB, matchSelectionne->cartonsB);
    }

    matchSelectionne->validerScore(sA, sB, pA, pB, boxButeursA->getTexte(), boxCartonsA->getTexte(), boxButeursB->getTexte(), boxCartonsB->getTexte());
    traiterTexteStats(matchSelectionne->equipeA, boxButeursA->getTexte(), boxCartonsA->getTexte());
    traiterTexteStats(matchSelectionne->equipeB, boxButeursB->getTexte(), boxCartonsB->getTexte());

    if (etatPrecedent == ETAT_PHASE_FINALE) {
        arbre.actualiserAvancement();
        if (matchSelectionne == arbre.finale && arbre.finale->estTermine) ajouterVainqueurAuPalmares();
    }

    sauvegarderTournoi();
    matchSelectionne = nullptr;
    changerEtat(etatPrecedent);
}

void Application::validerEquipe() {
    std::string nom = boxNom->getTexte(); std::string img = boxImage->getTexte();
    if (nom.empty()) nom = "Equipe " + std::to_string(indexEdition + 1); if (img.empty()) img = "defaut.png";
    std::string code = nom.substr(0, 3); for (auto& c : code) c = toupper(c);
    Equipe* e = new Equipe(nom, code, "assets/" + img, 80); e->chargerImage();
    toutesLesEquipes.push_back(e); indexEdition++;
    boxNom->effacer(); boxManager->effacer(); boxImage->effacer();
    sauvegarderTournoi();
    if (indexEdition >= nombreEquipesVoulu) {
        if (nombreEquipesVoulu == 4) { arbre.genererDirect(toutesLesEquipes); changerEtat(ETAT_PHASE_FINALE); }
        else { lancerTirageAuSort(); changerEtat(ETAT_POULES); }
        sauvegarderTournoi();
    }
}

void Application::lancerTirageAuSort() {
    mesPoules.clear(); std::random_device rd; std::mt19937 g(rd());
    std::shuffle(toutesLesEquipes.begin(), toutesLesEquipes.end(), g);
    std::vector<std::string> l = { "A","B","C","D","E","F","G","H" };
    int nbG = nombreEquipesVoulu / 4; int curs = 0;
    for (int i = 0; i < nbG; i++) {
        Poule p("GROUPE " + l[i]);
        for (int k = 0; k < 4; k++) if (curs < toutesLesEquipes.size()) p.equipes.push_back(toutesLesEquipes[curs++]);
        p.genererMatchs(); mesPoules.push_back(p);
    }
}

// =========================================================
// EVENTS & CLAVIER
// =========================================================
void Application::traiterEvenements() {
    sf::Event e;
    while (fenetre.pollEvent(e)) {
        if (e.type == sf::Event::Closed) fenetre.close();

        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::Escape) {
                if (etatActuel == ETAT_MENU) fenetre.close();
                else if (etatActuel == ETAT_AIDE) changerEtat(ETAT_MENU);
                else if (etatActuel == ETAT_SAISIE_SCORE) { matchSelectionne = nullptr; changerEtat(etatPrecedent); }
                else if (etatActuel == ETAT_CHARGER_TOURNOI && !fichierEnRenommage.empty()) { fichierEnRenommage = ""; boxRenommer->effacer(); }
                else changerEtat(ETAT_MENU);
            }
            if (e.key.code == sf::Keyboard::Enter) {
                if (etatActuel == ETAT_NOM_TOURNOI) validerNomTournoi();
                else if (etatActuel == ETAT_EDITION) validerEquipe();
                else if (etatActuel == ETAT_SAISIE_SCORE) validerLeMatch();
                else if (etatActuel == ETAT_CHARGER_TOURNOI && !fichierEnRenommage.empty()) actionRenommer();
                else if (etatActuel == ETAT_MENU) { boxNomTournoi->effacer(); changerEtat(ETAT_NOM_TOURNOI); }
            }
        }

        if (e.type == sf::Event::TextEntered) {
            if (etatActuel == ETAT_NOM_TOURNOI) { boxNomTournoi->gererEntree(e); }
            else if (etatActuel == ETAT_EDITION) { boxNom->gererEntree(e); boxManager->gererEntree(e); boxImage->gererEntree(e); }
            else if (etatActuel == ETAT_CHARGER_TOURNOI && !fichierEnRenommage.empty()) { boxRenommer->gererEntree(e); }
            else if (etatActuel == ETAT_SAISIE_SCORE) {
                boxScoreA->gererEntree(e); boxScoreB->gererEntree(e);
                if (etatPrecedent == ETAT_PHASE_FINALE) { boxPenaltiesA->gererEntree(e); boxPenaltiesB->gererEntree(e); }
                boxButeursA->gererEntree(e); boxCartonsA->gererEntree(e); boxButeursB->gererEntree(e); boxCartonsB->gererEntree(e);
            }
        }

        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            int mx = e.mouseButton.x; int my = e.mouseButton.y;

            if (etatActuel == ETAT_MENU) {
                if (estSousLaSouris(390, 320, 500, 85, mx, my)) { boxNomTournoi->effacer(); changerEtat(ETAT_NOM_TOURNOI); }
                if (estSousLaSouris(390, 420, 500, 85, mx, my)) { scannerSauvegardes(); changerEtat(ETAT_CHARGER_TOURNOI); }
                if (estSousLaSouris(390, 520, 500, 85, mx, my)) { changerEtat(ETAT_CHAMPIONS); }
                if (estSousLaSouris(390, 620, 500, 85, mx, my)) { changerEtat(ETAT_AIDE); }
            }
            else if (etatActuel == ETAT_AIDE) {
                if (estSousLaSouris(50, 50, 100, 40, mx, my)) changerEtat(ETAT_MENU);
            }
            else if (etatActuel == ETAT_CHAMPIONS) {
                if (estSousLaSouris(50, 50, 100, 40, mx, my)) changerEtat(ETAT_MENU);
            }
            else if (etatActuel == ETAT_NOM_TOURNOI) {
                boxNomTournoi->setSelectionne(estSousLaSouris(440, 300, 400, 50, mx, my));
                if (estSousLaSouris(540, 400, 200, 50, mx, my)) validerNomTournoi();
            }
            else if (etatActuel == ETAT_CHARGER_TOURNOI) {
                float y = 200; bool action = false; std::vector<std::string> copie = listeSauvegardes;
                for (const auto& nom : copie) {
                    if (nom == fichierEnRenommage) {
                        boxRenommer->setSelectionne(estSousLaSouris(440, y, 300, 50, mx, my));
                        if (estSousLaSouris(750, y, 50, 50, mx, my)) { actionRenommer(); action = true; }
                        if (estSousLaSouris(810, y, 50, 50, mx, my)) { fichierEnRenommage = ""; boxRenommer->effacer(); action = true; }
                    }
                    else {
                        if (estSousLaSouris(440, y, 300, 50, mx, my) && fichierEnRenommage.empty()) { chargerTournoi(nom); action = true; }
                        if (estSousLaSouris(750, y, 50, 50, mx, my) && fichierEnRenommage.empty()) { fichierEnRenommage = nom; boxRenommer->chaineStockee = nom; boxRenommer->setSelectionne(true); action = true; }
                        if (estSousLaSouris(810, y, 50, 50, mx, my) && fichierEnRenommage.empty()) { actionSupprimer(nom); action = true; }
                    }
                    if (action) break; y += 70;
                }
                if (!action && estSousLaSouris(50, 50, 100, 40, mx, my)) { fichierEnRenommage = ""; changerEtat(ETAT_MENU); }
            }
            else if (etatActuel == ETAT_CONFIG_NB) {
                std::vector<int> choix = { 4, 8, 16, 24, 32 }; float cardW = 160.0f; float cardH = 220.0f; float gap = 40.0f; float startX = (1280.0f - (choix.size() * cardW + (choix.size() - 1) * gap)) / 2.0f;
                for (int i = 0; i < choix.size(); i++) {
                    float x = startX + i * (cardW + gap);
                    if (estSousLaSouris(x, 280, cardW, cardH, mx, my)) { nombreEquipesVoulu = choix[i]; toutesLesEquipes.clear(); indexEdition = 0; changerEtat(ETAT_EDITION); }
                }
            }
            else if (etatActuel == ETAT_EDITION) {
                boxNom->setSelectionne(estSousLaSouris(440, 220, 400, 40, mx, my)); boxManager->setSelectionne(estSousLaSouris(440, 320, 400, 40, mx, my)); boxImage->setSelectionne(estSousLaSouris(440, 420, 400, 40, mx, my));
                if (estSousLaSouris(540, 530, 200, 50, mx, my)) validerEquipe();
            }
            else if (etatActuel == ETAT_POULES) {
                if (montrerClassement3emes) { montrerClassement3emes = false; }
                else {
                    if (estSousLaSouris(1210, 350, 60, 60, mx, my)) pagePoules++;
                    if (estSousLaSouris(10, 350, 60, 60, mx, my) && pagePoules > 0) pagePoules--;
                    if (estSousLaSouris(490, 660, 300, 50, mx, my)) changerEtat(ETAT_STATISTIQUES);
                    if (estSousLaSouris(1280 - 260 - 30, 20, 260, 55, mx, my)) {
                        if (!arbre.estGenere) arbre.genererDepuisPoules(mesPoules);
                        changerEtat(ETAT_PHASE_FINALE);
                    }
                    if (nombreEquipesVoulu == 24 && estSousLaSouris(800, 660, 250, 50, mx, my)) { montrerClassement3emes = true; }
                }
            }
            else if (etatActuel == ETAT_PHASE_FINALE) {
                if (estSousLaSouris(30, 30, 100, 40, mx, my)) changerEtat(ETAT_POULES);
                if (estSousLaSouris(490, 660, 300, 50, mx, my)) changerEtat(ETAT_STATISTIQUES);
                if (matchSelectionne && sf::Mouse::isButtonPressed(sf::Mouse::Left)) {
                    if (matchSelectionne->equipeA->nom != "?" && matchSelectionne->equipeB->nom != "?") {
                        boxScoreA->chaineStockee = std::to_string(matchSelectionne->scoreA); boxScoreB->chaineStockee = std::to_string(matchSelectionne->scoreB);
                        boxPenaltiesA->chaineStockee = (matchSelectionne->penaltiesA > 0 ? std::to_string(matchSelectionne->penaltiesA) : "");
                        boxPenaltiesB->chaineStockee = (matchSelectionne->penaltiesB > 0 ? std::to_string(matchSelectionne->penaltiesB) : "");
                        boxButeursA->chaineStockee = matchSelectionne->buteursA; boxCartonsA->chaineStockee = matchSelectionne->cartonsA;
                        boxButeursB->chaineStockee = matchSelectionne->buteursB; boxCartonsB->chaineStockee = matchSelectionne->cartonsB;
                        changerEtat(ETAT_SAISIE_SCORE);
                    }
                }
            }
            else if (etatActuel == ETAT_SAISIE_SCORE) {
                boxScoreA->setSelectionne(estSousLaSouris(450, 200, 80, 60, mx, my)); boxScoreB->setSelectionne(estSousLaSouris(750, 200, 80, 60, mx, my));
                if (etatPrecedent == ETAT_PHASE_FINALE) { boxPenaltiesA->setSelectionne(estSousLaSouris(350, 200, 80, 60, mx, my)); boxPenaltiesB->setSelectionne(estSousLaSouris(850, 200, 80, 60, mx, my)); }
                boxButeursA->setSelectionne(estSousLaSouris(200, 320, 400, 40, mx, my)); boxCartonsA->setSelectionne(estSousLaSouris(200, 420, 400, 40, mx, my));
                boxButeursB->setSelectionne(estSousLaSouris(680, 320, 400, 40, mx, my)); boxCartonsB->setSelectionne(estSousLaSouris(680, 420, 400, 40, mx, my));
                if (estSousLaSouris(540, 600, 200, 50, mx, my)) validerLeMatch();
                if (estSousLaSouris(50, 50, 100, 40, mx, my)) { matchSelectionne = nullptr; changerEtat(etatPrecedent); }
            }
            else if (etatActuel == ETAT_STATISTIQUES) { if (estSousLaSouris(30, 30, 120, 50, mx, my)) changerEtat(etatPrecedent); }
        }
    }
}

// =========================================================
// AFFICHAGE & DESSIN
// =========================================================

bool Application::estSousLaSouris(float x, float y, float w, float h, int mx, int my) {
    sf::FloatRect zone(x, y, w, h);
    return zone.contains(static_cast<float>(mx), static_cast<float>(my));
}

bool Application::dessinerBoutonModerne(float x, float y, float w, float h, std::string texte, sf::Color couleurBase) {
    sf::Vector2i mPos = sf::Mouse::getPosition(fenetre);
    bool hover = estSousLaSouris(x, y, w, h, mPos.x, mPos.y);
    bool clique = (hover && sf::Mouse::isButtonPressed(sf::Mouse::Left));
    float offsetY = clique ? 2.0f : 0.0f;

    if (!clique) { sf::RectangleShape s(sf::Vector2f(w, h)); s.setPosition(x + 4, y + 4); s.setFillColor(sf::Color(0, 0, 0, 80)); fenetre.draw(s); }

    sf::RectangleShape btn(sf::Vector2f(w, h)); btn.setPosition(x, y + offsetY);
    sf::Color fill = couleurBase; sf::Color outline = sf::Color::Transparent;

    if (hover) {
        fill = sf::Color(std::min(255, couleurBase.r + 30), std::min(255, couleurBase.g + 30), std::min(255, couleurBase.b + 30));
        outline = (couleurBase == COL_GOLD) ? sf::Color::White : COL_ACCENT;
        if (couleurBase == COL_ACCENT) outline = sf::Color::White;
        btn.setOutlineThickness(2);
    }
    if (clique) fill = sf::Color(std::max(0, couleurBase.r - 40), std::max(0, couleurBase.g - 40), std::max(0, couleurBase.b - 40));

    btn.setFillColor(fill); btn.setOutlineColor(outline); fenetre.draw(btn);

    sf::Text t; t.setFont(police); t.setString(texte); t.setCharacterSize(22); t.setStyle(sf::Text::Bold);
    t.setFillColor((couleurBase == COL_GOLD || couleurBase == sf::Color::White) ? sf::Color::Black : sf::Color::White);
    sf::FloatRect r = t.getLocalBounds(); t.setOrigin(r.left + r.width / 2.0f, r.top + r.height / 2.0f);
    t.setPosition(x + w / 2.0f, y + h / 2.0f + offsetY); fenetre.draw(t);

    return clique;
}

void Application::dessinerFondPro(sf::RenderWindow& win) {
    sf::VertexArray background(sf::Quads, 4);
    sf::Color centreColor(20, 30, 45); sf::Color bordColor(5, 5, 10);
    background[0].position = sf::Vector2f(0, 0); background[0].color = bordColor;
    background[1].position = sf::Vector2f(1280, 0); background[1].color = bordColor;
    background[2].position = sf::Vector2f(1280, 720); background[2].color = bordColor;
    background[3].position = sf::Vector2f(0, 720); background[3].color = bordColor;
    sf::CircleShape glow(500); glow.setOrigin(500, 500); glow.setPosition(640, 360);
    glow.setFillColor(sf::Color(30, 40, 60, 150)); win.draw(background); win.draw(glow);
}

void Application::dessiner() {
    if (spriteFond.getTexture()) { fenetre.clear(sf::Color::Black); fenetre.draw(spriteFond); }
    else { dessinerFondPro(fenetre); }

    if (etatActuel == ETAT_MENU) dessinerMenu();
    else if (etatActuel == ETAT_AIDE) dessinerAide();
    else if (etatActuel == ETAT_CHAMPIONS) dessinerChampions();
    else if (etatActuel == ETAT_NOM_TOURNOI) dessinerSaisieNomTournoi();
    else if (etatActuel == ETAT_CHARGER_TOURNOI) dessinerChargerTournoi();
    else if (etatActuel == ETAT_CONFIG_NB) dessinerConfigNb();
    else if (etatActuel == ETAT_EDITION) dessinerEdition();
    else if (etatActuel == ETAT_POULES) { dessinerPoules(); if (montrerClassement3emes) dessinerOverlay3emes(); }
    else if (etatActuel == ETAT_PHASE_FINALE) dessinerPhaseFinale();
    else if (etatActuel == ETAT_SAISIE_SCORE) dessinerSaisieScore();
    else if (etatActuel == ETAT_STATISTIQUES) dessinerStatistiques();
    fenetre.display();
}

void Application::dessinerMenu() {
    // 1. PROJECTEUR LUMINEUX
    sf::VertexArray spotlight(sf::TrianglesFan, 40);
    float centerX = 60 + (spriteLogo.getGlobalBounds().width / 2);
    float centerY = 40 + (spriteLogo.getGlobalBounds().height / 2);
    float radius = 150.0f;
    spotlight[0].position = sf::Vector2f(centerX, centerY);
    spotlight[0].color = sf::Color(255, 255, 255, 80);
    for (int i = 1; i < 40; ++i) {
        float angle = (i - 1) * (2 * 3.14159f) / (40 - 2);
        spotlight[i].position = sf::Vector2f(centerX + std::cos(angle) * radius, centerY + std::sin(angle) * radius);
        spotlight[i].color = sf::Color(255, 255, 255, 0);
    }
    spotlight[39] = spotlight[1];
    fenetre.draw(spotlight, sf::BlendAdd);

    // 2. LOGO
    if (textureLogo.getSize().x > 0) {
        fenetre.draw(spriteLogo);
    }

    // 3. DESIGN PRO DU TITRE ET SOUS-TITRE
    float tX = 1280 / 2.0f; float tY = 130;

    // A. Titre Principal
    sf::Text tMain; tMain.setFont(police); tMain.setString("FootCup UIT");
    tMain.setCharacterSize(90); // Taille légèrement réduite pour l'élégance
    tMain.setStyle(sf::Text::Bold); tMain.setFillColor(COL_GOLD);

    // Ombre nette (Hard Shadow)
    sf::Text tShadow = tMain;
    tShadow.setFillColor(sf::Color::Black);
    sf::FloatRect rM = tMain.getLocalBounds();
    tMain.setOrigin(rM.left + rM.width / 2.0f, rM.top + rM.height / 2.0f);
    tShadow.setOrigin(rM.left + rM.width / 2.0f, rM.top + rM.height / 2.0f);

    tMain.setPosition(tX, tY);
    tShadow.setPosition(tX + 4, tY + 4);

    fenetre.draw(tShadow);
    fenetre.draw(tMain);

    // B. Ligne de séparation élégante
    sf::RectangleShape line(sf::Vector2f(400, 2));
    line.setFillColor(COL_ACCENT);
    line.setOrigin(200, 0);
    line.setPosition(tX, tY + 60);
    fenetre.draw(line);

    // C. Sous-titre "MANAGER EDITION" (Letter Spacing artificiel)
    // SFML n'a pas de letter-spacing natif simple, on utilise une astuce visuelle
    sf::Text tSub; tSub.setFont(police); tSub.setString("MANAGER EDITION 2026");
    tSub.setCharacterSize(22); tSub.setFillColor(sf::Color(200, 200, 200));
    tSub.setStyle(sf::Text::Bold);

    // On espace les lettres manuellement pour le style "Cinéma"
    std::string s = "M A N A G E R   E D I T I O N   2 0 2 6";
    tSub.setString(s);

    sf::FloatRect rS = tSub.getLocalBounds();
    tSub.setOrigin(rS.left + rS.width / 2.0f, 0);
    tSub.setPosition(tX, tY + 75);
    fenetre.draw(tSub);

    // 4. BOUTONS CENTRES
    float btnX = 390; float btnW = 500; float btnH = 85;
    dessinerBoutonModerne(btnX, 320, btnW, btnH, "NOUVEAU TOURNOI", COL_ACCENT);
    dessinerBoutonModerne(btnX, 420, btnW, btnH, "CHARGER TOURNOI", sf::Color(100, 60, 200));
    dessinerBoutonModerne(btnX, 520, btnW, btnH, "SALLE DES CHAMPIONS", COL_GOLD);
    dessinerBoutonModerne(btnX, 620, btnW, btnH, "AIDE & COMMANDES", sf::Color(50, 150, 50));
}

void Application::dessinerAide() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(sf::Color(10, 10, 20, 240)); fenetre.draw(overlay);
    sf::Text t; t.setFont(police); t.setString("GUIDE D'UTILISATION - FootCup UIT");
    t.setCharacterSize(35); t.setStyle(sf::Text::Bold); t.setFillColor(COL_GOLD);
    sf::FloatRect r = t.getLocalBounds(); t.setOrigin(r.width / 2, 0); t.setPosition(640, 30); fenetre.draw(t);
    dessinerBoutonModerne(50, 30, 100, 40, "Retour", sf::Color(200, 50, 50));

    float y = 100; float xLeft = 100; float xRight = 680;
    auto dessinerSection = [&](std::string titre, std::string contenu, float x, float& curY) {
        sf::Text titleText; titleText.setFont(police); titleText.setString(titre);
        titleText.setCharacterSize(22); titleText.setStyle(sf::Text::Bold); titleText.setFillColor(COL_ACCENT);
        titleText.setPosition(x, curY); fenetre.draw(titleText); curY += 30;
        sf::Text contentText; contentText.setFont(police); contentText.setString(contenu);
        contentText.setCharacterSize(18); contentText.setFillColor(sf::Color::White);
        contentText.setPosition(x, curY); fenetre.draw(contentText); curY += contentText.getLocalBounds().height + 40;
        };

    float yLeft = y;
    dessinerSection("1. CREATION D'UN TOURNOI", "- Cliquez sur 'NOUVEAU TOURNOI'.\n- Donnez un nom a votre competition.\n- Choisissez le nombre d'equipes (4, 8, 16, 24, 32).\n- Configurez chaque equipe : Nom du club, Manager,\n  et le nom du fichier logo (ex: 'barca.png')\n  qui doit etre dans le dossier 'assets/'.", xLeft, yLeft);
    dessinerSection("2. PHASE DE POULES", "- Le tirage au sort est automatique.\n- Naviguez entre les groupes avec les fleches < et >.\n- CLIQUEZ sur un match pour entrer le score.\n- Le classement se met a jour automatiquement.\n- Utilisez le bouton 'VOIR STATISTIQUES' pour les buteurs.\n- Une fois tous les matchs joues, accedez a la PHASE FINALE.", xLeft, yLeft);
    dessinerSection("3. FORMAT EURO (24 equipes)", "- Specifique au format 24 equipes.\n- Un bouton 'CLASSEMENT 3EMES' apparait.\n- Il montre les meilleurs 3emes qualifies.", xLeft, yLeft);

    float yRight = y;
    dessinerSection("4. PHASE FINALE (Arbre)", "- L'arbre eliminatoire est genere automatiquement.\n- CLIQUEZ sur un match non joue pour entrer le score.\n- En cas d'egalite, les cases T.A.B (Tirs au But)\n  apparaissent dans la feuille de match.\n- Le vainqueur de la finale est ajoute a la \n  'SALLE DES CHAMPIONS'.", xRight, yRight);
    dessinerSection("5. FEUILLE DE MATCH & STATS", "- Entrez le score dans les cases principales.\n- Format Buteurs : 'Nom:Buts, Nom2:Buts' (ex: Messi:2, Ney:1)\n- Format Cartons : 'Nom:J' (Jaune) ou 'Nom:R' (Rouge)\n  (ex: Ramos:J, Pepe:R)\n- Cliquez sur 'ENREGISTRER' pour valider.", xRight, yRight);
    dessinerSection("6. COMMANDES & RACCOURCIS", "- Souris : Navigation principale et selection.\n- Clavier : Saisie de texte et scores.\n- Touche ENTREE : Valider une saisie.\n- Touche ECHAP : Retour rapide au menu precedent.", xRight, yRight);
}

void Application::dessinerChampions() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(sf::Color(10, 10, 20, 230)); fenetre.draw(overlay);
    sf::Text t; t.setFont(police); t.setString("SALLE DES TROPHEES"); t.setCharacterSize(45); t.setStyle(sf::Text::Bold); t.setFillColor(COL_GOLD);
    sf::FloatRect r = t.getLocalBounds(); t.setOrigin(r.width / 2, 0); t.setPosition(640, 50); fenetre.draw(t);
    dessinerBoutonModerne(50, 50, 100, 40, "Retour", sf::Color(200, 50, 50));

    float y = 150; float x1 = 200; float x2 = 500; float x3 = 800; float x4 = 1000;
    sf::Text th; th.setFont(police); th.setCharacterSize(18); th.setFillColor(sf::Color(150, 150, 150));
    th.setString("TOURNOI"); th.setPosition(x1, y); fenetre.draw(th);
    th.setString("VAINQUEUR"); th.setPosition(x2, y); fenetre.draw(th);
    th.setString("MEILLEUR BUTEUR"); th.setPosition(x3, y); fenetre.draw(th);
    th.setString("BUTS"); th.setPosition(x4, y); fenetre.draw(th);
    y += 40;

    for (const auto& h : historiqueGlobal) {
        sf::RectangleShape line(sf::Vector2f(900, 1)); line.setPosition(190, y - 10); line.setFillColor(sf::Color(50, 50, 60)); fenetre.draw(line);
        sf::Text tl; tl.setFont(police); tl.setCharacterSize(20);
        tl.setFillColor(sf::Color::White); tl.setString(h.nomTournoi); tl.setPosition(x1, y); fenetre.draw(tl);
        tl.setFillColor(COL_GOLD); tl.setString(h.vainqueur); tl.setPosition(x2, y); fenetre.draw(tl);
        tl.setFillColor(sf::Color::White); tl.setString(h.meilleurButeur); tl.setPosition(x3, y); fenetre.draw(tl);
        tl.setFillColor(COL_ACCENT); tl.setString(std::to_string(h.nbButs)); tl.setPosition(x4, y); fenetre.draw(tl);
        y += 50;
    }
}

void Application::dessinerSaisieNomTournoi() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(sf::Color(10, 15, 25, 200)); fenetre.draw(overlay);
    sf::Text t; t.setFont(police); t.setString("NOMMEZ VOTRE TOURNOI"); t.setCharacterSize(40); t.setStyle(sf::Text::Bold); t.setFillColor(sf::Color::White);
    sf::FloatRect r = t.getLocalBounds(); t.setOrigin(r.width / 2, 0); t.setPosition(640, 200); fenetre.draw(t);
    boxNomTournoi->dessiner(fenetre);
    dessinerBoutonModerne(540, 400, 200, 50, "VALIDER", COL_GOLD);
}

void Application::dessinerChargerTournoi() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(sf::Color(10, 10, 20, 230)); fenetre.draw(overlay);
    sf::Text t; t.setFont(police); t.setString("GESTION DES SAUVEGARDES"); t.setCharacterSize(40); t.setStyle(sf::Text::Bold); t.setFillColor(COL_GOLD);
    sf::FloatRect r = t.getLocalBounds(); t.setOrigin(r.width / 2, 0); t.setPosition(640, 80); fenetre.draw(t);
    dessinerBoutonModerne(50, 50, 100, 40, "Retour", sf::Color(200, 50, 50));

    float y = 200;
    if (listeSauvegardes.empty()) {
        sf::Text tv; tv.setFont(police); tv.setString("Aucune sauvegarde trouvee."); tv.setCharacterSize(24); tv.setFillColor(sf::Color::White);
        tv.setPosition(500, 300); fenetre.draw(tv);
    }
    else {
        for (const auto& nom : listeSauvegardes) {
            if (nom == fichierEnRenommage) {
                boxRenommer->setPosition(440, y); boxRenommer->dessiner(fenetre);
                dessinerBoutonModerne(750, y, 50, 50, "OK", sf::Color(40, 160, 60));
                dessinerBoutonModerne(810, y, 50, 50, "X", sf::Color(100, 100, 100));
            }
            else {
                dessinerBoutonModerne(440, y, 300, 50, nom, COL_PANEL);
                dessinerBoutonModerne(750, y, 50, 50, "Ed.", sf::Color(255, 140, 0));
                dessinerBoutonModerne(810, y, 50, 50, "Sup", sf::Color(180, 20, 20));
            }
            y += 70;
        }
    }
}

void Application::dessinerConfigNb() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(sf::Color(10, 15, 25, 200)); fenetre.draw(overlay);
    sf::Text t; t.setFont(police); t.setString("CHOISIR LE FORMAT DU TOURNOI"); t.setCharacterSize(42); t.setStyle(sf::Text::Bold); t.setFillColor(sf::Color(255, 255, 255));
    sf::FloatRect r = t.getLocalBounds(); t.setOrigin(r.width / 2, 0); t.setPosition(640, 100); fenetre.draw(t);
    sf::RectangleShape line(sf::Vector2f(200, 4)); line.setFillColor(COL_GOLD); line.setOrigin(100, 0); line.setPosition(640, 160); fenetre.draw(line);
    std::vector<int> formats = { 4, 8, 16, 24, 32 };
    float cardW = 160.0f; float cardH = 220.0f; float gap = 40.0f; float startX = (1280.0f - (formats.size() * cardW + (formats.size() - 1) * gap)) / 2.0f;
    sf::Vector2i mouse = sf::Mouse::getPosition(fenetre);
    for (int i = 0; i < formats.size(); i++) {
        float x = startX + i * (cardW + gap); float y = 280.0f; int nb = formats[i];
        bool hover = estSousLaSouris(x, y, cardW, cardH, mouse.x, mouse.y);
        sf::RectangleShape card(sf::Vector2f(cardW, cardH)); card.setPosition(x, y);
        if (hover) { card.setFillColor(sf::Color(40, 50, 70)); card.setOutlineColor(COL_ACCENT); card.setOutlineThickness(2); }
        else { card.setFillColor(sf::Color(30, 35, 45, 230)); card.setOutlineColor(sf::Color(60, 65, 75)); card.setOutlineThickness(1); }
        fenetre.draw(card);
        sf::Text tNb; tNb.setFont(police); tNb.setString(std::to_string(nb)); tNb.setCharacterSize(60); tNb.setStyle(sf::Text::Bold); tNb.setFillColor(hover ? COL_ACCENT : sf::Color::White);
        sf::FloatRect rNb = tNb.getLocalBounds(); tNb.setOrigin(rNb.width / 2, rNb.height / 2); tNb.setPosition(x + cardW / 2, y + cardH / 2 - 20); fenetre.draw(tNb);
        sf::Text tLbl; tLbl.setFont(police); tLbl.setString("EQUIPES"); tLbl.setCharacterSize(16); tLbl.setFillColor(sf::Color(150, 160, 170));
        sf::FloatRect rLbl = tLbl.getLocalBounds(); tLbl.setOrigin(rLbl.width / 2, 0); tLbl.setPosition(x + cardW / 2, y + cardH - 40); fenetre.draw(tLbl);
        if (nb == 24) { sf::Text tTag; tTag.setFont(police); tTag.setString("(Format Euro)"); tTag.setCharacterSize(12); tTag.setFillColor(COL_GOLD); sf::FloatRect rTag = tTag.getLocalBounds(); tTag.setOrigin(rTag.width / 2, 0); tTag.setPosition(x + cardW / 2, y + 20); fenetre.draw(tTag); }
    }
}

void Application::dessinerEdition() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(sf::Color(10, 15, 25, 200)); fenetre.draw(overlay);
    float panelX = 340.0f; float panelY = 100.0f; float panelW = 600.0f; float panelH = 500.0f;
    sf::RectangleShape panel(sf::Vector2f(panelW, panelH)); panel.setPosition(panelX, panelY);
    panel.setFillColor(sf::Color(30, 35, 45, 240)); panel.setOutlineThickness(2); panel.setOutlineColor(COL_ACCENT); fenetre.draw(panel);
    sf::Text tTitle; tTitle.setFont(police); tTitle.setString("CONFIGURATION DE L'EQUIPE"); tTitle.setCharacterSize(24); tTitle.setStyle(sf::Text::Bold); tTitle.setFillColor(sf::Color::White);
    tTitle.setPosition(panelX + 40, panelY + 30); fenetre.draw(tTitle);
    sf::Text tCount; tCount.setFont(police); tCount.setString(std::to_string(indexEdition + 1) + " / " + std::to_string(nombreEquipesVoulu)); tCount.setCharacterSize(30); tCount.setStyle(sf::Text::Bold); tCount.setFillColor(COL_GOLD);
    sf::FloatRect rCount = tCount.getLocalBounds(); tCount.setOrigin(rCount.width, 0); tCount.setPosition(panelX + panelW - 40, panelY + 25); fenetre.draw(tCount);
    sf::RectangleShape line(sf::Vector2f(panelW - 80, 2)); line.setPosition(panelX + 40, panelY + 70); line.setFillColor(sf::Color(60, 70, 80)); fenetre.draw(line);
    sf::Text tLabel; tLabel.setFont(police); tLabel.setCharacterSize(14); tLabel.setFillColor(COL_ACCENT); tLabel.setStyle(sf::Text::Bold);
    tLabel.setString("NOM DU CLUB"); tLabel.setPosition(440, 195); fenetre.draw(tLabel);
    tLabel.setString("NOM DU MANAGER"); tLabel.setPosition(440, 295); fenetre.draw(tLabel);
    tLabel.setString("FICHIER LOGO (ex: logo.png)"); tLabel.setPosition(440, 395); fenetre.draw(tLabel);
    boxNom->dessiner(fenetre); boxManager->dessiner(fenetre); boxImage->dessiner(fenetre);

    std::string txtBtn = (indexEdition + 1 == nombreEquipesVoulu) ? "TERMINER" : "SUIVANT >";
    dessinerBoutonModerne(540, 530, 200, 50, txtBtn, COL_GOLD);
}

void Application::dessinerPoules() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(sf::Color(20, 20, 30, 200)); fenetre.draw(overlay);
    sf::Text t; t.setFont(police); t.setString("PHASE DE GROUPES"); t.setPosition(50, 20); t.setCharacterSize(40); t.setStyle(sf::Text::Bold); t.setFillColor(COL_TEXT_MAIN); fenetre.draw(t);
    sf::RectangleShape line(sf::Vector2f(100, 4)); line.setPosition(50, 75); line.setFillColor(COL_ACCENT); fenetre.draw(line);
    int debut = pagePoules * 2; float x = 80;
    for (int i = debut; i < debut + 2; i++) { if (i < mesPoules.size()) { dessinerTableauPoule(mesPoules[i], x, 100); x += 600; } }
    if (pagePoules > 0) { sf::RectangleShape btnP(sf::Vector2f(60, 60)); btnP.setPosition(10, 350); btnP.setFillColor(COL_PANEL); btnP.setOutlineThickness(1); btnP.setOutlineColor(COL_BORDER); fenetre.draw(btnP); sf::Text tp; tp.setFont(police); tp.setString("<"); tp.setPosition(25, 355); tp.setFillColor(COL_TEXT_SEC); fenetre.draw(tp); }
    if ((pagePoules + 1) * 2 < mesPoules.size()) { sf::RectangleShape btnN(sf::Vector2f(60, 60)); btnN.setPosition(1210, 350); btnN.setFillColor(COL_PANEL); btnN.setOutlineThickness(1); btnN.setOutlineColor(COL_BORDER); fenetre.draw(btnN); sf::Text tn; tn.setFont(police); tn.setString(">"); tn.setPosition(1230, 355); tn.setFillColor(COL_TEXT_SEC); fenetre.draw(tn); }

    dessinerBoutonModerne(490, 660, 300, 50, "VOIR STATISTIQUES", COL_PANEL);

    float bw = 260.0f; float bh = 55.0f; float bx = 1280.0f - bw - 30.0f; float by = 20.0f;
    sf::Vector2i m = sf::Mouse::getPosition(fenetre); bool hoverF = estSousLaSouris(bx, by, bw, bh, m.x, m.y);
    sf::RectangleShape shadowF(sf::Vector2f(bw, bh)); shadowF.setPosition(bx + 4, by + 4); shadowF.setFillColor(sf::Color(0, 0, 0, 90)); fenetre.draw(shadowF);
    sf::RectangleShape btnF(sf::Vector2f(bw, bh)); btnF.setPosition(bx, by);
    if (hoverF) { btnF.setFillColor(sf::Color(30, 90, 180)); btnF.setOutlineThickness(3); btnF.setOutlineColor(COL_GOLD); }
    else { btnF.setFillColor(sf::Color(10, 40, 80)); btnF.setOutlineThickness(2); btnF.setOutlineColor(sf::Color(60, 100, 140)); }
    fenetre.draw(btnF);
    sf::Text tf; tf.setFont(police); tf.setString("PHASE FINALE >"); tf.setCharacterSize(22); tf.setStyle(sf::Text::Bold);
    tf.setFillColor(hoverF ? COL_GOLD : sf::Color::White);
    sf::FloatRect rf = tf.getLocalBounds(); tf.setOrigin(rf.left + rf.width / 2.0f, rf.top + rf.height / 2.0f); tf.setPosition(bx + bw / 2.0f, by + bh / 2.0f);
    fenetre.draw(tf);

    if (nombreEquipesVoulu == 24) dessinerBoutonModerne(800, 660, 250, 50, "CLASSEMENT 3EMES", COL_GOLD);
}

void Application::dessinerOverlay3emes() {
    sf::RectangleShape fond(sf::Vector2f(1280, 720)); fond.setFillColor(sf::Color(0, 0, 0, 220)); fenetre.draw(fond);
    sf::RectangleShape panel(sf::Vector2f(600, 500)); panel.setPosition(340, 110); panel.setFillColor(COL_PANEL); panel.setOutlineThickness(2); panel.setOutlineColor(COL_GOLD); fenetre.draw(panel);
    sf::Text t; t.setFont(police); t.setString("CLASSEMENT DES 3EMES"); t.setPosition(480, 130); t.setCharacterSize(28); t.setStyle(sf::Text::Bold); t.setFillColor(COL_GOLD); fenetre.draw(t);
    std::vector<Equipe*> troisiemes;
    for (auto& p : mesPoules) { std::vector<Equipe*> c = p.equipes; std::sort(c.begin(), c.end(), [](Equipe* a, Equipe* b) { if (a->points != b->points) return a->points > b->points; return a->diffButs > b->diffButs; }); if (c.size() >= 3) troisiemes.push_back(c[2]); }
    std::sort(troisiemes.begin(), troisiemes.end(), [](Equipe* a, Equipe* b) { if (a->points != b->points) return a->points > b->points; return a->diffButs > b->diffButs; });
    float y = 200; t.setCharacterSize(20); t.setFillColor(COL_TEXT_SEC); t.setString("EQUIPE"); t.setPosition(380, y); fenetre.draw(t); t.setString("PTS"); t.setPosition(750, y); fenetre.draw(t); t.setString("DIFF"); t.setPosition(850, y); fenetre.draw(t); y += 40;
    for (int i = 0; i < troisiemes.size(); i++) { Equipe* e = troisiemes[i]; if (i < 4) t.setFillColor(sf::Color::Green); else t.setFillColor(sf::Color::Red); t.setString(std::to_string(i + 1) + ". " + e->nom); t.setPosition(380, y); fenetre.draw(t); t.setString(std::to_string(e->points)); t.setPosition(760, y); fenetre.draw(t); t.setString(std::to_string(e->diffButs)); t.setPosition(860, y); fenetre.draw(t); y += 40; }
    t.setString("(Cliquez pour fermer)"); t.setCharacterSize(15); t.setFillColor(sf::Color::White); t.setPosition(560, 560); fenetre.draw(t);
}

void Application::dessinerTableauPoule(Poule& p, float x, float y) {
    sf::RectangleShape card(sf::Vector2f(540, 550)); card.setPosition(x, y); card.setFillColor(COL_PANEL); card.setOutlineThickness(1); card.setOutlineColor(COL_BORDER); fenetre.draw(card);
    sf::RectangleShape header(sf::Vector2f(540, 50)); header.setPosition(x, y); header.setFillColor(sf::Color(13, 20, 30)); fenetre.draw(header);
    sf::RectangleShape accent(sf::Vector2f(540, 2)); accent.setPosition(x, y + 48); accent.setFillColor(COL_ACCENT); fenetre.draw(accent);
    sf::Text title; title.setFont(police); title.setString(p.nom); title.setPosition(x + 20, y + 10); title.setCharacterSize(24); title.setStyle(sf::Text::Bold); title.setFillColor(COL_TEXT_MAIN); fenetre.draw(title);

    float dy = y + 60;
    sf::Text hEqu; hEqu.setFont(police); hEqu.setString("EQUIPE"); hEqu.setPosition(x + 60, dy); hEqu.setCharacterSize(12); hEqu.setFillColor(COL_TEXT_SEC); fenetre.draw(hEqu);
    sf::Text hMJ; hMJ.setFont(police); hMJ.setString("MJ"); hMJ.setPosition(x + 350, dy); hMJ.setCharacterSize(12); hMJ.setFillColor(COL_TEXT_SEC); fenetre.draw(hMJ);
    sf::Text hPts; hPts.setFont(police); hPts.setString("PTS"); hPts.setPosition(x + 410, dy); hPts.setCharacterSize(12); hPts.setFillColor(COL_TEXT_SEC); fenetre.draw(hPts);
    sf::Text hDiff; hDiff.setFont(police); hDiff.setString("DIFF"); hDiff.setPosition(x + 480, dy); hDiff.setCharacterSize(12); hDiff.setFillColor(COL_TEXT_SEC); fenetre.draw(hDiff);
    dy += 25;

    std::vector<Equipe*> classement = p.equipes;
    std::sort(classement.begin(), classement.end(), [](Equipe* a, Equipe* b) { if (a->points != b->points) return a->points > b->points; return a->diffButs > b->diffButs; });

    for (int i = 0; i < classement.size(); i++) {
        Equipe* eq = classement[i]; if (i < 2) { sf::RectangleShape row(sf::Vector2f(4, 30)); row.setPosition(x, dy); row.setFillColor(COL_GOLD); fenetre.draw(row); }
        sf::Text n; n.setFont(police); n.setString(std::to_string(i + 1)); n.setPosition(x + 20, dy); n.setCharacterSize(18); n.setFillColor(COL_TEXT_SEC); fenetre.draw(n);
        sf::Text nom; nom.setFont(police); nom.setString(eq->nom); nom.setPosition(x + 60, dy); nom.setCharacterSize(18); nom.setFillColor(COL_TEXT_MAIN); nom.setStyle(sf::Text::Bold); adapterTexte(nom, 280); fenetre.draw(nom);
        sf::Text mj; mj.setFont(police); mj.setString(std::to_string(eq->matchsJoues)); mj.setCharacterSize(18); mj.setFillColor(sf::Color::White); mj.setPosition(x + 360 - mj.getLocalBounds().width / 2, dy); fenetre.draw(mj);
        sf::Text pts; pts.setFont(police); pts.setString(std::to_string(eq->points)); pts.setCharacterSize(18); pts.setFillColor(COL_GOLD); pts.setPosition(x + 420 - pts.getLocalBounds().width / 2, dy); fenetre.draw(pts);
        std::string sDiff = (eq->diffButs > 0 ? "+" : "") + std::to_string(eq->diffButs);
        sf::Text diff; diff.setFont(police); diff.setString(sDiff); diff.setCharacterSize(18); diff.setFillColor(COL_TEXT_SEC); diff.setPosition(x + 495 - diff.getLocalBounds().width / 2, dy); fenetre.draw(diff);
        dy += 35;
    }
    dy += 10; sf::RectangleShape sep(sf::Vector2f(540, 1)); sep.setPosition(x, dy); sep.setFillColor(COL_BORDER); fenetre.draw(sep); dy += 20;
    for (auto& m : p.matchs) { dessinerCarteMatch(m, x + 10, dy); dy += 40; }
}

void Application::dessinerCarteMatch(Match& m, float x, float y) {
    sf::RectangleShape c(sf::Vector2f(520, 36)); c.setPosition(x, y);
    sf::Vector2i mouse = sf::Mouse::getPosition(fenetre);
    sf::FloatRect zone(x, y, 520, 36);
    bool hover = zone.contains((float)mouse.x, (float)mouse.y);
    if (&m == matchSelectionne) { c.setFillColor(sf::Color(30, 30, 40)); c.setOutlineThickness(1); c.setOutlineColor(COL_ACCENT); }
    else if (hover) c.setFillColor(COL_HOVER); else c.setFillColor(sf::Color::Transparent);
    if (hover && sf::Mouse::isButtonPressed(sf::Mouse::Left)) { matchSelectionne = &m; boxScoreA->chaineStockee = std::to_string(m.scoreA); boxScoreB->chaineStockee = std::to_string(m.scoreB); boxPenaltiesA->chaineStockee = (m.penaltiesA > 0 ? std::to_string(m.penaltiesA) : ""); boxPenaltiesB->chaineStockee = (m.penaltiesB > 0 ? std::to_string(m.penaltiesB) : ""); boxButeursA->chaineStockee = m.buteursA; boxCartonsA->chaineStockee = m.cartonsA; boxButeursB->chaineStockee = m.buteursB; boxCartonsB->chaineStockee = m.cartonsB; changerEtat(ETAT_SAISIE_SCORE); }
    fenetre.draw(c); float centerX = x + 260; float centerY = y + 8;
    sf::Text tScore; tScore.setFont(police); if (m.estTermine) { tScore.setString(std::to_string(m.scoreA) + " - " + std::to_string(m.scoreB)); tScore.setFillColor(COL_GOLD); tScore.setStyle(sf::Text::Bold); tScore.setCharacterSize(18); }
    else { tScore.setString("vs"); tScore.setFillColor(sf::Color(60, 60, 70)); tScore.setStyle(sf::Text::Regular); tScore.setCharacterSize(14); }
    sf::FloatRect rS = tScore.getLocalBounds(); tScore.setOrigin(rS.width / 2, 0); tScore.setPosition(centerX, centerY); fenetre.draw(tScore);
    sf::Text tA; tA.setFont(police); tA.setString(m.equipeA->nom); tA.setCharacterSize(16); tA.setFillColor(m.estTermine && m.scoreA > m.scoreB ? COL_TEXT_MAIN : COL_TEXT_SEC); adapterTexte(tA, 190); sf::FloatRect rA = tA.getLocalBounds(); tA.setOrigin(rA.width, 0); tA.setPosition(centerX - 35, centerY); fenetre.draw(tA);
    sf::Text tB; tB.setFont(police); tB.setString(m.equipeB->nom); tB.setCharacterSize(16); tB.setFillColor(m.estTermine && m.scoreB > m.scoreA ? COL_TEXT_MAIN : COL_TEXT_SEC); adapterTexte(tB, 190); tB.setPosition(centerX + 35, centerY); fenetre.draw(tB);
}

void Application::dessinerPhaseFinale() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(COL_BG); fenetre.draw(overlay);
    sf::Text t; t.setFont(police); t.setString("ARBRE ELIMINATOIRE"); t.setPosition(450, 30); t.setCharacterSize(40); t.setStyle(sf::Text::Bold); t.setFillColor(COL_TEXT_MAIN); fenetre.draw(t);
    Match* tempSel = nullptr; arbre.dessinerArbre(fenetre, police, tempSel); if (tempSel != nullptr) matchSelectionne = tempSel;
    dessinerBoutonModerne(30, 30, 120, 40, "Retour", COL_PANEL);
    dessinerBoutonModerne(490, 660, 300, 50, "VOIR STATISTIQUES", COL_PANEL);
}

void Application::dessinerStatistiques() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(COL_BG); fenetre.draw(overlay);
    sf::Text t; t.setFont(police); t.setString("TABLEAU DE BORD"); t.setPosition(450, 30); t.setCharacterSize(40); t.setStyle(sf::Text::Bold); t.setFillColor(COL_TEXT_MAIN); fenetre.draw(t);
    struct JoueurDisplay { std::string nom; std::string eq; int b; int j; int r; }; std::vector<JoueurDisplay> tous;
    for (auto eq : toutesLesEquipes) for (auto& j : eq->mesJoueurs) tous.push_back({ j.nom, eq->nom, j.buts, j.cartonsJaunes, j.cartonsRouges });
    sf::RectangleShape panel1(sf::Vector2f(380, 400)); panel1.setPosition(40, 120); panel1.setFillColor(COL_PANEL); panel1.setOutlineThickness(1); panel1.setOutlineColor(COL_GOLD); fenetre.draw(panel1);
    sf::Text t1; t1.setFont(police); t1.setString("MEILLEURS BUTEURS"); t1.setPosition(90, 140); t1.setFillColor(COL_GOLD); t1.setCharacterSize(24); t1.setStyle(sf::Text::Bold); fenetre.draw(t1);
    std::sort(tous.begin(), tous.end(), [](auto& a, auto& b) { return a.b > b.b; });
    int y = 200; for (int i = 0; i < std::min((int)tous.size(), 8); i++) { if (tous[i].b == 0) break; sf::Text line; line.setFont(police); line.setString(std::to_string(i + 1) + ". " + tous[i].nom); line.setCharacterSize(18); line.setPosition(60, y); line.setFillColor(COL_TEXT_MAIN); fenetre.draw(line); sf::Text score; score.setFont(police); score.setString(std::to_string(tous[i].b)); score.setCharacterSize(18); score.setPosition(370, y); score.setFillColor(COL_GOLD); score.setStyle(sf::Text::Bold); fenetre.draw(score); y += 35; }
    sf::RectangleShape panel2(sf::Vector2f(780, 400)); panel2.setPosition(460, 120); panel2.setFillColor(COL_PANEL); panel2.setOutlineThickness(1); panel2.setOutlineColor(sf::Color(200, 50, 50)); fenetre.draw(panel2);
    sf::Text t2; t2.setFont(police); t2.setString("DISCIPLINE"); t2.setPosition(780, 140); t2.setFillColor(sf::Color(200, 50, 50)); t2.setCharacterSize(24); fenetre.draw(t2);
    std::sort(tous.begin(), tous.end(), [](auto& a, auto& b) { return a.j > b.j; }); y = 200; int count = 0; for (auto& p : tous) { if (p.j > 0 && count < 8) { sf::Text line; line.setFont(police); line.setString(p.nom + " (" + p.eq + ")"); line.setCharacterSize(16); line.setPosition(480, y); line.setFillColor(COL_TEXT_SEC); fenetre.draw(line); sf::RectangleShape card(sf::Vector2f(12, 16)); card.setPosition(750, y + 2); card.setFillColor(sf::Color::Yellow); fenetre.draw(card); sf::Text nb; nb.setFont(police); nb.setString(std::to_string(p.j)); nb.setPosition(770, y); nb.setCharacterSize(16); nb.setFillColor(COL_TEXT_MAIN); fenetre.draw(nb); y += 35; count++; } }
    std::sort(tous.begin(), tous.end(), [](auto& a, auto& b) { return a.r > b.r; }); y = 200; count = 0; for (auto& p : tous) { if (p.r > 0 && count < 8) { sf::Text line; line.setFont(police); line.setString(p.nom + " (" + p.eq + ")"); line.setCharacterSize(16); line.setPosition(880, y); line.setFillColor(COL_TEXT_SEC); fenetre.draw(line); sf::RectangleShape card(sf::Vector2f(12, 16)); card.setPosition(1150, y + 2); card.setFillColor(sf::Color::Red); fenetre.draw(card); sf::Text nb; nb.setFont(police); nb.setString(std::to_string(p.r)); nb.setPosition(1170, y); nb.setCharacterSize(16); nb.setFillColor(COL_TEXT_MAIN); fenetre.draw(nb); y += 35; count++; } }
    sf::RectangleShape panel3(sf::Vector2f(1200, 120)); panel3.setPosition(40, 550); panel3.setFillColor(COL_PANEL); panel3.setOutlineThickness(1); panel3.setOutlineColor(sf::Color(40, 160, 60)); fenetre.draw(panel3);
    sf::Text t4; t4.setFont(police); t4.setString("EQUIPES INVAINCUES"); t4.setPosition(550, 565); t4.setFillColor(sf::Color(40, 160, 60)); t4.setCharacterSize(22); fenetre.draw(t4);
    y = 610; int x = 80; for (auto eq : toutesLesEquipes) { if (eq->matchsJoues > 0 && eq->nbDefaites == 0) { sf::Text line; line.setFont(police); line.setString(eq->nom); line.setCharacterSize(18); line.setPosition(x, y); line.setFillColor(COL_TEXT_MAIN); fenetre.draw(line); x += 200; if (x > 1100) break; } }
    dessinerBoutonModerne(30, 30, 120, 40, "Retour", COL_PANEL);
}

void Application::dessinerSaisieScore() {
    sf::RectangleShape overlay(sf::Vector2f(1280, 720)); overlay.setFillColor(sf::Color(0, 0, 0, 240)); fenetre.draw(overlay);
    sf::Text t; t.setFont(police); t.setString("FEUILLE DE MATCH"); t.setCharacterSize(40); t.setPosition(480, 30); fenetre.draw(t);
    if (!matchSelectionne) return;

    sf::Text tA; tA.setFont(police); tA.setString(matchSelectionne->equipeA->nom); tA.setCharacterSize(35); tA.setPosition(250, 120); tA.setFillColor(COL_ACCENT); fenetre.draw(tA);
    boxScoreA->dessiner(fenetre);
    if (etatPrecedent == ETAT_PHASE_FINALE) boxPenaltiesA->dessiner(fenetre);
    boxButeursA->dessiner(fenetre); boxCartonsA->dessiner(fenetre);

    sf::Text tVS; tVS.setFont(police); tVS.setString("-"); tVS.setCharacterSize(50); tVS.setPosition(630, 200); fenetre.draw(tVS);

    sf::Text tB; tB.setFont(police); tB.setString(matchSelectionne->equipeB->nom); tB.setCharacterSize(35); tB.setPosition(750, 120); tB.setFillColor(COL_ACCENT); fenetre.draw(tB);
    boxScoreB->dessiner(fenetre);
    if (etatPrecedent == ETAT_PHASE_FINALE) boxPenaltiesB->dessiner(fenetre);
    boxButeursB->dessiner(fenetre); boxCartonsB->dessiner(fenetre);

    dessinerBoutonModerne(540, 600, 200, 50, "ENREGISTRER", sf::Color(40, 160, 60));
    dessinerBoutonModerne(50, 50, 100, 40, "Retour", sf::Color(200, 50, 50));
}