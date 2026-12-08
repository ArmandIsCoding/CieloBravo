#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>
#include <optional>

class TanqueDeDuelo
{
public:
    void desplegar(float x);
    bool presente() const { return resistencia > 0; }
    sf::Vector2f posicion() const { return centro; }
    bool miraALaDerecha() const { return derecha; }
    static sf::Vector2f bocaEn(sf::Vector2f centroTanque, bool miraALaDerecha);
    sf::Vector2f boca() const { return bocaEn(centro, derecha); }
    sf::FloatRect caja() const;
    void recibirImpacto(int danio);

    float aviso() const;
    bool enDescanso() const { return presente() && fase == Fase::Descanso; }
    std::array<sf::Vector2f, 2> bordesDelCorredor() const;

    // Cada oleada sale de boca(). Ambas conservan la orientación del aviso inicial.
    std::optional<std::array<sf::Vector2f, 5>> actualizar(float paso, sf::Vector2f jugador, bool habilitado);

private:
    enum class Fase { Listo, Aviso, EntreAbanicos, Descanso };
    sf::Vector2f direccion(float grados) const;

    sf::Vector2f centro{};
    int resistencia = 0;
    bool derecha = false;
    Fase fase = Fase::Listo;
    float espera = 0.f;
};
