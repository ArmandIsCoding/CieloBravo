#include "HostigamientoRasante.h"
#include "Dibujo.h"
#include "Pucara.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float alturaDeContacto = 7.f;
constexpr float ventanaDeHostigamiento = 7.f;
constexpr float duracionDelAviso = 0.55f;
}

void HostigamientoRasante::iniciar(ModeloAereo nuevoModelo, sf::Vector2f entrada, bool haciaDerecha)
{
    *this = HostigamientoRasante{};
    modelo = nuevoModelo;
    sentido = haciaDerecha ? 1.f : -1.f;
    centro = {entrada.x, std::clamp(entrada.y, alturaDelSuelo + 2.f, alturaDelSuelo + 5.4f)};
    rapidez = perfilAereo(modelo).rapidez;
    inclinacion = haciaDerecha ? 0.f : 180.f;
}

sf::Vector2f HostigamientoRasante::boca() const
{
    const float nariz = perfilAereo(modelo).tamanoDeColision.x * 0.5f;
    return centro + sf::Vector2f{nariz, -0.12f * sentido}.rotatedBy(sf::degrees(inclinacion));
}

float HostigamientoRasante::aviso() const
{
    return fase == Fase::Avisar ? 1.f - 0.9f * espera / duracionDelAviso : 0.f;
}

void HostigamientoRasante::mover(float paso, const Pucara& pucara, bool jugadorBajo)
{
    const bool lynx = modelo == ModeloAereo::Lynx;
    const float velocidadBase = perfilAereo(modelo).rapidez;
    float velocidadBuscada = velocidadBase;
    float altura = 3.6f;
    if (jugadorBajo)
        altura = std::clamp(pucara.posicion().y - alturaDelSuelo + 0.65f, 1.9f, 4.1f);
    if (lynx)
    {
        // El Lynx acelera al iniciar la ráfaga. El Gazelle cambia de altura durante toda la pasada.
        if (fase == Fase::Rafaga)
            velocidadBuscada = velocidadBase * 2.1f;
    }
    else
        altura += 1.15f * std::sin(2.6f * edad);
    if (edad >= ventanaDeHostigamiento)
    {
        velocidadBuscada = velocidadBase * 2.25f;
        altura = 5.4f;
    }
    rapidez += std::clamp(velocidadBuscada - rapidez, -3.5f * paso, 9.f * paso);
    const float ascenso = std::clamp((alturaDelSuelo + altura - centro.y) * 3.3f, -4.f, 4.f);
    centro += sf::Vector2f{sentido * rapidez, ascenso} * paso;
    inclinacion = sf::Vector2f{sentido * rapidez, ascenso * 0.35f}.angle().asDegrees();
}

std::optional<sf::Vector2f> HostigamientoRasante::actualizar(float paso, const Pucara& pucara,
                                                             const sf::FloatRect& vista, bool permitirFuego)
{
    edad += paso;
    const bool jugadorBajo = pucara.enVuelo() && pucara.posicion().y <= alturaDelSuelo + alturaDeContacto;
    mover(paso, pucara, jugadorBajo);
    espera = std::max(0.f, espera - paso);
    const auto origen = boca();
    const auto delta = pucara.posicion() - origen;
    if (!permitirFuego || !jugadorBajo || edad >= ventanaDeHostigamiento || !vista.contains(centro)
        || !vista.contains(origen) || !vista.contains(pucara.posicion()) || delta.x * sentido < 1.2f
        || delta.lengthSquared() > 19.f * 19.f)
    {
        if (fase != Fase::Buscar)
        {
            fase = Fase::Buscar;
            espera = 0.f;
            tirosPendientes = 0;
        }
        return std::nullopt;
    }
    if (espera > 0.f)
        return std::nullopt;

    const bool lynx = modelo == ModeloAereo::Lynx;
    if (fase == Fase::Buscar)
    {
        // Fijar el rumbo al encender el aviso permite esquivar los rombos con un cambio de altura.
        direccionDeTiro = delta.normalized();
        fase = Fase::Avisar;
        espera = duracionDelAviso;
        tirosPendientes = lynx ? 3 : 2;
        return std::nullopt;
    }
    // Tres rombos siguen una misma línea en el Lynx. Los dos del Gazelle se abren alrededor de ella.
    const float apertura = lynx ? 0.f : (tirosPendientes == 2 ? 9.f : -9.f) * sentido;
    const auto tiro = direccionDeTiro.rotatedBy(sf::degrees(apertura)) * (lynx ? 11.5f : 9.f);
    --tirosPendientes;
    fase = tirosPendientes == 0 ? Fase::Buscar : Fase::Rafaga;
    espera = tirosPendientes == 0 ? 1.55f : (lynx ? 0.15f : 0.23f);
    return tiro;
}
