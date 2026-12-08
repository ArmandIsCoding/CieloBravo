#include "Explosiones.h"
#include "Dibujo.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace
{
constexpr float duracion = 1.85f;
constexpr std::size_t maximosSimultaneos = 18;
constexpr sf::Vector2f contorno[] = {{1.f, 0.04f},     {0.85f, 0.40f},   {0.69f, 0.76f},   {0.28f, 0.83f},
                                     {-0.04f, 1.f},    {-0.46f, 0.88f},  {-0.68f, 0.62f},  {-0.94f, 0.49f},
                                     {-1.f, 0.10f},    {-0.93f, -0.34f}, {-0.65f, -0.49f}, {-0.46f, -0.81f},
                                     {-0.11f, -0.95f}, {0.32f, -0.84f},  {0.56f, -0.63f},  {0.88f, -0.49f}};

sf::Color alfa(sf::Color color, float opacidad)
{
    color.a = static_cast<std::uint8_t>(255.f * std::clamp(opacidad, 0.f, 1.f));
    return color;
}

sf::Vector2f enPantalla(sf::Vector2f punto)
{
    return {punto.x, -std::max(punto.y, alturaDelSuelo)};
}

// El borde quebrado y el centro corrido producen caras claras y oscuras dentro
// de cada bocanada. El gradiente y la silueta avanzan juntos entre fotogramas.
void bocanada(std::vector<sf::Vertex>& vertices, sf::Vector2f centro, sf::Vector2f radio, sf::Color luz,
              sf::Color borde)
{
    const sf::Vertex interior{enPantalla(centro + sf::Vector2f{-radio.x * 0.21f, radio.y * 0.28f}), luz};
    auto proyectar = [&](sf::Vector2f punto)
    { return sf::Vertex{enPantalla(centro + punto.componentWiseMul(radio)), borde}; };
    auto anterior = proyectar(contorno[std::size(contorno) - 1]);
    for (const auto punto : contorno)
    {
        const auto siguiente = proyectar(punto);
        vertices.insert(vertices.end(), {interior, anterior, siguiente});
        anterior = siguiente;
    }
}

void onda(std::vector<sf::Vertex>& vertices, sf::Vector2f centro, float edad, float escala)
{
    const float fase = edad / 0.30f;
    if (fase >= 1.f)
        return;
    const float radio = (0.26f + 2.55f * fase) * escala;
    const float grosor = (0.018f + 0.08f * (1.f - fase)) * escala;
    const sf::Color color = alfa({255, 230, 166}, 0.67f * (1.f - fase) * (1.f - fase));
    sf::Vector2f anterior{1.f, 0.f};
    for (int i = 1; i <= 28; ++i)
    {
        const float angulo = 2.f * std::numbers::pi_v<float> * i / 28.f;
        const sf::Vector2f siguiente{std::cos(angulo), std::sin(angulo)};
        const sf::Vertex a{enPantalla(centro + anterior * radio), color};
        const sf::Vertex b{enPantalla(centro + siguiente * radio), color};
        const sf::Vertex c{enPantalla(centro + anterior * (radio - grosor)), color};
        const sf::Vertex d{enPantalla(centro + siguiente * (radio - grosor)), color};
        vertices.insert(vertices.end(), {a, b, c, c, b, d});
        anterior = siguiente;
    }
}
}

