#include "Polvareda.h"
#include "Dibujo.h"
#include "Pucara.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace
{
constexpr float alturaDeRasante = 4.f;
constexpr std::array tonos{sf::Color(236, 197, 150), sf::Color(206, 157, 116), sf::Color(246, 214, 165)};
// Silueta de una bocanada apoyada en el suelo, con lóbulos desiguales en la cresta.
constexpr sf::Vector2f contorno[] = {
    {-1.f, 0.16f}, {-0.88f, 0.53f}, {-0.55f, 0.63f}, {-0.44f, 0.85f},
    {-0.1f, 0.94f}, {0.16f, 0.81f}, {0.30f, 0.96f}, {0.56f, 1.f},
    {0.78f, 0.82f}, {0.8f, 0.52f}, {1.f, 0.34f}, {0.93f, 0.10f}, {0.36f, 0.f}, {-0.5f, 0.f}
};
}

void Polvareda::actualizar(float paso, const Pucara& pucara)
{
    for (auto& nube : nubes)
    {
        nube.edad += paso;
        nube.posicion += nube.velocidad * paso;
    }
    std::erase_if(nubes, [](const Bocanada& nube) { return nube.edad >= nube.duracion; });

    const float altura = pucara.posicion().y - alturaDelSuelo;
    const float velocidadX = pucara.velocidad().x;
    const float avance = std::abs(velocidadX);
    if (!pucara.enVuelo() || altura >= alturaDeRasante || avance < 1.f)
    {
        emision = 0.f;
        return;
    }

    const float cercania = std::clamp(1.f - altura / alturaDeRasante, 0.f, 1.f);
    const float intensidad = cercania * std::min(avance / Pucara::velocidadDeCrucero, 1.5f);
    // Sembramos por distancia recorrida. Cada nube queda en el tramo de tierra que la originó.
    emision += avance * paso * cercania * 2.8f;
    std::uniform_real_distribution<float> azar(0.f, 1.f);
    while (emision >= 1.f)
    {
        emision -= 1.f;
        const float sentido = std::copysign(1.f, velocidadX);
        const float x = pucara.posicion().x - sentido * (0.45f + azar(variacion) * 0.9f);
        const sf::Vector2f deriva{-sentido * (0.45f + azar(variacion) * 0.85f), 0.16f + azar(variacion) * 0.46f};
        const float duracion = 0.55f + 0.48f * intensidad + azar(variacion) * 0.4f;
        const float radio = (0.79f + 0.69f * intensidad) * (0.8f + azar(variacion) * 0.5f);
        nubes.push_back({{x, alturaDelSuelo}, deriva, 0.f, duracion, radio, intensidad,
                         tonos[variacion() % tonos.size()]});
    }
}

void Polvareda::dibujar(sf::RenderTarget& destino)
{
    vertices.clear();
    for (const auto& nube : nubes)
    {
        const float fase = nube.edad / nube.duracion;
        const float entrada = std::min(1.f, nube.edad / 0.1f);
        const float alfa = std::min(210.f, 100.f + 85.f * nube.intensidad) * entrada * (1.f - fase);
        auto color = nube.color;
        color.a = static_cast<std::uint8_t>(alfa);
        const sf::Color borde(color.r, color.g, color.b, static_cast<std::uint8_t>(alfa * 0.07f));
        const float ancho = std::copysign(nube.radio * (0.3f + 1.4f * fase), nube.velocidad.x);
        const float alto = nube.radio * (0.19f + 1.06f * fase);
        auto proyectar = [&](sf::Vector2f punto) {
            return sf::Vector2f{nube.posicion.x + punto.x * ancho, -nube.posicion.y - punto.y * alto};
        };
        const sf::Vertex centro{proyectar({0.f, 0.42f}), color};
        auto interior = [&](sf::Vertex extremo) {
            return sf::Vertex{centro.position + 0.54f * (extremo.position - centro.position), color};
        };
        sf::Vertex anterior{proyectar(contorno[std::size(contorno) - 1]), borde};
        auto interiorAnterior = interior(anterior);
        for (auto punto : contorno)
        {
            sf::Vertex actual{proyectar(punto), borde};
            auto interiorActual = interior(actual);
            vertices.insert(vertices.end(), {centro, interiorAnterior, interiorActual,
                interiorAnterior, anterior, actual, interiorAnterior, actual, interiorActual});
            anterior = actual;
            interiorAnterior = interiorActual;
        }
        // Algunos granos saltan por encima del polvo fresco y vuelven a la banquina.
        if (fase < 0.65f)
        {
            const float faseGrano = fase / 0.65f;
            const float salto = 4.f * faseGrano * (1.f - faseGrano);
            const sf::Vector2f grano{nube.posicion.x + ancho * 0.6f,
                                      -alturaDelSuelo - salto * nube.radio * 0.78f};
            const sf::Color tierra(155, 109, 76, static_cast<std::uint8_t>(alfa * 0.85f));
            vertices.insert(vertices.end(), {{grano, tierra}, {grano + sf::Vector2f{0.055f, -0.035f}, tierra},
                                             {grano + sf::Vector2f{0.085f, 0.035f}, tierra}});
        }
    }
    if (!vertices.empty())
        destino.draw(vertices.data(), vertices.size(), sf::PrimitiveType::Triangles);
}
