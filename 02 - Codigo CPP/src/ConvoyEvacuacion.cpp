#include "ConvoyEvacuacion.h"

#include "Dibujo.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <vector>

namespace
{
constexpr float inicio = -10.f;
constexpr float separacion = 4.6f;
// Las cajas del encuentro conservan la superficie de los tres vehículos originales.
constexpr std::array<sf::Vector2f, ConvoyEvacuacion::cantidad> semiextensiones{{
    {43.f * 0.041f, 17.f * 0.041f},
    {45.f * 0.041f, 19.f * 0.041f},
    {38.f * 0.041f, 16.f * 0.041f}
}};

void rectangulo(std::vector<sf::Vertex>& dibujo, sf::Vector2f esquina, sf::Vector2f medida, sf::Color color)
{
    const sf::Vector2f superior{esquina.x, esquina.y - medida.y};
    const sf::Vector2f inferiorDerecha{esquina.x + medida.x, esquina.y};
    const sf::Vector2f superiorDerecha{inferiorDerecha.x, superior.y};
    dibujo.insert(dibujo.end(), {
        {esquina, color}, {superior, color}, {superiorDerecha, color},
        {esquina, color}, {superiorDerecha, color}, {inferiorDerecha, color}
    });
}

void manchaSuave(sf::RenderTarget& destino, sf::Vector2f centro, sf::Vector2f radios, sf::Color color)
{
    constexpr int lados = 12;
    std::array<sf::Vertex, lados + 2> vertices{};
    vertices[0] = {centro, color};
    color.a = 0;
    for (int i = 0; i <= lados; ++i)
    {
        const float angulo = i * (2.f * std::numbers::pi_v<float> / lados);
        vertices[i + 1] = {centro + sf::Vector2f{std::cos(angulo) * radios.x, std::sin(angulo) * radios.y}, color};
    }
    destino.draw(vertices.data(), vertices.size(), sf::PrimitiveType::TriangleFan);
}

void levantarRipio(sf::RenderTarget& destino, float ruedaTrasera, float radio, float avance)
{
    constexpr float recorrido = 2.6f;
    constexpr int cantidad = 6;
    const float suelo = -alturaDelSuelo;
    for (int i = 0; i < cantidad; ++i)
    {
        // Las bocanadas quedan en la huella de la rueda, también al mover la cámara.
        const float fase = ruedaTrasera / recorrido + static_cast<float>(i) / cantidad;
        const float edad = fase - std::floor(fase);
        const float distancia = edad * recorrido;
        if (distancia > avance)
            continue;
        const float peso = std::min(1.f, edad * 10.f) * (1.f - edad);
        const float altura = (0.36f + 0.14f * std::sin(4.f * i)) * edad;
        const float x = ruedaTrasera - 0.7f * radio - distancia;
        manchaSuave(destino, {x, suelo - 0.05f - altura},
                    {0.18f + 0.62f * edad, 0.09f + 0.3f * edad},
                    {239, 189, 123, static_cast<std::uint8_t>(162.f * peso)});

        if (i % 2 == 0)
        {
            const float salto = 4.f * edad * (1.f - edad);
            const sf::Vector2f punto{x - 0.4f * edad, suelo - (0.32f + 0.06f * i) * salto};
            const sf::Color tierra(126, 76, 43, static_cast<std::uint8_t>(225.f * peso));
            const sf::Vertex piedra[]{{punto, tierra}, {punto + sf::Vector2f{0.025f, -0.045f}, tierra},
                                      {punto + sf::Vector2f{0.07f, 0.008f}, tierra}};
            destino.draw(piedra, 3, sf::PrimitiveType::Triangles);
        }
    }
}

void dibujarVehiculo(Dibujo& dibujo, const ConvoyEvacuacion::Vehiculo& vehiculo, std::size_t modelo)
{
    auto& destino = dibujo.superficie();
    const float x = vehiculo.centro.x;
    const float suelo = -alturaDelSuelo;
    const float mitadDelAncho = semiextensiones[modelo].x;
    const auto& chasis = chasisDelConvoy[modelo];
    const float avance = vehiculo.rodaje.recorrido;
    const bool averiado = vehiculo.integridad == 0;
    manchaSuave(destino, {x, suelo - 0.01f}, {mitadDelAncho * 1.06f, 0.16f}, {44, 30, 21, 173});
    const float radio = chasis.radio * chasis.escala;
    for (std::size_t eje = 0; eje < chasis.ejes.size(); ++eje)
        manchaSuave(destino, {x + chasis.desplazamientoX(eje), suelo}, {radio * 1.18f, 0.075f}, {30, 21, 16, 218});

    if (!averiado && avance > 0.f)
        levantarRipio(destino, x + chasis.desplazamientoX(0), radio, avance);

    dibujo.vehiculoDeEvacuacion(modelo, {x, alturaDelSuelo}, vehiculo.rodaje, averiado, vehiculo.destello);
    if (!averiado)
    {
        constexpr float ancho = 1.04f;
        constexpr float paso = ancho / ConvoyEvacuacion::integridadMaxima;
        const sf::Vector2f origen{x - ancho * 0.5f, suelo - chasis.alto * chasis.escala - 0.16f};
        std::vector<sf::Vertex> barra;
        barra.reserve(6 * (ConvoyEvacuacion::integridadMaxima + 1));
        rectangulo(barra, origen - sf::Vector2f{0.04f, -0.025f}, {ancho + 0.08f, 0.145f}, {29, 38, 41, 192});
        const auto color = vehiculo.integridad == 1 ? sf::Color(245, 133, 105) : sf::Color(172, 227, 202);
        for (int i = 0; i < ConvoyEvacuacion::integridadMaxima; ++i)
            rectangulo(barra, origen + sf::Vector2f{i * paso, 0.f}, {paso - 0.045f, 0.09f},
                       i < vehiculo.integridad ? color : sf::Color(88, 100, 95));
        destino.draw(barra.data(), barra.size(), sf::PrimitiveType::Triangles);
    }
}

}

