#include "TanqueDeDuelo.h"
#include "Dibujo.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float duracionAviso = 0.80f;
constexpr float entreAbanicos = 0.57f;
constexpr float respiro = 3.4f;
constexpr float rapidezDeTiro = 6.8f;
// Los dos primeros rayos enmarcan el mismo hueco en las dos oleadas.
constexpr std::array<float, 5> angulos{2.f, 36.f, 48.f, 60.f, 72.f};
}

void TanqueDeDuelo::desplegar(float x)
{
    centro = {x, alturaDelSuelo + Dibujo::medida(Imagen::TanqueIngles).y * 0.5f};
    resistencia = 3;
    derecha = false;
    fase = Fase::Listo;
    espera = 0.f;
}

sf::Vector2f TanqueDeDuelo::bocaEn(sf::Vector2f centroTanque, bool miraALaDerecha)
{
    // En la lámina de 640 x 244, la boca está en (14, 117) con el tanque de perfil izquierdo.
    return centroTanque + sf::Vector2f{miraALaDerecha ? 1.31f : -1.31f, 0.021f};
}

sf::FloatRect TanqueDeDuelo::caja() const
{
    const sf::Vector2f tamano{2.03f, 0.83f};
    const sf::Vector2f desplazamiento{derecha ? -0.32f : 0.32f, -0.07f};
    return {centro + desplazamiento - tamano * 0.5f, tamano};
}

void TanqueDeDuelo::recibirImpacto(int danio)
{
    resistencia = std::max(0, resistencia - std::max(0, danio));
}

sf::Vector2f TanqueDeDuelo::direccion(float grados) const
{
    const float radianes = sf::degrees(grados).asRadians();
    const float x = std::cos(radianes);
    return {derecha ? x : -x, std::sin(radianes)};
}

std::array<sf::Vector2f, 2> TanqueDeDuelo::bordesDelCorredor() const
{
    return {direccion(angulos[0]), direccion(angulos[1])};
}

float TanqueDeDuelo::aviso() const
{
    if (!presente() || (fase != Fase::Aviso && fase != Fase::EntreAbanicos))
        return 0.f;
    const float duracion = fase == Fase::Aviso ? duracionAviso : entreAbanicos;
    return 0.08f + 0.92f * std::clamp(1.f - espera / duracion, 0.f, 1.f);
}

std::optional<std::array<sf::Vector2f, 5>> TanqueDeDuelo::actualizar(float paso, sf::Vector2f jugador, bool habilitado)
{
    if (!presente())
        return std::nullopt;
    if (fase == Fase::Descanso)
    {
        espera -= paso;
        if (espera > 0.00001f)
            return std::nullopt;
        fase = Fase::Listo;
    }
    if (!habilitado)
    {
        fase = Fase::Listo;
        return std::nullopt;
    }
    if (fase == Fase::Listo)
    {
        const auto distancia = jugador - centro;
        if (std::abs(distancia.x) < 5.f || std::abs(distancia.x) > 28.f || distancia.y > 20.f)
            return std::nullopt;
        derecha = distancia.x > 0.f;
        fase = Fase::Aviso;
        espera = duracionAviso;
        return std::nullopt;
    }

    espera -= paso;
    if (espera > 0.00001f)
        return std::nullopt;

    std::array<sf::Vector2f, 5> velocidades;
    for (std::size_t i = 0; i < angulos.size(); ++i)
        velocidades[i] = direccion(angulos[i]) * rapidezDeTiro;

    fase = fase == Fase::Aviso ? Fase::EntreAbanicos : Fase::Descanso;
    espera = fase == Fase::EntreAbanicos ? entreAbanicos : respiro;
    return velocidades;
}
