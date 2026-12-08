#pragma once

#include <SFML/System/Vector2.hpp>
#include <optional>

class DesembarcoChinook
{
public:
    void iniciar(sf::Vector2f posicion, bool haciaDerecha);
    // Devuelve los pies del soldado sólo en el paso en el que sale de la rampa.
    std::optional<sf::Vector2f> actualizar(float paso, bool sueloVisible);
    sf::Vector2f posicion() const { return centro; }

private:
    enum class Fase { Entrada, Descenso, EnTierra, Salida };

    void comenzar(Fase siguiente);

    Fase fase = Fase::Entrada;
    sf::Vector2f centro{};
    sf::Vector2f inicioDeFase{};
    float sentido = 1.f;
    float tiempo = 0.f;
    int desembarcados = 0;
};
