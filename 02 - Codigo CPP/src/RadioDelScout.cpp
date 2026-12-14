#include "RadioDelScout.h"
#include "FlotaBritanica.h"
#include "Pucara.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float alcanceHorizontal = 11.5f;
constexpr float alcanceVertical = 5.5f;
constexpr float duracionDeLlamada = 1.2f;
}

void RadioDelScout::iniciar(sf::Vector2f entrada, bool haciaDerecha)
{
    centro = entrada;
    sentido = haciaDerecha ? 1.f : -1.f;
    marcha = 1.f;
    progreso = 0.f;
    enviada = false;
}

bool RadioDelScout::actualizar(float paso, const Pucara& pucara, const sf::FloatRect& vista, bool permitirLlamada)
{
    const float marchaBuscada = progreso > 0.f ? 0.35f : 1.f;
    marcha = std::lerp(marcha, marchaBuscada, std::min(4.f * paso, 1.f));
    centro.x += sentido * perfilAereo(ModeloAereo::Scout).rapidez * marcha * paso;

    const auto jugador = pucara.posicion();
    const auto distancia = jugador - centro;
    if (enviada || !permitirLlamada || !pucara.enVuelo() || !vista.contains(centro) || !vista.contains(jugador)
        || std::abs(distancia.x) > alcanceHorizontal || std::abs(distancia.y) > alcanceVertical)
    {
        progreso = 0.f;
        return false;
    }

    progreso += paso / duracionDeLlamada;
    if (progreso < 1.f)
        return false;

    progreso = 0.f;
    enviada = true;
    return true;
}