void Explosiones::emitir(sf::Vector2f posicion, TipoDeExplosion tipo)
{
    if (activos.size() >= maximosSimultaneos)
        activos.erase(activos.begin());
    const float escala = tipo == TipoDeExplosion::Bomba ? 1.28f : tipo == TipoDeExplosion::Choque ? 1.1f : 0.9f;
    auto& estallido =
        activos.emplace_back(Estallido{posicion, escala, posicion.y < alturaDelSuelo + 0.95f, 0.f, {}, {}});
    std::uniform_real_distribution<float> azar(0.f, 1.f);
    for (std::size_t i = 0; i < estallido.fuego.size(); ++i)
    {
        const float fraccion = (static_cast<float>(i) + azar(variacion) * 0.8f) / estallido.fuego.size();
        const float angulo = fraccion * std::numbers::pi_v<float> * (estallido.sobreTierra ? 1.f : 2.f);
        const sf::Vector2f direccion{std::cos(angulo), std::sin(angulo)};
        estallido.fuego[i] = {direccion * (0.62f + 0.47f * azar(variacion)), 0.40f + 0.31f * azar(variacion),
                              0.12f * azar(variacion)};
    }
    for (auto& velocidad : estallido.chispas)
    {
        const float angulo = azar(variacion) * std::numbers::pi_v<float> * (estallido.sobreTierra ? 1.f : 2.f);
        velocidad = sf::Vector2f{std::cos(angulo), std::sin(angulo)} * (2.4f + 3.8f * azar(variacion));
    }
}

void Explosiones::actualizar(float paso)
{
    for (auto& estallido : activos)
        estallido.edad += paso;
    std::erase_if(activos, [](const Estallido& estallido) { return estallido.edad >= duracion; });
}

