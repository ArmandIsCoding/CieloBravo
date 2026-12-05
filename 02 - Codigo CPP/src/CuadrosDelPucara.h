#pragma once

#include <SFML/System/Vector2.hpp>
#include <array>

inline constexpr int cuadrosDeAlabeo = 72;
inline constexpr float gradosPorCuadro = 360.f / cuadrosDeAlabeo;
inline constexpr int puntosDeContorno = 24;

struct CuadroDelPucara
{
    sf::Vector2f motorA;
    sf::Vector2f motorB;
    std::array<sf::Vector2f, puntosDeContorno> contorno;
};

using PosesDelPucara = std::array<CuadroDelPucara, cuadrosDeAlabeo>;
