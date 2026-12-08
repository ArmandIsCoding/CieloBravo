#include "VistaDelDuelo.h"
#include "Dibujo.h"

#include <algorithm>
#include <cmath>

namespace
{
const sf::Color laca{197, 59, 50};
const sf::Color marfil{255, 227, 167};
const sf::Color tinta{32, 37, 54};
const sf::Color ambar{255, 201, 102};

// Las marcas de pintura se especifican en los píxeles del sprite original.
template <std::size_t N>
void poligono(sf::RenderTarget& destino, const sf::Transform& transformacion, sf::Color color,
              const sf::Vector2f (&puntos)[N])
{
    std::array<sf::Vertex, N> vertices;
    for (std::size_t i = 0; i < N; ++i)
        vertices[i] = {puntos[i], color};
    destino.draw(vertices.data(), vertices.size(), sf::PrimitiveType::TriangleFan, transformacion);
}

sf::Transform sobreSprite(sf::Vector2f centro, float rumbo, sf::Vector2f escala, Imagen imagen,
                          sf::Vector2f pixeles)
{
    const float unidad = Dibujo::medida(imagen).x / pixeles.x;
    sf::Transform transformacion;
    return transformacion.translate({centro.x, -centro.y}).rotate(sf::degrees(-rumbo))
                         .scale(escala * unidad).translate(-pixeles / 2.f);
}

void apuntarCorredor(sf::RenderTarget& destino, sf::Vector2f boca, sf::Vector2f direccion, float avance)
{
    sf::Transform rayo;
    rayo.translate({boca.x, -boca.y}).rotate(-direccion.angle());
    const float largo = 1.8f + 1.4f * avance;
    // Dos segmentos color ámbar en cada borde dejan visible la calle desde el aviso.
    for (float inicio : {0.35f, 0.70f})
    {
        const float x = inicio * largo;
        const float fin = x + 0.21f * largo;
        poligono(destino, rayo, tinta, {{x, -0.10f}, {fin, -0.08f}, {fin, 0.08f}, {x, 0.10f}});
        poligono(destino, rayo, ambar, {{x, -0.055f}, {fin, -0.045f}, {fin, 0.045f}, {x, 0.055f}});
    }
}

void avisoEnLaBoca(sf::RenderTarget& destino, sf::Vector2f boca, float avance)
{
    const float radio = 0.65f - 0.41f * std::clamp(avance, 0.f, 1.f);
    sf::CircleShape anillo(radio, 16);
    anillo.setOrigin({radio, radio});
    anillo.setPosition({boca.x, -boca.y});
    anillo.setFillColor(sf::Color::Transparent);
    anillo.setOutlineColor(tinta);
    anillo.setOutlineThickness(0.14f);
    destino.draw(anillo);
    anillo.setOutlineColor(ambar);
    anillo.setOutlineThickness(0.08f);
    destino.draw(anillo);
}
}

void VistaDelDuelo::rival(Dibujo& dibujo, sf::Vector2f centro, float rumboGrados,
                          sf::Vector2f boca, float aviso, float destello)
{
    dibujo.aeronave(ModeloAereo::SeaHarrier, centro, rumboGrados, 0.f, destello, true);
    if (aviso >= 0.f)
        avisoEnLaBoca(dibujo.superficie(), boca, aviso);
}

void VistaDelDuelo::tanque(Dibujo& dibujo, sf::Vector2f centro, bool haciaDerecha, sf::Vector2f boca,
                           float aviso, const std::array<sf::Vector2f, 2>& bordesDelCorredor)
{
    const sf::Vector2f escala{haciaDerecha ? -1.f : 1.f, 1.f};
    dibujo.sprite(Imagen::TanqueIngles, centro, 0.f, escala);
    const auto pintura = sobreSprite(centro, 0.f, escala, Imagen::TanqueIngles, {640.f, 244.f});
    auto& destino = dibujo.superficie();
    poligono(destino, pintura, laca, {{316, 159}, {396, 159}, {396, 188}, {316, 188}});
    poligono(destino, pintura, marfil, {{326, 186}, {344, 161}, {355, 161}, {337, 186}});
    poligono(destino, pintura, marfil, {{354, 186}, {372, 161}, {383, 161}, {365, 186}});
    poligono(destino, pintura, laca, {{484, 102}, {525, 102}, {525, 114}, {484, 114}});
    if (aviso >= 0.f)
    {
        for (auto direccion : bordesDelCorredor)
            apuntarCorredor(destino, boca, direccion, std::clamp(aviso, 0.f, 1.f));
        avisoEnLaBoca(destino, boca, aviso);
    }
}

void VistaDelDuelo::indicador(sf::RenderTarget& destino, sf::Vector2f centroRival, sf::Vector2f centroCamara,
                              sf::Vector2f tamanoVista, sf::FloatRect placaTablero)
{
    const auto delta = centroRival - centroCamara;
    if (std::abs(delta.x) <= tamanoVista.x * 0.5f && std::abs(delta.y) <= tamanoVista.y * 0.5f)
        return;

    const auto& hud = destino.getView();
    const auto pantalla = hud.getSize();
    constexpr float margen = 13.f;
    const auto radio = pantalla * 0.5f - sf::Vector2f{margen, margen};
    if (radio.x <= 0.f || radio.y <= 0.f)
        return;
    const sf::Vector2f direccion{delta.x * pantalla.x / tamanoVista.x, -delta.y * pantalla.y / tamanoVista.y};
    const float hastaElBorde = std::max(std::abs(direccion.x) / radio.x, std::abs(direccion.y) / radio.y);
    auto centro = hud.getCenter() + direccion / hastaElBorde;

    // Cuando la esquina superior izquierda queda ocupada, deslizamos la marca por su mismo borde.
    const auto reserva = sf::FloatRect(placaTablero.position - sf::Vector2f{margen, margen},
                                       placaTablero.size + sf::Vector2f{2.f * margen, 2.f * margen});
    if (reserva.contains(centro))
    {
        if (std::abs(direccion.x) / radio.x > std::abs(direccion.y) / radio.y)
            centro.y = reserva.position.y + reserva.size.y;
        else
            centro.x = reserva.position.x + reserva.size.x;
        if (centro.x > hud.getCenter().x + radio.x || centro.y > hud.getCenter().y + radio.y)
            return;
    }
    sf::Transform marca;
    marca.translate(centro).rotate(direccion.angle());
    poligono(destino, marca, tinta, {{11, 0}, {-5, -8}, {-2, 0}});
    poligono(destino, marca, tinta, {{11, 0}, {-2, 0}, {-5, 8}});
    poligono(destino, marca, laca, {{8, 0}, {-3, -6}, {0, 0}});
    poligono(destino, marca, laca, {{8, 0}, {0, 0}, {-3, 6}});
    poligono(destino, marca, marfil, {{6, 0}, {0, -2}, {1, 0}, {0, 2}});
    poligono(destino, marca, marfil, {{-4, 0}, {-8, -3}, {-7, 0}, {-8, 3}});
}
