#include "HelicopteroDeRescate.h"
#include "ConvoyEvacuacion.h"
#include "Dibujo.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float duracionDelAviso = 1.65f;
constexpr sf::Color oscuro{21, 48, 60};
constexpr sf::Color celeste{104, 239, 238};

void placa(sf::RenderTarget& destino, sf::Vector2f centro, sf::Vector2f medidas, sf::Color color)
{
    sf::RectangleShape rectangulo(medidas);
    rectangulo.setPosition(centro - medidas * 0.5f);
    rectangulo.setFillColor(color);
    destino.draw(rectangulo);
}

void cable(sf::RenderTarget& destino, sf::Vector2f a, sf::Vector2f b)
{
    const sf::Vector2f borde{0.022f, 0.f};
    const sf::Vertex linea[]{{a - borde, oscuro}, {a + borde, sf::Color::White},
                             {b - borde, oscuro}, {b + borde, sf::Color::White}};
    destino.draw(linea, 4, sf::PrimitiveType::TriangleStrip);
}

void cajaDeSuministros(sf::RenderTarget& destino, sf::Vector2f pos)
{
    placa(destino, pos, {0.66f, 0.51f}, oscuro);
    placa(destino, pos, {0.58f, 0.43f}, {36, 129, 146});
    placa(destino, pos - sf::Vector2f{0.f, 0.18f}, {0.58f, 0.07f}, celeste);
    for (float x : {-0.21f, 0.21f})
        placa(destino, pos + sf::Vector2f{x, 0.f}, {0.06f, 0.43f}, {251, 181, 86});
    placa(destino, pos, {0.26f, 0.09f}, sf::Color::White);
    placa(destino, pos, {0.09f, 0.26f}, sf::Color::White);
}
}

bool HelicopteroDeRescate::actualizar(float paso, ConvoyEvacuacion& convoy)
{
    tiempo += paso;
    const float cabeza = convoy.cabezaX();
    const auto& vehiculos = convoy.vehiculos();
    const auto nuevoTramo = RutaDeEvacuacion::tramo(cabeza);
    if (nuevoTramo != tramo)
    {
        tramo = nuevoTramo;
        // Sólo se consume la carga del tramo en que termina la entrega.
        if (apoyo.fase == FaseDeRescate::SinCarga || apoyo.fase == FaseDeRescate::Entregado)
            apoyo = {};
    }
    if (apoyo.fase == FaseDeRescate::Entregado)
    {
        aviso -= paso;
        apoyo.cable = std::max(0.f, apoyo.cable - 2.3f * paso);
        if (aviso <= 0.f)
            apoyo.fase = FaseDeRescate::SinCarga;
    }
    if ((apoyo.fase == FaseDeRescate::Acercamiento || apoyo.fase == FaseDeRescate::Descarga)
        && !vehiculos[apoyo.vehiculo].activo())
        apoyo = {};

    // Puede cambiar de destinatario durante la aproximación. Una vez que baja
    // la caja, mantiene el cable sobre ese techo mientras siga en marcha.
    if (apoyo.fase == FaseDeRescate::Disponible || apoyo.fase == FaseDeRescate::Acercamiento)
    {
        int menor = ConvoyEvacuacion::integridadMaxima;
        for (std::size_t i = 0; i < vehiculos.size(); ++i)
        {
            if (vehiculos[i].activo() && vehiculos[i].integridad < menor)
            {
                menor = vehiculos[i].integridad;
                apoyo = {FaseDeRescate::Acercamiento, i};
            }
        }
    }

    // El vuelo se calcula con respecto a la columna para igualar su marcha
    // durante la descarga, incluso si el Pucará se aleja de la ruta.
    // Conserva altura sobre el vuelo de crucero del Pucará y espera a recoger
    // el cable antes de volver a la retaguardia.
    const bool asistencia = apoyo.fase == FaseDeRescate::Acercamiento || apoyo.cable > 0.f;
    const sf::Vector2f destino = asistencia
        ? sf::Vector2f{vehiculos[apoyo.vehiculo].centro.x - cabeza, 6.65f + 0.06f * std::sin(3.f * tiempo)}
        : sf::Vector2f{-8.2f + 1.55f * std::sin(0.65f * tiempo), 7.75f + 0.35f * std::sin(1.3f * tiempo)};
    const auto diferencia = destino - desfase;
    const float velocidad = std::clamp(3.f * diferencia.x, -5.5f, 6.5f);
    desfase.x += paso * velocidad;
    desfase.y += paso * std::clamp(2.8f * diferencia.y, -2.35f, 2.5f);
    centro = {cabeza + desfase.x, alturaDelSuelo + desfase.y};
    const float angulo = -1.5f - velocidad + 0.85f * std::sin(tiempo * 2.1f);
    inclinacion = std::lerp(inclinacion, angulo, 1.f - std::exp(-7.f * paso));

    if (apoyo.fase == FaseDeRescate::Acercamiento && diferencia.lengthSquared() < 0.18f * 0.18f)
        apoyo.fase = FaseDeRescate::Descarga;
    if (apoyo.fase != FaseDeRescate::Descarga)
        return false;
    apoyo.cable = std::min(1.f, apoyo.cable + paso / 1.65f);
    if (apoyo.cable < 1.f)
        return false;
    if (!convoy.recibirSuministros(apoyo.vehiculo))
    {
        apoyo = {};
        return false;
    }
    apoyo.fase = FaseDeRescate::Entregado;
    aviso = duracionDelAviso;
    return true;
}