void Explosiones::dibujar(Dibujo& dibujo) const
{
    auto& destino = dibujo.superficie();
    vertices.clear();
    const auto vista = destino.getView();
    const auto margen = vista.getSize() / 2.f + sf::Vector2f{7.f, 7.f};
    for (const auto& estallido : activos)
    {
        const auto distancia = enPantalla(estallido.centro) - vista.getCenter();
        if (std::abs(distancia.x) > margen.x || std::abs(distancia.y) > margen.y)
            continue;
        const float tiempo = estallido.edad;
        const float escala = estallido.escala;
        if (estallido.sobreTierra)
        {
            const float polvo = 0.72f * std::min(1.f, tiempo * 10.f) * (1.f - tiempo / duracion);
            for (float lado : {-1.f, 1.f})
                for (int i = 0; i < 3; ++i)
                {
                    const float avance = (1.1f + i * 0.7f) * (1.f - std::exp(-1.9f * tiempo)) * escala;
                    const sf::Vector2f base{estallido.centro.x + lado * avance,
                                            alturaDelSuelo + (0.08f + 0.20f * tiempo) * escala};
                    bocanada(vertices, base, {(0.45f + 0.5f * tiempo) * escala, (0.2f + 0.25f * tiempo) * escala},
                             alfa({222, 180, 130}, polvo), alfa({127, 92, 75}, polvo * 0.24f));
                }
        }
        // Primero el penacho detrás del fuego. Al consumirse éste, el humo sigue ascendiendo.
        for (const auto& lengua : estallido.fuego)
        {
            const float edad = tiempo - lengua.demora;
            if (edad <= 0.f)
                continue;
            const float humo = std::min(1.f, edad * 4.f) * (1.f - tiempo / duracion);
            const float radio = (lengua.radio * 0.61f + 0.48f * edad) * escala;
            const auto centro = estallido.centro + (lengua.salida * (0.2f + 0.95f * std::min(1.f, edad * 2.f)) +
                                                    sf::Vector2f{0.32f * edad * edad, (1.1f + lengua.radio) * edad}) *
                                                       escala;
            bocanada(vertices, centro, {radio, radio * 0.88f}, alfa({125, 112, 105}, humo * 0.9f),
                     alfa({50, 44, 55}, humo * 0.80f));
            const auto cresta = centro + sf::Vector2f{-0.36f, 0.49f} * radio;
            bocanada(vertices, cresta, {radio * 0.57f, radio * 0.50f}, alfa({152, 134, 119}, humo * 0.65f),
                     alfa({89, 78, 80}, humo * 0.18f));
        }
        onda(vertices, estallido.centro, tiempo, escala);
        for (const auto& lengua : estallido.fuego)
        {
            const float fase = (tiempo - lengua.demora) / (0.46f + lengua.radio * 0.25f);
            if (fase <= 0.f || fase >= 1.f)
                continue;
            const float radio = lengua.radio * escala * (0.24f + 1.1f * std::sin(std::numbers::pi_v<float> * fase));
            const auto centro =
                estallido.centro + (lengua.salida * (0.16f + 1.4f * fase) + sf::Vector2f{0.f, 0.77f * fase}) * escala;
            const float calor = 1.f - fase;
            bocanada(vertices, centro, {radio, radio * 1.13f}, alfa({255, 155, 37}, calor + 0.44f),
                     alfa({149, 47, 27}, calor + 0.31f));
            const auto llama = centro + sf::Vector2f{-0.23f, -0.11f} * radio;
            bocanada(vertices, llama, {radio * 0.74f, radio * 0.70f}, alfa({255, 247, 170}, calor + 0.18f),
                     alfa({255, 168, 30}, calor * 0.87f));
            const auto punta = centro + lengua.salida * (0.64f * radio);
            bocanada(vertices, punta, {radio * 0.39f, radio * 0.45f}, alfa({255, 209, 72}, calor + 0.15f),
                     alfa({245, 99, 24}, calor * 0.66f));
        }
        // Las lenguas incandescentes se abren entre las nubes de fuego. Cada una
        // conserva su dirección inicial y se consume desde la punta hacia la base.
        for (std::size_t i = 0; i < estallido.fuego.size(); i += 2)
        {
            const auto& lengua = estallido.fuego[i];
            const float fase = (tiempo - lengua.demora) / 0.46f;
            if (fase <= 0.f || fase >= 1.f)
                continue;
            const float calor = std::sin(std::numbers::pi_v<float> * fase);
            const auto origen =
                estallido.centro + (lengua.salida * (0.24f * fase) + sf::Vector2f{0.f, 0.55f * fase}) * escala;
            const auto largo = (lengua.salida + sf::Vector2f{0.f, 0.43f}) * (1.17f * calor * escala);
            const auto ancho = lengua.salida.perpendicular() * (0.23f * calor * escala);
            const sf::Vertex base{enPantalla(origen - largo * 0.08f), alfa({255, 230, 127}, calor)};
            const sf::Vertex curva{enPantalla(origen + largo * 0.52f - ancho), alfa({255, 221, 96}, calor)};
            const sf::Vertex dorso{enPantalla(origen + largo * 0.34f + ancho * 0.68f), alfa({255, 250, 190}, calor)};
            const sf::Vertex punta{enPantalla(origen + largo), alfa({255, 135, 40}, calor * 0.22f)};
            vertices.insert(vertices.end(), {base, curva, dorso, dorso, curva, punta});
        }
        if (tiempo < 0.16f)
        {
            const float flash = 1.f - tiempo / 0.16f;
            const float radio = (0.85f + 0.22f * flash) * escala;
            bocanada(vertices, estallido.centro, {radio, radio * 0.79f}, alfa({255, 251, 217}, flash),
                     alfa({255, 196, 80}, flash * 0.3f));
        }
        if (tiempo < 1.f)
        {
            for (const auto velocidad : estallido.chispas)
            {
                const auto punta =
                    estallido.centro +
                    (velocidad * (tiempo / (1.f + tiempo)) + sf::Vector2f{0.f, -2.4f * tiempo * tiempo}) * escala;
                if (punta.y < alturaDelSuelo)
                    continue;
                const auto cola =
                    punta - (velocidad / ((1.f + tiempo) * (1.f + tiempo)) + sf::Vector2f{0.f, -4.8f * tiempo}) *
                                (0.12f * escala);
                const auto ancho = velocidad.perpendicular() * (0.012f * escala);
                const sf::Vertex a{enPantalla(cola), alfa({201, 83, 41}, 0.4f * (1.f - tiempo))};
                const sf::Color ascua = alfa({255, 218, 126}, 1.f - tiempo);
                vertices.insert(vertices.end(),
                                {a, {enPantalla(punta - ancho), ascua}, {enPantalla(punta + ancho), ascua}});
            }
        }
    }
    if (!vertices.empty())
        destino.draw(vertices.data(), vertices.size(), sf::PrimitiveType::Triangles);
    for (const auto& estallido : activos)
        dibujo.nucleoDeFuego(estallido.centro, estallido.edad, estallido.escala, estallido.sobreTierra);
}
