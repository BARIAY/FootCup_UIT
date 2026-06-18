#include "InputBox.h"

InputBox::InputBox(float x, float y, float w, float h, sf::Font& font, std::string placeholder)
    : placeholder(placeholder), estSelectionne(false), limitMax(20)
{
    box.setPosition(x, y);
    box.setSize(sf::Vector2f(w, h));
    box.setFillColor(sf::Color(30, 30, 40));
    box.setOutlineThickness(1);
    box.setOutlineColor(sf::Color(100, 100, 100));

    texteAffiche.setFont(font);
    texteAffiche.setCharacterSize(20);
    texteAffiche.setFillColor(sf::Color(150, 150, 150));
    texteAffiche.setPosition(x + 5, y + 5); // Marge interne
    texteAffiche.setString(placeholder);
}

void InputBox::gererEntree(sf::Event& e) {
    if (!estSelectionne) return;

    if (e.type == sf::Event::TextEntered) {
        if (e.text.unicode == 8) { // Backspace
            if (!chaineStockee.empty()) chaineStockee.pop_back();
        }
        else if (e.text.unicode < 128 && chaineStockee.size() < limitMax) {
            chaineStockee += static_cast<char>(e.text.unicode);
        }

        // Mise à jour affichage
        if (chaineStockee.empty()) {
            texteAffiche.setString(placeholder);
            texteAffiche.setFillColor(sf::Color(150, 150, 150));
        }
        else {
            texteAffiche.setString(chaineStockee);
            texteAffiche.setFillColor(sf::Color::White);
        }
    }
}

void InputBox::dessiner(sf::RenderWindow& window) {
    // Changement de couleur si sélectionné
    if (estSelectionne) {
        box.setOutlineColor(sf::Color(0, 180, 255)); // Cyan
        box.setOutlineThickness(2);
    }
    else {
        box.setOutlineColor(sf::Color(100, 100, 100)); // Gris
        box.setOutlineThickness(1);
    }
    window.draw(box);
    window.draw(texteAffiche);
}

void InputBox::setSelectionne(bool sel) {
    estSelectionne = sel;
}

std::string InputBox::getTexte() {
    return chaineStockee;
}

void InputBox::effacer() {
    chaineStockee = "";
    texteAffiche.setString(placeholder);
    texteAffiche.setFillColor(sf::Color(150, 150, 150));
    estSelectionne = false;
}

// --- LA CORRECTION EST ICI ---
void InputBox::setPosition(float x, float y) {
    box.setPosition(x, y);
    // On déplace aussi le texte avec une petite marge (+10px) pour qu'il soit bien dedans
    texteAffiche.setPosition(x + 10, y + 10);
}