#include "Dibujo.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

namespace
{
struct DatosDeImagen
{
    const char* archivo;
    sf::Vector2i pixeles;
    float pixelesPorUnidad;
    sf::Vector2f pivote;  // Normalizado y medido desde la esquina inferior izquierda.
};

constexpr int ladoCuadro = 300;
constexpr int columnasAtlas = 9;
constexpr float pixelesDelPucaraPorUnidad = 88.f;

sf::Vector2i esquinaDelCuadro(int cuadro)
{
    return {cuadro % columnasAtlas * ladoCuadro, cuadro / columnasAtlas * ladoCuadro};
}

// Mismo orden que Imagen. El atlas contiene un giro de 360° en ocho filas.
constexpr DatosDeImagen catalogo[] = {
    {"QuebradaDeHumahuaca.png", {2061, 763}, 76.f, {0.5f, 0.5f}},
    {"Terraplen.png", {172, 27}, 36.f, {0.5f, 0.5f}},
    {"AlabeoDelPucara.png", {ladoCuadro, ladoCuadro}, pixelesDelPucaraPorUnidad, {0.5f, 0.5f}},
    {"HeliceTripala.png", {165, 165}, 190.f, {0.5f, 0.5f}},
    {"AvionIngles.png", {320, 109}, 106.f, {0.5f, 0.5f}},
    {"TanqueIngles.png", {320, 122}, 117.f, {0.5f, 0.5f}},
    {"Disparo.png", {25, 6}, 32.f, {0.5f, 0.5f}},
    {"Bomba.png", {16, 22}, 32.f, {0.5f, 0.5f}},
    {"Impacto.png", {33, 33}, 32.f, {0.5f, 0.5f}}
};
static_assert(std::size(catalogo) == static_cast<std::size_t>(Imagen::Cantidad));
}

Dibujo::Dibujo(sf::RenderTarget& destino, const std::filesystem::path& carpetaArte)
    : destino(destino)
{
    for (std::size_t i = 0; i < texturas.size(); ++i)
    {
        const auto archivo = carpetaArte / catalogo[i].archivo;
        const bool esAtlas = i == static_cast<std::size_t>(Imagen::AlabeoDelPucara);
        if (esAtlas)
        {
            const sf::Image atlas(archivo);
            medirPoses(atlas);
            if (!texturas[i].loadFromImage(atlas))
                throw std::runtime_error("No se pudo cargar el atlas de alabeo en la GPU.");
        }
        else if (!texturas[i].loadFromFile(archivo))
            throw std::runtime_error(std::string("No se pudo cargar arte/") + catalogo[i].archivo);
        // Las poses y hélices se reducen y giran en pantalla; el filtrado evita
        // que los detalles delgados parpadeen al pasar de un píxel al siguiente.
        const bool parteDelPucara = esAtlas || i == static_cast<std::size_t>(Imagen::HeliceTripala);
        texturas[i].setSmooth(parteDelPucara);
        if (parteDelPucara)
            (void)texturas[i].generateMipmap();
    }
}

void Dibujo::medirPoses(const sf::Image& atlas)
{
    const sf::Vector2u esperado{columnasAtlas * ladoCuadro, cuadrosDeAlabeo / columnasAtlas * ladoCuadro};
    if (atlas.getSize() != esperado)
        throw std::runtime_error("Las dimensiones de AlabeoDelPucara.png no coinciden con la grilla.");

    // Para cada dirección de contacto guardamos el punto más saliente. Basta
    // recorrer el primer y el último píxel visible de cada columna de la pose.
    std::array<sf::Vector2f, puntosDeContorno> direcciones;
    for (std::size_t i = 0; i < direcciones.size(); ++i)
    {
        const auto angulo = sf::degrees(360.f * static_cast<float>(i) / direcciones.size());
        direcciones[i] = {std::cos(angulo.asRadians()), std::sin(angulo.asRadians())};
    }
    const auto* rgba = atlas.getPixelsPtr();
    for (int cuadro = 0; cuadro < cuadrosDeAlabeo; ++cuadro)
    {
        auto& pose = poses[cuadro];
        const float angulo = sf::degrees(cuadro * gradosPorCuadro).asRadians();
        const float eje = 0.034f * std::cos(angulo);
        const float ala = 0.48f * std::sin(angulo);
        pose.motorA = {0.67f, eje - ala};
        pose.motorB = {0.67f, eje + ala};
        const sf::Vector2i esquina = esquinaDelCuadro(cuadro);
        std::array<float, puntosDeContorno> maximos;
        maximos.fill(-std::numeric_limits<float>::infinity());
        for (int x = 0; x < ladoCuadro; ++x)
        {
            auto opaco = [&](int y) {
                return rgba[4 * ((esquina.y + y) * esperado.x + esquina.x + x) + 3] >= 96;
            };
            int superior = 0, inferior = ladoCuadro - 1;
            while (superior <= inferior && !opaco(superior)) ++superior;
            if (superior > inferior) continue;
            while (!opaco(inferior)) --inferior;
            for (std::size_t i = 0; i < direcciones.size(); ++i)
            {
                const int y = direcciones[i].y > 0.f ? superior : inferior;
                const sf::Vector2f punto = sf::Vector2f{x + 0.5f - ladoCuadro / 2.f,
                    ladoCuadro / 2.f - y - 0.5f} / pixelesDelPucaraPorUnidad;
                const float distancia = punto.dot(direcciones[i]);
                if (distancia > maximos[i])
                {
                    pose.contorno[i] = punto;
                    maximos[i] = distancia;
                }
            }
        }
        if (!std::isfinite(maximos.front()))
            throw std::runtime_error("Hay un cuadro vacío en AlabeoDelPucara.png.");
    }
}

