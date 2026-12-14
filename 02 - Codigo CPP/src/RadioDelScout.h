#pragma once

#include <SFML/Graphics/Rect.hpp>

class Pucara;

class RadioDelScout
{
public:
    void iniciar(sf::Vector2f entrada, bool haciaDerecha);
    // Devuelve true una sola vez, al completar la transmisión con el Pucará a la vista.
    bool actualizar(float paso, const Pucara& pucara, const sf::FloatRect& vista, bool permitirLlamada);
    sf::Vector2f posicion() const { return centro; }
    float rumbo() const { return sentido > 0.f ? 0.f : 180.f; }
    float aviso() const { return progreso; }

private:
    sf::Vector2f centro{};
    float sentido = 1.f;
    float marcha = 1.f;
    float progreso = 0.f;
    bool enviada = false;
};
