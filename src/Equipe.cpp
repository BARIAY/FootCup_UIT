#include "Equipe.h"
#include <iostream>

// Constructeur : Notez l'utilisation de "cheminImage" partout
Equipe::Equipe(std::string nom, std::string code, std::string cheminImage, int force)
    : nom(nom), code(code), cheminImage(cheminImage), force(force),
    points(0), butsPour(0), butsContre(0), diffButs(0),
    matchsJoues(0), nbGagnes(0), nbNuls(0), nbDefaites(0)
{
}

void Equipe::chargerImage() {
    // On charge dans la variable 'texture' (et pas textureDrapeau)
    if (!texture.loadFromFile(cheminImage)) {
        // Fallback si l'image n'existe pas
        if (!texture.loadFromFile("assets/defaut.png")) {
            // Si même l'image par défaut n'est pas là, on ne plante pas, on affiche juste une erreur console
            std::cerr << "Erreur: Image introuvable pour " << nom << std::endl;
        }
    }

    // On configure le sprite
    sprite.setTexture(texture);

    // Redimensionnement pour avoir des logos uniformes (environ 64x64 pixels)
    if (texture.getSize().x > 0) { // Sécurité anti-division par zéro
        float targetSize = 64.0f;
        float scaleX = targetSize / texture.getSize().x;
        float scaleY = targetSize / texture.getSize().y;
        sprite.setScale(scaleX, scaleY);
    }
}

void Equipe::ajouterStatsJoueur(std::string nomJoueur, int buts, int jaune, int rouge) {
    bool trouve = false;
    for (auto& j : mesJoueurs) {
        if (j.nom == nomJoueur) {
            j.buts += buts;
            j.cartonsJaunes += jaune;
            j.cartonsRouges += rouge;
            trouve = true;
            break;
        }
    }
    if (!trouve) {
        Joueur j;
        j.nom = nomJoueur;
        j.buts = buts;
        j.cartonsJaunes = jaune;
        j.cartonsRouges = rouge;
        mesJoueurs.push_back(j);
    }
}

void Equipe::resetStats() {
    points = 0;
    butsPour = 0;
    butsContre = 0;
    diffButs = 0;
    matchsJoues = 0;
    nbGagnes = 0;
    nbNuls = 0;
    nbDefaites = 0;
    mesJoueurs.clear();
}