void Dibujo::pucara(int cuadro, sf::Vector2f posicion, float rumbo)
{
    const sf::IntRect recorte(esquinaDelCuadro(cuadro), {ladoCuadro, ladoCuadro});
    sf::Sprite avion(texturas[static_cast<std::size_t>(Imagen::AlabeoDelPucara)], recorte);
    avion.setOrigin({ladoCuadro / 2.f, ladoCuadro / 2.f});
    avion.setPosition({posicion.x, -posicion.y});
    avion.setRotation(sf::degrees(-rumbo));
    avion.setScale({1.f / pixelesDelPucaraPorUnidad, 1.f / pixelesDelPucaraPorUnidad});
    destino.draw(avion);
}

sf::Vector2f Dibujo::medida(Imagen imagen)
{
    const auto& datos = catalogo[static_cast<std::size_t>(imagen)];
    return sf::Vector2f(datos.pixeles) / datos.pixelesPorUnidad;
}

void Dibujo::sprite(Imagen imagen, sf::Vector2f posicion, float grados, sf::Vector2f escala, sf::Color color)
{
    const auto angulo = sf::degrees(grados).asRadians();
    const float c = std::cos(angulo);
    const float s = std::sin(angulo);
    proyectado(imagen, posicion, {c * escala.x, s * escala.x}, {-s * escala.y, c * escala.y}, color);
}

void Dibujo::proyectado(Imagen imagen, sf::Vector2f posicion, sf::Vector2f ejeX, sf::Vector2f ejeY, sf::Color color)
{
    const auto i = static_cast<std::size_t>(imagen);
    const auto& datos = catalogo[i];
    sf::Sprite figura(texturas[i]);
    figura.setOrigin({datos.pixeles.x * datos.pivote.x, datos.pixeles.y * (1.f - datos.pivote.y)});
    figura.setScale({1.f / datos.pixelesPorUnidad, 1.f / datos.pixelesPorUnidad});
    figura.setColor(color);
    const sf::Transform alMundo(ejeX.x, -ejeY.x, posicion.x,
                                -ejeX.y, ejeY.y, -posicion.y,
                                0.f, 0.f, 1.f);
    destino.draw(figura, alMundo);
}

void Dibujo::dibujarTramo(sf::Vector2f centro)
{
    const auto i = static_cast<std::size_t>(Imagen::QuebradaDeHumahuaca);
    const auto& datos = catalogo[i];
    const auto tamano = medida(Imagen::QuebradaDeHumahuaca);
    sprite(Imagen::QuebradaDeHumahuaca, centro);

    // La nube se corta entre x=882 y x=960 en el borde del PNG. La punta de
    // otra nube de la misma lámina tiene ese ancho y completa su silueta.
    sf::Sprite cima(texturas[i], sf::IntRect({1177, 297}, {82, 12}));
    const float pixel = 1.f / datos.pixelesPorUnidad;
    cima.setPosition({centro.x - tamano.x / 2.f + 880.f * pixel,
                      -centro.y - tamano.y / 2.f - 12.f * pixel});
    cima.setScale({pixel, pixel});
    destino.draw(cima);
}

