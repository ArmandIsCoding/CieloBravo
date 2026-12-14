#include "ApoyoDeTropas.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float duracionDeLaEscolta = 6.8f;
constexpr float duracionDelAviso = 0.55f;
}

void ApoyoDeTropas::iniciar(ModeloAereo tipo, sf::Vector2f entrada, bool haciaDerecha)
{
    *this = ApoyoDeTropas{};
    modelo = tipo;
    centro = entrada;
    alturaDeEntrada = entrada.y;
    sentido = haciaDerecha ? 1.f : -1.f;
    velocidadX = sentido * perfilAereo(modelo).rapidez;
}

sf::Vector2f ApoyoDeTropas::boca() const
{
    return centro + sf::Vector2f{sentido * 0.52f, -0.36f};
}

float ApoyoDeTropas::aviso() const
{
    return tiempoDeAviso > 0.f ? 0.12f + 0.88f * tiempoDeAviso / duracionDelAviso : 0.f;
}

bool ApoyoDeTropas::consumirEscudo()
{
    if (!protege)
        return false;
    protege = false;
    escudoGastado = true;
    return true;
}

std::optional<sf::Vector2f> ApoyoDeTropas::actualizar(float paso, const sf::FloatRect& vista,
    std::optional<sf::Vector2f> tropaPropia, std::optional<sf::Vector2f> tropaDelJugador, bool permitirFuego)
{
    tiempo += paso;
    const bool enSalida = tiempo >= duracionDeLaEscolta;
    const bool cercaDeSuTropa = !enSalida && tropaPropia && vista.contains(*tropaPropia)
        && std::abs(tropaPropia->x - centro.x) < 10.f && std::abs(tropaPropia->y - centro.y) < 8.5f;
    const float rapidez = perfilAereo(modelo).rapidez;
    float objetivoX = sentido * rapidez;
    float objetivoY = alturaDeEntrada;
    if (enSalida)
    {
        objetivoX = sentido * (rapidez + 7.f);
        objetivoY = centro.y + 2.8f;
    }
    else if (cercaDeSuTropa)
    {
        // Baja y frena sobre la unidad que escolta, incluso cuando cambia su sentido de marcha.
        const float desfase = tropaPropia->x - sentido * 1.5f - centro.x;
        objetivoX = std::clamp(desfase, -rapidez, rapidez);
        objetivoY = tropaPropia->y + (modelo == ModeloAereo::SeaKing ? 3.5f : 2.7f);
    }
    velocidadX += std::clamp(objetivoX - velocidadX, -4.5f * paso, 4.5f * paso);
    centro.x += velocidadX * paso;
    centro.y += std::clamp(objetivoY - centro.y, -2.8f * paso, 2.8f * paso);

    // Espera a que también las palas salgan de cuadro antes de liberar el puesto.
    const sf::Vector2f margen{3.5f, 2.f};
    const sf::FloatRect vistaAmpliada(vista.position - margen, vista.size + 2.f * margen);
    fueraDeEscena = enSalida && !vistaAmpliada.contains(centro);
    const bool enPuesto = cercaDeSuTropa && vista.contains(centro)
        && (*tropaPropia - centro).lengthSquared() <= 7.2f * 7.2f;
    protege = modelo == ModeloAereo::SeaKing && !escudoGastado && enPuesto;

    recarga = std::max(0.f, recarga - paso);
    if (modelo != ModeloAereo::Wessex || !enPuesto || !permitirFuego || !tropaDelJugador
        || !vista.contains(boca()) || !vista.contains(*tropaDelJugador)
        || (*tropaDelJugador - *tropaPropia).lengthSquared() > 11.f * 11.f)
    {
        tiempoDeAviso = 0.f;
        return std::nullopt;
    }
    if (recarga > 0.f)
        return std::nullopt;
    // Un cambio de blanco reinicia el aviso. Las balas van al punto anunciado.
    if (tiempoDeAviso == 0.f || (*tropaDelJugador - blancoAnunciado).lengthSquared() > 1.2f * 1.2f)
    {
        tiempoDeAviso = 0.f;
        blancoAnunciado = *tropaDelJugador;
    }
    tiempoDeAviso += paso;
    if (tiempoDeAviso < duracionDelAviso)
        return std::nullopt;

    tiempoDeAviso = 0.f;
    recarga = 1.3f;
    return (blancoAnunciado - boca()).normalized() * 9.f;
}
