#pragma once

#include "FlotaBritanica.h"
#include <optional>

class Pucara;

class HostigamientoRasante
{
public:
    void iniciar(ModeloAereo modelo, sf::Vector2f entrada, bool haciaDerecha);
    // Entrega la velocidad de cada rombo en el paso en que sale de la boca.
    std::optional<sf::Vector2f> actualizar(float paso, const Pucara& pucara,
                                           const sf::FloatRect& vista, bool permitirFuego);
    sf::Vector2f posicion() const { return centro; }
    sf::Vector2f boca() const;
    float rumbo() const { return inclinacion; }
    float aviso() const;

private:
    enum class Fase { Buscar, Avisar, Rafaga };
    void mover(float paso, const Pucara& pucara, bool jugadorBajo);

    ModeloAereo modelo = ModeloAereo::Lynx;
    sf::Vector2f centro{};
    sf::Vector2f direccionDeTiro{};
    float sentido = 1.f;
    float rapidez = 0.f;
    float inclinacion = 0.f;
    float edad = 0.f;
    float espera = 0.f;
    int tirosPendientes = 0;
    Fase fase = Fase::Buscar;
};