void Dibujo::paisaje(sf::Vector2f camara, sf::Vector2f vista)
{
    // Las piezas conservan sus medidas en el mundo, incluso en ventanas muy anchas.
    auto recorrerTramos = [&](float ancho, float paralaje, float origen, auto dibujar)
    {
        const float recorrido = camara.x * paralaje - origen;
        const int primero = static_cast<int>(std::floor((recorrido - vista.x / 2.f) / ancho + 0.5f));
        const float centroInicial = camara.x - recorrido + primero * ancho;
        const int cantidad = static_cast<int>(std::ceil(vista.x / ancho)) + 1;
        for (int n = 0; n < cantidad; ++n)
            dibujar(centroInicial + n * ancho, primero + n);
    };

    const auto terraplen = medida(Imagen::Terraplen);
    const float pieDeVista = camara.y - vista.y / 2.f;
    const float techoDeVista = camara.y + vista.y / 2.f;
    const auto quebrada = medida(Imagen::QuebradaDeHumahuaca);
    const float pieDelPaisaje = alturaDelSuelo + std::max(0.f, pieDeVista - alturaDelSuelo) * 0.45f;
    if (pieDelPaisaje + quebrada.y + 0.2f >= pieDeVista)
        recorrerTramos(quebrada.x, 0.65f, 0.f, [&](float x, int) {
            dibujarTramo({x, pieDelPaisaje + quebrada.y / 2.f});
        });

    // Las filas están ancladas en el cielo. Cuando se asciende, las nubes pasan
    // hacia abajo y entran otras por arriba. Al descender vuelven las mismas.
    const auto i = static_cast<std::size_t>(Imagen::QuebradaDeHumahuaca);
    sf::Sprite nubeLarga(texturas[i], sf::IntRect({680, 284}, {921, 84}));
    nubeLarga.setOrigin({460.5f, 42.f});
    // La nube corta cruza los bordes izquierdo y derecho de la lámina original.
    sf::Sprite inicioNube(texturas[i], sf::IntRect({1885, 353}, {176, 66}));
    sf::Sprite finNube(texturas[i], sf::IntRect({0, 353}, {277, 66}));
    inicioNube.setOrigin({176.f, 33.f});
    finNube.setOrigin({0.f, 33.f});

    constexpr float distanciaEntreFilas = 6.8f;
    const float baseNubes = alturaDelSuelo + 11.f + (camara.y - alturaDelSuelo) * 0.22f;
    const int primeraFila = std::max(0, static_cast<int>(std::floor((pieDeVista - baseNubes - 2.f) / distanciaEntreFilas)));
    const int ultimaFila = static_cast<int>(std::ceil((techoDeVista - baseNubes + 2.f) / distanciaEntreFilas));
    for (int fila = primeraFila; fila <= ultimaFila; ++fila)
    {
        const bool impar = fila % 2 != 0;
        const float altura = baseNubes + fila * distanciaEntreFilas;
        recorrerTramos(impar ? 26.f : 22.5f, impar ? 0.32f : 0.24f, fila * 8.3f, [&](float x, int indice) {
            const bool corta = (fila + indice) % 2 != 0;
            const float escala = (corta ? 0.74f : 0.66f) / catalogo[i].pixelesPorUnidad;
            sf::Transform situar;
            situar.translate({x, -altura - (corta ? 1.1f : 0.f)});
            situar.scale({impar ? -escala : escala, escala});
            if (corta)
            {
                destino.draw(inicioNube, situar);
                destino.draw(finNube, situar);
            }
            else
                destino.draw(nubeLarga, situar);
        });
    }

    const float izquierda = camara.x - vista.x / 2.f;
    const float derecha = camara.x + vista.x / 2.f;
    // El azul se profundiza con la altitud del mundo y atraviesa las nubes.
    const auto tinteDelCielo = [](float altura) {
        const float sobreElValle = std::max(0.f, altura - 1.f);
        return sf::Color(18, 59, 129, static_cast<std::uint8_t>(145.f * sobreElValle / (23.f + sobreElValle)));
    };
    const auto tinteAlto = tinteDelCielo(techoDeVista);
    const auto tinteBajo = tinteDelCielo(pieDeVista);
    const sf::Vertex cielo[] = {
        {{izquierda, -techoDeVista}, tinteAlto}, {{derecha, -techoDeVista}, tinteAlto},
        {{izquierda, -pieDeVista}, tinteBajo}, {{derecha, -pieDeVista}, tinteBajo}
    };
    destino.draw(cielo, 4, sf::PrimitiveType::TriangleStrip);

    if (pieDeVista < alturaDelSuelo)
        recorrerTramos(terraplen.x, 1.f, 0.f, [&](float x, int) {
            sprite(Imagen::Terraplen, {x, alturaDelSuelo - terraplen.y / 2.f});
        });
}
