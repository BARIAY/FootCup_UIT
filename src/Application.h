#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <fstream>
#include <iostream>
#include <filesystem> 
#include "Equipe.h"
#include "Poule.h"
#include "InputBox.h"
#include "PhaseFinale.h"

// Structure pour stocker une ligne d'historique
struct LigneHistorique {
    std::string nomTournoi;
    std::string vainqueur;
    std::string meilleurButeur;
    int nbButs;
};

// États du jeu
enum EtatJeu {
    ETAT_MENU,
    ETAT_AIDE,             // <--- NOUVEAU : Écran d'aide
    ETAT_NOM_TOURNOI,
    ETAT_CHARGER_TOURNOI,
    ETAT_CHAMPIONS,
    ETAT_CONFIG_NB,
    ETAT_EDITION,
    ETAT_POULES,
    ETAT_PHASE_FINALE,
    ETAT_SAISIE_SCORE,
    ETAT_STATISTIQUES
};

class Application {
public:
    sf::RenderWindow fenetre;
    sf::Font police;

    // Fond et Logo
    sf::Texture textureFond;
    sf::Sprite spriteFond;
    sf::Texture textureLogo; // <--- NOUVEAU
    sf::Sprite spriteLogo;   // <--- NOUVEAU

    // Données du Tournoi Actuel
    std::string nomTournoiActuel;
    int nombreEquipesVoulu;
    int indexEdition;

    // Historique Global
    std::vector<LigneHistorique> historiqueGlobal;

    // Champs de Saisie
    InputBox* boxNomTournoi;
    InputBox* boxRenommer;

    InputBox* boxNom; InputBox* boxManager; InputBox* boxImage;
    InputBox* boxScoreA; InputBox* boxPenaltiesA; InputBox* boxButeursA; InputBox* boxCartonsA;
    InputBox* boxScoreB; InputBox* boxPenaltiesB; InputBox* boxButeursB; InputBox* boxCartonsB;

    // Logique Tournoi
    std::vector<Poule> mesPoules;
    std::vector<Equipe*> toutesLesEquipes;
    PhaseFinale arbre;

    // Gestion Fichiers
    std::vector<std::string> listeSauvegardes;
    std::string fichierEnRenommage;

    // Gestion États
    EtatJeu etatActuel;
    EtatJeu etatPrecedent;
    Match* matchSelectionne;
    int pagePoules;
    bool montrerClassement3emes;

    Application();
    ~Application();
    void run();

    // --- SYSTEME DE FICHIERS ---
    void sauvegarderTournoi();
    bool chargerTournoi(std::string nomFichier);
    void scannerSauvegardes();
    void actionSupprimer(std::string nom);
    void actionRenommer();

    // --- GESTION HISTORIQUE ---
    void chargerHistoriqueGlobal();
    void sauvegarderHistoriqueGlobal();
    void ajouterVainqueurAuPalmares();

    // Aide
    Equipe* getEquipeParNom(std::string nom);

private:
    void traiterEvenements();
    void dessiner();

    // Logique Métier
    void validerNomTournoi();
    void validerEquipe();
    void lancerTirageAuSort();
    void validerLeMatch();
    void traiterTexteStats(Equipe* eq, std::string texteButeurs, std::string texteCartons);
    void changerEtat(EtatJeu etat);

    // Dessin Écrans
    void dessinerMenu();
    void dessinerAide(); // <--- NOUVEAU
    void dessinerChampions();
    void dessinerSaisieNomTournoi();
    void dessinerChargerTournoi();
    void dessinerConfigNb();
    void dessinerEdition();
    void dessinerPoules();
    void dessinerPhaseFinale();
    void dessinerSaisieScore();
    void dessinerStatistiques();

    // Sous-éléments
    void dessinerTableauPoule(Poule& p, float x, float y);
    void dessinerCarteMatch(Match& m, float x, float y);
    void dessinerOverlay3emes();
    void dessinerFondPro(sf::RenderWindow& win);

    // Outils Graphiques
    bool estSousLaSouris(float x, float y, float w, float h, int mx, int my);
    bool dessinerBoutonModerne(float x, float y, float w, float h, std::string texte, sf::Color couleurBase);
};