void RodajeDelConvoy::actualizar(const Chasis& chasis, float x, float paso, bool averiado)
{
    // Cada eje recorre el mismo perfil de ripio. El vehículo que viene detrás
    // reacciona al mismo bache cuando llega, independientemente de la cámara.
    for (std::size_t eje = 0; eje < altura.size(); ++eje)
    {
        const float punto = x + chasis.desplazamientoX(eje);
        const float ripio = 0.54f * std::sin(2.15f * punto + 0.7f * std::sin(0.56f * punto))
                          + 0.32f * std::sin(3.51f * punto + 1.9f) + 0.16f * std::sin(6.7f * punto);
        const float objetivo = chasis.recorridoSuspension * (averiado ? -0.75f : ripio * std::min(recorrido, 1.f));
        const float frecuencia = chasis.frecuenciaAngular;
        const float aceleracion = frecuencia * frecuencia * (objetivo - altura[eje]) - frecuencia * velocidad[eje];
        velocidad[eje] += aceleracion * paso;
        altura[eje] = std::clamp(altura[eje] + velocidad[eje] * paso, -chasis.recorridoSuspension, chasis.recorridoSuspension);
    }
}

void RodajeDelConvoy::sacudir()
{
    velocidad[0] += 48.f;
    velocidad[1] -= 96.f;
}

ConvoyEvacuacion::ConvoyEvacuacion(float finX, float rapidez)
    : meta(std::max(inicio + 1.f, finX)), velocidad(std::max(0.f, rapidez))
{
    for (std::size_t i = 0; i < unidades.size(); ++i)
    {
        const auto centro = sf::Vector2f{inicio - static_cast<float>(i) * separacion, alturaDelSuelo + semiextension(i).y};
        unidades[i].centro = unidades[i].centroAnterior = centro;
    }
}

sf::Vector2f ConvoyEvacuacion::semiextension(std::size_t indice)
{
    return semiextensiones[indice];
}

void ConvoyEvacuacion::actualizar(float paso)
{
    avance = std::min(avance + paso * velocidad, meta - inicio + (cantidad - 1) * separacion);
    for (std::size_t i = 0; i < unidades.size(); ++i)
    {
        auto& unidad = unidades[i];
        unidad.centroAnterior = unidad.centro;
        unidad.destello = std::max(0.f, unidad.destello - paso);
        if (unidad.activo())
        {
            const float desfase = static_cast<float>(i) * separacion;
            unidad.llego = avance >= meta - inicio + desfase;
            unidad.centro.x = unidad.llego ? meta : inicio + avance - desfase;
            unidad.rodaje.recorrido = unidad.centro.x - (inicio - desfase);
        }
        if (!unidad.llego)
            unidad.rodaje.actualizar(chasisDelConvoy[i], unidad.centro.x, paso, unidad.integridad == 0);
    }
}

bool ConvoyEvacuacion::aplicarImpacto(std::size_t indice, int dano)
{
    if (indice >= unidades.size() || !unidades[indice].activo() || dano <= 0)
        return false;
    auto& unidad = unidades[indice];
    unidad.integridad = std::max(0, unidad.integridad - dano);
    unidad.destello = 0.24f;
    unidad.rodaje.sacudir();
    return true;
}

bool ConvoyEvacuacion::recibirSuministros(std::size_t indice)
{
    if (indice >= unidades.size() || !unidades[indice].activo() || unidades[indice].integridad >= integridadMaxima)
        return false;
    ++unidades[indice].integridad;
    return true;
}

int ConvoyEvacuacion::llegados() const
{
    return static_cast<int>(std::ranges::count(unidades, true, &Vehiculo::llego));
}

int ConvoyEvacuacion::posibles() const
{
    return static_cast<int>(std::ranges::count_if(unidades, [](const Vehiculo& unidad) { return unidad.integridad > 0; }));
}

float ConvoyEvacuacion::progreso() const
{
    return (cabezaX() - inicio) / (meta - inicio);
}

float ConvoyEvacuacion::cabezaX() const
{
    return std::min(meta, inicio + avance);
}

void ConvoyEvacuacion::dibujar(Dibujo& dibujo) const
{
    auto& destino = dibujo.superficie();
    const auto& vista = destino.getView();
    if (std::abs(meta - vista.getCenter().x) < vista.getSize().x / 2.f + 3.f)
    {
        std::vector<sf::Vertex> cartel;
        const float suelo = -alturaDelSuelo;
        const sf::Color madera(107, 78, 47);
        rectangulo(cartel, {meta - 0.08f, suelo}, {0.16f, 2.67f}, madera);
        rectangulo(cartel, {meta, suelo - 2.09f}, {1.26f, 0.58f}, {35, 77, 82});
        for (int fila = 0; fila < 2; ++fila)
            for (int columna = 0; columna < 5; ++columna)
                if ((fila + columna) % 2 == 0)
                    rectangulo(cartel, {meta + 0.10f + 0.21f * columna, suelo - 2.17f - 0.21f * fila},
                               {0.21f, 0.21f}, {167, 229, 198});
        destino.draw(cartel.data(), cartel.size(), sf::PrimitiveType::Triangles);
    }
    for (std::size_t i = 0; i < unidades.size(); ++i)
        if (!unidades[i].llego)
            dibujarVehiculo(dibujo, unidades[i], i);
}
