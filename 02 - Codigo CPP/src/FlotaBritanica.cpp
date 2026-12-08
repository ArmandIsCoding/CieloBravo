#include "FlotaBritanica.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace
{
constexpr sf::Vector2i celda{384, 224};

struct Rotor
{
    sf::Vector2f buje;
    float radio;
    int palas;
};

struct Modelo
{
    PerfilAereo vuelo;
    float anchoDeCelda; // Ancho de la celda completa al dibujarla en el mundo.
    Rotor principal{};
    Rotor segundo{};
};

// Rapidez, altura, colisión y resistencia son valores de balance del juego.
// Los bujes están registrados en píxeles de la celda del atlas.
constexpr std::array<Modelo, static_cast<std::size_t>(ModeloAereo::Cantidad)> modelos{{
    {{6.9f,  8.2f, {2.58f, 0.56f}, 4}, 3.85f}, // Sea Harrier
    {{7.5f, 10.0f, {2.75f, 0.60f}, 3}, 4.05f}, // Harrier GR.3
    {{4.6f, 13.3f, {5.35f, 1.12f}, 6}, 7.95f}, // Avro Vulcan
    {{2.7f,  7.4f, {3.75f, 1.10f}, 4}, 5.75f, {{65.f, 36.f}, 133.f, 3}, {{310.f, 62.f}, 133.f, 3}}, // Chinook
    {{2.9f,  6.4f, {3.02f, 0.94f}, 3}, 4.70f, {{258.f, 57.f}, 169.f, 5}}, // Sea King
    {{2.5f,  5.3f, {2.67f, 0.96f}, 3}, 4.36f, {{264.f, 49.f}, 158.f, 4}}, // Wessex
    {{3.6f,  8.7f, {2.35f, 0.72f}, 2}, 4.04f, {{251.f, 57.f}, 148.f, 4}}, // Lynx
    {{3.9f,  4.3f, {2.04f, 0.64f}, 2}, 3.55f, {{264.f, 54.f}, 143.f, 3}}, // Gazelle
    {{3.1f,  5.9f, {2.15f, 0.68f}, 2}, 3.72f, {{263.f, 46.f}, 144.f, 4}}  // Scout
}};

void palas(sf::RenderTarget& destino, const sf::Transform& desdeLaCelda, const Rotor& rotor,
           float fase, std::uint8_t opacidad)
{
    constexpr float vuelta = 2.f * std::numbers::pi_v<float>;
    for (int i = 0; i < rotor.palas; ++i)
    {
        const float angulo = fase + vuelta * i / rotor.palas;
        const float c = std::cos(angulo), s = std::sin(angulo);
        // El plano del rotor se ve casi de canto. Cada pala conserva su longitud
        // y sólo cambia su proyección sobre la pantalla al girar.
        const sf::Vector2f punta = rotor.buje + sf::Vector2f{rotor.radio * c, rotor.radio * 0.065f * s};
        const sf::Vector2f borde{-3.3f * s, 1.2f};
        const sf::Color sombra{45, 56, 58, opacidad}, luz{143, 152, 144, opacidad};
        const sf::Vector2f raiz = rotor.buje + (punta - rotor.buje) * 0.055f;
        const sf::Vertex pala[]{
            {raiz - borde, luz}, {raiz + borde, sombra},
            {punta - 0.72f * borde, luz}, {punta + 0.72f * borde, sombra}
        };
        destino.draw(pala, 4, sf::PrimitiveType::TriangleStrip, desdeLaCelda);
    }
}

void pintarDeriva(sf::Image& harrier)
{
    // El color conserva el sombreado y la transparencia del sprite maestro.
    constexpr std::array<sf::Vector2i, 5> deriva{{{29, 54}, {45, 54}, {91, 95}, {82, 101}, {36, 104}}};
    for (unsigned y = 54; y <= 104; ++y)
        for (unsigned x = 29; x <= 91; ++x)
        {
            auto pixel = harrier.getPixel({x, y});
            if (pixel.a == 0)
                continue;
            const sf::Vector2i punto(sf::Vector2u{x, y});
            bool dentro = true;
            for (std::size_t i = 0; i < deriva.size(); ++i)
                if ((deriva[(i + 1) % deriva.size()] - deriva[i]).cross(punto - deriva[i]) < 0)
                    dentro = false;
            if (!dentro)
                continue;
            const float diagonal = x - (y - 54.f) * 0.68f;
            const bool franja = (diagonal > 26.f && diagonal < 31.5f) || (diagonal > 39.f && diagonal < 44.5f);
            const auto tinta = franja ? sf::Color(255, 230, 177) : sf::Color(225, 63, 48);
            const float valor = 0.60f + (pixel.r + pixel.g + pixel.b) * (0.4f / 765.f);
            harrier.setPixel({x, y}, {static_cast<std::uint8_t>(valor * tinta.r),
                                       static_cast<std::uint8_t>(valor * tinta.g),
                                       static_cast<std::uint8_t>(valor * tinta.b), pixel.a});
        }
}
}