void HelicopteroDeRescate::dibujar(Dibujo& dibujo, const ConvoyEvacuacion& convoy) const
{
    auto& destino = dibujo.superficie();
    const sf::Vector2f anclaje{centro.x, -centro.y + 0.35f};
    const auto& vehiculo = convoy.vehiculos()[apoyo.vehiculo];
    const auto& chasis = chasisDelConvoy[apoyo.vehiculo];
    const float techo = -alturaDelSuelo - chasis.alto * chasis.escala;

    if (apoyo.cable > 0.f)
    {
        const float oscilacion = 0.14f * std::sin(5.f * tiempo) * (1.f - apoyo.cable);
        const sf::Vector2f gancho{anclaje.x + oscilacion, std::lerp(anclaje.y, techo - 0.80f, apoyo.cable)};
        cable(destino, anclaje, gancho);
        if (apoyo.fase == FaseDeRescate::Descarga)
        {
            cable(destino, gancho, gancho + sf::Vector2f{-0.24f, 0.32f});
            cable(destino, gancho, gancho + sf::Vector2f{0.24f, 0.32f});
            cajaDeSuministros(destino, gancho + sf::Vector2f{0.f, 0.54f});
        }
    }
    dibujo.helicopteroDeRescate(centro, inclinacion, tiempo);
    if (apoyo.fase == FaseDeRescate::Entregado && vehiculo.activo())
    {
        const float vida = aviso / duracionDelAviso;
        const sf::Vector2f punto{vehiculo.centro.x, techo - 0.74f - 0.9f * (1.f - vida)};
        const auto alfa = static_cast<std::uint8_t>(255.f * std::clamp(vida * 3.f, 0.f, 1.f));
        const sf::Color luz(127, 255, 194, alfa);
        placa(destino, punto, {0.85f, 0.55f}, {21, 48, 60, alfa});
        placa(destino, punto - sf::Vector2f{0.13f, 0.f}, {0.3f, 0.09f}, luz);
        placa(destino, punto - sf::Vector2f{0.13f, 0.f}, {0.09f, 0.3f}, luz);
        placa(destino, punto + sf::Vector2f{0.2f, 0.f}, {0.1f, 0.35f}, luz);
        placa(destino, punto + sf::Vector2f{0.15f, -0.12f}, {0.13f, 0.09f}, luz);
    }
}
