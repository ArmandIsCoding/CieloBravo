#include "DesembarcoChinook.h"
#include "Dibujo.h"

#include <algorithm>
#include <cmath>

namespace
{
// Las ruedas llegan a la fila 151 del cuadro, 39 píxeles por debajo del pivote.
constexpr float alturaSobreRuedas = 39.f * 5.75f / 384.f;
constexpr float distanciaALaRampa = 2.1f;
constexpr float duracionDescenso = 1.5f;
constexpr float intervaloEntreSoldados = 0.45f;
constexpr int dotacion = 3;

float suavizar(float t)
{
    return t * t * (3.f - 2.f * t);
}
}

void DesembarcoChinook::comenzar(Fase siguiente)
{
    fase = siguiente;
    inicioDeFase = centro;
    tiempo = 0.f;
}

void DesembarcoChinook::iniciar(sf::Vector2f posicion, bool haciaDerecha)
{
    centro = posicion;
    sentido = haciaDerecha ? 1.f : -1.f;
    desembarcados = 0;
    comenzar(Fase::Entrada);
}

std::optional<sf::Vector2f> DesembarcoChinook::actualizar(float paso, bool sueloVisible)
{
    const auto& perfil = perfilAereo(ModeloAereo::Chinook);
    tiempo += paso;
    switch (fase)
    {
    case Fase::Entrada:
        centro.x += sentido * perfil.rapidez * paso;
        if (tiempo >= 0.35f && sueloVisible && centro.y <= alturaDelSuelo + perfil.altura + 2.f)
            comenzar(Fase::Descenso);
        break;
    case Fase::Descenso:
    {
        const float t = std::min(tiempo / duracionDescenso, 1.f);
        // El avance pierde velocidad hasta llegar a cero al apoyarse las ruedas.
        centro.x = inicioDeFase.x + sentido * perfil.rapidez * duracionDescenso * t * (1.f - 0.5f * t);
        centro.y = std::lerp(inicioDeFase.y, alturaDelSuelo + alturaSobreRuedas, suavizar(t));
        if (t >= 1.f)
            comenzar(Fase::EnTierra);
        break;
    }
    case Fase::EnTierra:
        if (!sueloVisible || (desembarcados == dotacion && tiempo >= 1.35f))
            comenzar(Fase::Salida);
        else if (desembarcados < dotacion && tiempo >= 0.15f + desembarcados * intervaloEntreSoldados)
        {
            ++desembarcados;
            return sf::Vector2f{centro.x - sentido * distanciaALaRampa, alturaDelSuelo};
        }
        break;
    case Fase::Salida:
    {
        const float t = std::min(tiempo / 1.8f, 1.f);
        centro.y = std::lerp(inicioDeFase.y, alturaDelSuelo + perfil.altura, suavizar(t));
        centro.x += sentido * perfil.rapidez * 1.6f * t * paso;
        break;
    }
    }
    return std::nullopt;
}
