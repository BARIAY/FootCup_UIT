#pragma once
#include <SFML/Graphics.hpp>
#include <string>

class InputBox {
public:
    sf::RectangleShape box;
    sf::Text texteAffiche;
    std::string chaineStockee;
    std::string placeholder;
    bool estSelectionne;
    int limitMax;

    // Constructeur
    InputBox(float x, float y, float w, float h, sf::Font& font, std::string placeholder);

    // Méthodes
    void gererEntree(sf::Event& e);
    void dessiner(sf::RenderWindow& window);
    void setSelectionne(bool sel);
    std::string getTexte();
    void effacer();

    // --- LA FONCTION QUI MANQUAIT ---
    void setPosition(float x, float y);
};