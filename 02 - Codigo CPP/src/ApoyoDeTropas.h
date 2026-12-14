#pragma once

#include "FlotaBritanica.h"

#include <optional>

class ApoyoDeTropas
{
public:
    void iniciar(ModeloAereo modelo, sf::Vector2f entrada, bool haciaDerecha);
    // Las dos posiciones son de infantería. El Wessex devuelve la velocidad del disparo al terminar el aviso.
    std::optional<sf::Vector2f> actualizar(float paso, const sf::FloatRect& vista,
        std::optional<sf::Vector2f> tropaPropia, std::optional<sf::Vector2f> tropaDelJugador, bool permitirFuego);
    sf::Vector2f posicion() const { return centro; }
    float rumbo() const { return sentido > 0.f ? 0.f : 180.f; }
    sf::Vector2f boca() const;
    float aviso() const;
    bool escudoActivo() const { return protege; }
    bool consumirEscudo();
    bool terminada() const { return fueraDeEscena; }

private:
    ModeloAereo modelo = ModeloAereo::SeaKing;
    sf::Vector2f centro{};
    sf::Vector2f blancoAnunciado{};
    float alturaDeEntrada = 0.f;
    float sentido = 1.f;
    float velocidadX = 0.f;
    float tiempo = 0.f;
    float tiempoDeAviso = 0.f;
    float recarga = 0.f;
    bool protege = false;
    bool escudoGastado = false;
    bool fueraDeEscena = false;
};
