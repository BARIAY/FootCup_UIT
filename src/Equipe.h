#pragma once
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

// Structure simple pour un joueur
struct Joueur {
    std::string nom;
    int buts = 0;
    int cartonsJaunes = 0;
    int cartonsRouges = 0;
};

class Equipe {
public:
    // Identité
    std::string nom;
    std::string code;        // Ex: "FRA"
    std::string cheminImage; // C'est ici que l'erreur se produisait (avant c'était peut-être cheminDrapeau)
    int force;               // Niveau (0-100)

    // Stats du tournoi
    int points;
    int butsPour;
    int butsContre;
    int diffButs;
    int matchsJoues;
    int nbGagnes;
    int nbNuls;
    int nbDefaites;

    // Gestion Graphique (Noms standards)
    sf::Texture texture;     // Pas textureDrapeau
    sf::Sprite sprite;       // Pas spriteDrapeau

    // Effectif
    std::vector<Joueur> mesJoueurs;

    // Constructeur
    Equipe(std::string nom, std::string code, std::string cheminImage, int force);

    // Méthodes
    void chargerImage();
    void ajouterStatsJoueur(std::string nomJoueur, int buts, int jaune, int rouge);
    void resetStats();
};