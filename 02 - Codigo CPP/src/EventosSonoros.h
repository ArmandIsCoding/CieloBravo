#pragma once

#include <SFML/System/Vector2.hpp>

enum class TipoDeSonido { DisparoPropio, DisparoAjeno, Impacto, ExplosionBomba, Choque, Derribo, RadioDetectada, RadioConfirmada };

struct EventoSonoro
{
    TipoDeSonido tipo;
    sf::Vector2f posicion;
};
