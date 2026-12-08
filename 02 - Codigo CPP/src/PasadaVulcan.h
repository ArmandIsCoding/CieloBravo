#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

class PasadaVulcan
{
public:
    void iniciar(sf::Vector2f entrada, bool haciaLaDerecha, float anchoVista);
    // Devuelve true sólo en el paso en que sale una bomba de la bodega.
    bool actualizar(float paso, const sf::FloatRect& vista, bool permitirBombas);

    sf::Vector2f posicion() const { return centro; }
    sf::Vector2f velocidad() const { return avance; }
    sf::Vector2f bodega() const;
    float rumbo() const;
    float aviso() const;
    bool terminada() const { return tramo == Tramo::Salida; }

private:
    enum class Tramo { Ida, Giro, Regreso, Salida };
    void mover(float paso);

    Tramo tramo = Tramo::Salida;
    sf::Vector2f origen{};
    sf::Vector2f centro{};
    sf::Vector2f avance{};
    float sentido = 1.f;
    float largo = 0.f;
    float recorrido = 0.f;
    float hastaSoltar = 0.f;
    int bombasSueltas = 0;
};