const PerfilAereo& perfilAereo(ModeloAereo modelo)
{
    return modelos[static_cast<std::size_t>(modelo)].vuelo;
}

bool esHelicoptero(ModeloAereo modelo)
{
    return modelo >= ModeloAereo::Chinook && modelo < ModeloAereo::Cantidad;
}

FlotaBritanica::FlotaBritanica(const std::filesystem::path& archivoAtlas)
{
    const sf::Image imagen(archivoAtlas);
    if (imagen.getSize() != sf::Vector2u(celda * 3))
        throw std::runtime_error("FlotaBritanica.png debe tener nueve celdas de 384 x 224.");
    sf::Image harrier(sf::Vector2u(celda), sf::Color::Transparent);
    if (!harrier.copy(imagen, {0, 0}, sf::IntRect({0, 0}, celda)))
        throw std::runtime_error("No se pudo leer el perfil del Sea Harrier.");
    pintarDeriva(harrier);
    if (!atlas.loadFromImage(imagen) || !harrierDelDuelo.loadFromImage(harrier))
        throw std::runtime_error("No se pudo cargar la flota en la GPU.");
    for (auto* textura : {&atlas, &harrierDelDuelo})
    {
        textura->setSmooth(true);
        (void)textura->generateMipmap();
    }
}

void FlotaBritanica::dibujar(sf::RenderTarget& destino, ModeloAereo modelo, sf::Vector2f centro,
                             float rumboGrados, float tiempo, float destello, bool colaRoja) const
{
    const auto indice = static_cast<int>(modelo);
    const auto& silueta = modelos[indice];
    const bool rival = modelo == ModeloAereo::SeaHarrier && colaRoja;
    const sf::Vector2i origen = rival ? sf::Vector2i{} : sf::Vector2i{indice % 3 * celda.x, indice / 3 * celda.y};
    sf::Sprite cuerpo(rival ? harrierDelDuelo : atlas, sf::IntRect(origen, celda));
    const float escala = silueta.anchoDeCelda / celda.x;
    const auto angulo = sf::degrees(rumboGrados);
    // Fundido entre perfiles rígidos alrededor de la vertical. El fuselaje
    // mantiene sus proporciones durante el viraje hacia cualquiera de los lados.
    const float derecho = std::clamp(0.5f + 5.f * std::cos(angulo.asRadians()), 0.f, 1.f);
    const float golpe = std::clamp(destello, 0.f, 1.f);
    const auto dibujarPerfil = [&](float vertical, float opacidad)
    {
        if (opacidad <= 0.f)
            return;
        sf::Transform transformar;
        transformar.translate({centro.x, -centro.y}).rotate(-angulo)
                   .scale({escala, vertical * escala}).translate(-sf::Vector2f(celda) / 2.f);
        const auto alpha = static_cast<std::uint8_t>(255.f * opacidad);
        cuerpo.setColor({255, static_cast<std::uint8_t>(255.f - 112.f * golpe),
                             static_cast<std::uint8_t>(255.f - 156.f * golpe), alpha});
        destino.draw(cuerpo, transformar);
        if (silueta.principal.palas > 0)
            palas(destino, transformar, silueta.principal, tiempo * 16.f, alpha);
        if (silueta.segundo.palas > 0)
            palas(destino, transformar, silueta.segundo, -tiempo * 16.f + 1.05f, alpha);
    };
    dibujarPerfil(-1.f, 1.f - derecho);
    dibujarPerfil(1.f, derecho);
}
