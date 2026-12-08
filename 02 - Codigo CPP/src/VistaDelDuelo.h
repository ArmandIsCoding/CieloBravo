#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <array>

class Dibujo;
namespace sf { class RenderTarget; }

namespace VistaDelDuelo
{
// Los avisos avanzan de 0 a 1. Un valor negativo indica que el arma está en reposo.
void rival(Dibujo& dibujo, sf::Vector2f centro, float rumboGrados, sf::Vector2f boca, float aviso,
           float destello = 0.f);
void tanque(Dibujo& dibujo, sf::Vector2f centro, bool haciaDerecha, sf::Vector2f boca, float aviso,
            const std::array<sf::Vector2f, 2>& bordesDelCorredor);

// Llamar con la vista del tablero activa. La placa y el indicador comparten sus coordenadas.
void indicador(sf::RenderTarget& destino, sf::Vector2f centroRival, sf::Vector2f centroCamara,
               sf::Vector2f tamanoVista, sf::FloatRect placaTablero);
}
