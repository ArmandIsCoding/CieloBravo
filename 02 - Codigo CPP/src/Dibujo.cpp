#include "Dibujo.h"
#include "RodajeDelConvoy.h"
#include "RutaDeEvacuacion.h"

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
constexpr sf::Vector2i celdaDelVehiculo{256, 128};
constexpr float pisoDelVehiculo = 119.5f;

// Se hace una sola vez al cargar. La mitad izquierda conserva las carrocerías
// y la derecha guarda los seis neumáticos en las mismas coordenadas locales.
sf::Image separarRuedas(const sf::Image& original)
{
    constexpr sf::Vector2u esperado{celdaDelVehiculo.x, celdaDelVehiculo.y * static_cast<unsigned>(chasisDelConvoy.size())};
    if (original.getSize() != esperado)
        throw std::runtime_error("Las dimensiones de VehiculosDeEvacuacion.png no coinciden con la grilla.");
    sf::Image capas({2 * esperado.x, esperado.y}, sf::Color::Transparent);
    if (!capas.copy(original, {0, 0}))
        throw std::runtime_error("No se pudo preparar el atlas del convoy.");
    for (std::size_t i = 0; i < chasisDelConvoy.size(); ++i)
    {
        const auto& chasis = chasisDelConvoy[i];
        const float radio = chasis.radio;
        const float centroY = static_cast<float>(i * celdaDelVehiculo.y) + pisoDelVehiculo - radio;
        for (const float centroX : chasis.ejes)
        {
            for (unsigned y = static_cast<unsigned>(centroY - radio - 2); y < centroY + radio + 2; ++y)
                for (unsigned x = static_cast<unsigned>(centroX - radio - 2); x < centroX + radio + 2; ++x)
                {
                    const float dx = x + 0.5f - centroX, dy = y + 0.5f - centroY;
                    const float distancia = std::hypot(dx, dy);
                    if (distancia > radio + 1.75f)
                        continue;

                    // Queda sombra en el paso de rueda al subir la suspensión.
                    capas.setPixel({x, y}, dy < 0.f ? sf::Color(32, 27, 26) : sf::Color::Transparent);
                    if (distancia < radio + 0.5f)
                    {
                        auto pixel = original.getPixel({x, y});
                        const float borde = std::min(1.f, radio + 0.5f - distancia);
                        pixel.a = static_cast<std::uint8_t>(pixel.a * borde);
                        capas.setPixel({x + esperado.x, y}, pixel);
                    }
                }
        }
    }
    return capas;
}

sf::Vector2i esquinaDelCuadro(int cuadro)
{
    return {cuadro % columnasAtlas * ladoCuadro, cuadro / columnasAtlas * ladoCuadro};
}

// Mismo orden que Imagen. El atlas contiene un giro de 360° en ocho filas.
constexpr DatosDeImagen catalogo[] = {
    {"QuebradaDeHumahuaca.png", {2061, 763}, 76.f, {0.5f, 0.5f}},
    {"Serranias.png", {1024, 480}, 30.f, {0.5f, 0.f}},
    {"Pueblo.png", {1024, 480}, 30.f, {0.5f, 0.f}},
    {"Puna.png", {1024, 480}, 30.f, {0.5f, 0.f}},
    {"Terraplen.png", {172, 27}, 36.f, {0.5f, 0.5f}},
    {"AlabeoDelPucara.png", {ladoCuadro, ladoCuadro}, pixelesDelPucaraPorUnidad, {0.5f, 0.5f}},
    {"HeliceTripala.png", {165, 165}, 190.f, {0.5f, 0.5f}},
    {"TanqueIngles.png", {640, 244}, 234.f, {0.5f, 0.5f}},
    {"Disparo.png", {25, 6}, 32.f, {0.5f, 0.5f}},
    {"Bomba.png", {16, 22}, 32.f, {0.5f, 0.5f}},
    {"Impacto.png", {33, 33}, 32.f, {0.5f, 0.5f}},
    {"Tropas.png", {80, 72}, 72.f, {0.5f, 0.f}},
    {"Trazadoras.png", {21, 13}, 34.f, {0.5f, 0.5f}},
    {"Fuego.png", {192, 192}, 96.f, {0.5f, 0.5f}},
    {"VehiculosDeEvacuacion.png", {256, 384}, 1.f, {0.f, 0.f}},
    {"Condor.png", {2172, 724}, 600.f, {1506.f / 2172.f, 1.f - 360.f / 724.f}}
};
static_assert(std::size(catalogo) == static_cast<std::size_t>(Imagen::Cantidad));
}

Dibujo::Dibujo(sf::RenderTarget& destino, const std::filesystem::path& carpetaArte)
    : destino(destino), flota(carpetaArte / "FlotaBritanica.png")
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
        else if (i == static_cast<std::size_t>(Imagen::VehiculosDeEvacuacion))
        {
            if (!texturas[i].loadFromImage(separarRuedas(sf::Image(archivo))))
                throw std::runtime_error("No se pudo cargar el convoy en la GPU.");
        }
        else if (!texturas[i].loadFromFile(archivo))
            throw std::runtime_error(std::string("No se pudo cargar arte/") + catalogo[i].archivo);
        // Las poses y hélices se reducen y giran en pantalla; el filtrado evita
        // que los detalles delgados parpadeen al pasar de un píxel al siguiente.
        const bool filtrar = esAtlas || i == static_cast<std::size_t>(Imagen::HeliceTripala)
                                     || i == static_cast<std::size_t>(Imagen::Condor)
                                     || i == static_cast<std::size_t>(Imagen::TanqueIngles)
                                     || i == static_cast<std::size_t>(Imagen::VehiculosDeEvacuacion);
        texturas[i].setSmooth(filtrar);
        if (filtrar)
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

void Dibujo::pucara(int cuadro, sf::Vector2f posicion, float rumbo, sf::Color color)
{
    const sf::IntRect recorte(esquinaDelCuadro(cuadro), {ladoCuadro, ladoCuadro});
    sf::Sprite avion(texturas[static_cast<std::size_t>(Imagen::AlabeoDelPucara)], recorte);
    avion.setOrigin({ladoCuadro / 2.f, ladoCuadro / 2.f});
    avion.setPosition({posicion.x, -posicion.y});
    avion.setRotation(sf::degrees(-rumbo));
    avion.setColor(color);
    avion.setScale({1.f / pixelesDelPucaraPorUnidad, 1.f / pixelesDelPucaraPorUnidad});
    destino.draw(avion);
}

void Dibujo::aeronave(ModeloAereo modelo, sf::Vector2f centro, float rumboGrados, float tiempo,
                      float destello, bool colaRoja)
{
    flota.dibujar(destino, modelo, centro, rumboGrados, tiempo, destello, colaRoja);
}

void Dibujo::tropa(sf::Vector2f pies, bool amiga, bool derecha, int cuadro)
{
    const auto i = static_cast<std::size_t>(Imagen::Tropas);
    const auto celda = catalogo[i].pixeles;
    sf::Sprite soldado(texturas[i], sf::IntRect({celda.x * cuadro, amiga ? 0 : celda.y}, celda));
    soldado.setOrigin({celda.x / 2.f, static_cast<float>(celda.y)});
    soldado.setPosition({pies.x, -pies.y});
    const float pixel = 1.f / catalogo[i].pixelesPorUnidad;
    soldado.setScale({derecha ? pixel : -pixel, pixel});
    destino.draw(soldado);
}

void Dibujo::vehiculoDeEvacuacion(std::size_t modelo, sf::Vector2f apoyo, const RodajeDelConvoy& rodaje,
                                 bool averiado, float destello)
{
    const auto& textura = texturas[static_cast<std::size_t>(Imagen::VehiculosDeEvacuacion)];
    const auto fila = static_cast<int>(modelo) * celdaDelVehiculo.y;
    const auto& chasis = chasisDelConvoy[modelo];
    const auto dibujarPieza = [&](sf::Sprite& pieza)
    {
        pieza.setScale({chasis.escala, chasis.escala});
        if (averiado)
            pieza.setColor(sf::Color(104, 95, 87));
        destino.draw(pieza);
        if (destello > 0.f)
        {
            const auto alfa = static_cast<std::uint8_t>(std::clamp(destello / 0.24f, 0.f, 1.f) * 103.f);
            pieza.setColor(sf::Color(255, 126, 76, alfa));
            destino.draw(pieza, sf::BlendAdd);
        }
    };

    // La caja es rígida. La diferencia entre los dos amortiguadores determina
    // la inclinación, sin alterar la posición ni el radio de los neumáticos.
    const float distancia = chasis.ejes[1] - chasis.ejes[0];
    const float centro = (chasis.ejes[0] + chasis.ejes[1]) * 0.5f;
    const float elevacion = (rodaje.altura[0] + rodaje.altura[1]) * 0.5f;
    const float radio = chasis.radio * chasis.escala;
    sf::Sprite carroceria(textura, {{0, fila}, celdaDelVehiculo});
    carroceria.setOrigin({centro, pisoDelVehiculo - chasis.radio});
    carroceria.setPosition({apoyo.x + (centro - 128.f) * chasis.escala, -apoyo.y - radio - elevacion * chasis.escala});
    carroceria.setRotation(sf::radians(std::atan2(rodaje.altura[0] - rodaje.altura[1], distancia)));
    dibujarPieza(carroceria);

    // Rodadura sin deslizamiento. El giro depende del camino de esta unidad,
    // incluso si se salió de cámara o se quedó atrás.
    for (std::size_t eje = 0; eje < chasis.ejes.size(); ++eje)
    {
        const int borde = static_cast<int>(chasis.ejes[eje]) - 32;
        sf::Sprite rueda(textura, {{celdaDelVehiculo.x + borde, fila + 64}, {64, 64}});
        rueda.setOrigin({chasis.ejes[eje] - borde, pisoDelVehiculo - chasis.radio - 64.f});
        rueda.setPosition({apoyo.x + chasis.desplazamientoX(eje), -apoyo.y - radio});
        rueda.setRotation(sf::radians(rodaje.recorrido / radio + (eje == 0 ? 0.f : 1.2f)));
        dibujarPieza(rueda);
    }
}

void Dibujo::helicopteroDeRescate(sf::Vector2f centro, float inclinacion, float tiempo)
{
    const auto i = static_cast<std::size_t>(Imagen::Condor);
    const auto& ficha = catalogo[i];
    const float pixel = 1.f / ficha.pixelesPorUnidad;
    sf::Transform desdeElSprite;
    desdeElSprite.translate({centro.x, -centro.y}).rotate(sf::degrees(-inclinacion))
        .scale({pixel, pixel}).translate({-ficha.pixeles.x * ficha.pivote.x, -ficha.pixeles.y * (1.f - ficha.pivote.y)});
    destino.draw(sf::Sprite(texturas[i]), desdeElSprite);

    // El rotor principal se ve casi de canto y el de cola de perfil.
    const auto rotor = [&](sf::Vector2f buje, float radio, float fase, float proyeccion, float grosor)
    {
        const float c = std::cos(fase), s = std::sin(fase);
        const sf::Vector2f eje{radio * c, radio * s * proyeccion};
        const sf::Vector2f canto{-grosor * s, grosor * c};
        for (float lado : {-1.f, 1.f})
        {
            const auto punta = buje + eje * lado;
            const auto marca = buje + eje * (0.9f * lado);
            const sf::Color pala{35, 48, 58, 232}, reflejo{106, 125, 133, 236}, extremo{255, 190, 80};
            const sf::Vertex vertices[]{{buje - canto, reflejo}, {buje + canto, pala},
                {marca - canto, reflejo}, {marca + canto, pala},
                {punta - canto, extremo}, {punta + canto, extremo}};
            destino.draw(vertices, 6, sf::PrimitiveType::TriangleStrip, desdeElSprite);
        }
    };
    rotor({1506.f, 49.f}, 1070.f, tiempo * 22.f, 0.052f, 13.f);
    rotor({184.f, 311.f}, 177.f, -tiempo * 52.f, 1.f, 15.f);

    // El mismo celeste que usa la asistencia en el tablero.
    const sf::Vector2f marca{centro.x, -centro.y - 1.13f};
    const sf::Color sombra{20, 37, 49}, luz{104, 239, 238};
    const sf::Vertex insignia[]{
        {marca + sf::Vector2f{-0.31f, -0.08f}, sombra}, {marca + sf::Vector2f{-0.31f, 0.07f}, sombra},
        {marca + sf::Vector2f{0.f, 0.08f}, sombra}, {marca + sf::Vector2f{0.f, 0.25f}, sombra},
        {marca + sf::Vector2f{0.31f, -0.08f}, sombra}, {marca + sf::Vector2f{0.31f, 0.07f}, sombra}};
    destino.draw(insignia, 6, sf::PrimitiveType::TriangleStrip);
    const sf::Vertex interior[]{
        {marca + sf::Vector2f{-0.26f, -0.04f}, luz}, {marca + sf::Vector2f{-0.26f, 0.046f}, luz},
        {marca + sf::Vector2f{0.f, 0.10f}, luz}, {marca + sf::Vector2f{0.f, 0.20f}, luz},
        {marca + sf::Vector2f{0.26f, -0.04f}, luz}, {marca + sf::Vector2f{0.26f, 0.046f}, luz}};
    destino.draw(interior, 6, sf::PrimitiveType::TriangleStrip);
}

void Dibujo::tiroDeBando(sf::Vector2f centro, float grados, bool aliado)
{
    const auto i = static_cast<std::size_t>(Imagen::Trazadoras);
    const auto celda = catalogo[i].pixeles;
    sf::Sprite trazo(texturas[i], sf::IntRect({aliado ? 0 : celda.x, 0}, celda));
    trazo.setOrigin(sf::Vector2f(celda) / 2.f);
    trazo.setPosition({centro.x, -centro.y});
    trazo.setRotation(sf::degrees(-grados));
    if (aliado)
        trazo.setColor(sf::Color(210, 230, 237, 155));
    const float pixel = 1.f / catalogo[i].pixelesPorUnidad;
    trazo.setScale({pixel, pixel});
    destino.draw(trazo);
}

void Dibujo::avisoDeDisparo(sf::Vector2f centro, float intensidad)
{
    const float avance = std::clamp(intensidad, 0.f, 1.f);
    const float radio = 0.52f - 0.34f * avance;
    sf::CircleShape anillo(radio, 12);
    anillo.setOrigin({radio, radio});
    anillo.setPosition({centro.x, -centro.y});
    anillo.setFillColor(sf::Color::Transparent);
    anillo.setOutlineColor(sf::Color(255, 217, 140, static_cast<std::uint8_t>(120.f + 135.f * avance)));
    anillo.setOutlineThickness(0.04f + 0.025f * avance);
    destino.draw(anillo);
}

void Dibujo::senalDeRadio(sf::Vector2f centro, float progreso)
{
    // Las tres ondas violetas se encienden desde la antena hacia afuera.
    const sf::Vector2f antena{centro.x, -centro.y - 1.02f};
    for (int onda = 0; onda < 3; ++onda)
    {
        const float radio = 0.30f + onda * 0.25f;
        const float carga = std::clamp(progreso * 3.f - onda, 0.f, 1.f);
        const sf::Color color{231, 196, 255, static_cast<std::uint8_t>(65.f + 190.f * carga)};
        std::array<sf::Vertex, 18> tira{};
        for (int i = 0; i <= 8; ++i)
        {
            const float angulo = -1.03f + 2.06f * i / 8.f;
            const sf::Vector2f radial{std::sin(angulo), -std::cos(angulo)};
            tira[2 * i]     = {antena + radio * radial, color};
            tira[2 * i + 1] = {antena + (radio + 0.065f) * radial, color};
        }
        destino.draw(tira.data(), tira.size(), sf::PrimitiveType::TriangleStrip);
    }
}

void Dibujo::escudoDeTropa(sf::Vector2f helicoptero, sf::Vector2f soldado)
{
    const sf::Vertex enlace[]{
        {{helicoptero.x, -helicoptero.y + 0.45f}, sf::Color(255, 217, 137, 58)},
        {{soldado.x, -soldado.y - 0.62f}, sf::Color(255, 217, 137, 135)}
    };
    destino.draw(enlace, 2, sf::PrimitiveType::Lines);
    sf::CircleShape escudo(0.62f, 12);
    escudo.setOrigin({0.62f, 0.62f});
    escudo.setPosition({soldado.x, -soldado.y});
    escudo.setFillColor(sf::Color(241, 173, 74, 39));
    escudo.setOutlineColor(sf::Color(255, 224, 145, 235));
    escudo.setOutlineThickness(0.06f);
    destino.draw(escudo);
}

void Dibujo::nucleoDeFuego(sf::Vector2f centro, float edad, float escala, bool sobreTierra)
{
    constexpr float duracion = 0.72f;
    if (edad >= duracion)
        return;
    const auto i = static_cast<std::size_t>(Imagen::Fuego);
    const int lado = catalogo[i].pixeles.x;
    const float fase = std::min(3.f, edad * 6.8f);
    const int cuadro = static_cast<int>(fase);
    const float mezcla = fase - cuadro;
    const float pixel = escala * (1.9f + 1.75f * std::min(edad * 5.f, 1.f)) / lado;
    centro.y += escala * (sobreTierra ? 0.32f + edad * 0.95f : edad * 0.6f);
    const int alto = std::clamp(static_cast<int>(lado / 2.f + (centro.y - alturaDelSuelo) / pixel), 0, lado);
    const float alfa = std::clamp((duracion - edad) / 0.26f, 0.f, 1.f);
    auto dibujarCuadro = [&](int n, float opacidad) {
        if (opacidad <= 0.f || alto == 0)
            return;
        sf::Sprite fuego(texturas[i], sf::IntRect({n % 2 * lado, n / 2 * lado}, {lado, alto}));
        fuego.setOrigin({lado / 2.f, lado / 2.f});
        fuego.setPosition({centro.x, -centro.y});
        fuego.setScale({pixel, pixel});
        fuego.setColor({255, 255, 255, static_cast<std::uint8_t>(255.f * alfa * opacidad)});
        destino.draw(fuego);
    };
    dibujarCuadro(cuadro, 1.f - mezcla);
    if (mezcla > 0.f)
        dibujarCuadro(cuadro + 1, mezcla);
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

void Dibujo::estelaDeBomba(std::span<const sf::Vector2f> puntos, bool hostil)
{
    if (puntos.size() < 2)
        return;
    sf::VertexArray cinta(sf::PrimitiveType::TriangleStrip, puntos.size() * 2);
    for (std::size_t i = 0; i < puntos.size(); ++i)
    {
        const auto anterior = puntos[i > 0 ? i - 1 : i];
        const auto siguiente = puntos[std::min(i + 1, puntos.size() - 1)];
        const auto tramo = siguiente - anterior;
        const float fraccion = static_cast<float>(i) / static_cast<float>(puntos.size() - 1);
        const auto normal = tramo.perpendicular() * ((0.018f + 0.047f * fraccion) / std::max(tramo.length(), 0.001f));
        auto vapor = hostil ? sf::Color(255, 110, 88) : sf::Color(246, 234, 203);
        vapor.a = static_cast<std::uint8_t>((hostil ? 220.f : 150.f) * fraccion);
        cinta[2 * i]     = {{puntos[i].x + normal.x, -puntos[i].y - normal.y}, vapor};
        cinta[2 * i + 1] = {{puntos[i].x - normal.x, -puntos[i].y + normal.y}, vapor};
    }
    destino.draw(cinta);
}

void Dibujo::paisaje(sf::Vector2f camara, sf::Vector2f vista, bool rutaDeEvacuacion)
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
        const float paralajeNubes = (impar ? 0.32f : 0.24f) * (rutaDeEvacuacion ? 0.52f : 1.f);
        recorrerTramos(impar ? 26.f : 22.5f, paralajeNubes, fila * 8.3f, [&](float x, int indice) {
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

    // Las tres láminas comparten sus bordes y el pie del valle. El índice
    // depende de la posición en el mundo, también cuando se vuela hacia el oeste.
    constexpr std::array recorrido{Imagen::Serranias, Imagen::Pueblo, Imagen::Puna};
    constexpr int cantidadDePaisajes = static_cast<int>(recorrido.size());
    const auto tramo = medida(recorrido.front());
    const float pieDelPaisaje = alturaDelSuelo + std::max(0.f, pieDeVista - alturaDelSuelo) * 0.45f;
    if (pieDelPaisaje + tramo.y >= pieDeVista)
        recorrerTramos(tramo.x, rutaDeEvacuacion ? RutaDeEvacuacion::paralaje : paralajeDelValle, 0.f, [&](float x, int indice) {
            if (rutaDeEvacuacion)
            {
                const int orden = std::clamp(indice / RutaDeEvacuacion::laminasPorTramo, 0, cantidadDePaisajes - 1);
                sprite(recorrido[orden], {x, pieDelPaisaje}, 0.f, {indice % 2 == 0 ? 1.f : -1.f, 1.f});
            }
            else
            {
                const int orden = (indice % cantidadDePaisajes + cantidadDePaisajes) % cantidadDePaisajes;
                sprite(recorrido[orden], {x, pieDelPaisaje});
            }
        });

    if (pieDeVista < alturaDelSuelo)
        recorrerTramos(terraplen.x, 1.f, 0.f, [&](float x, int) {
            sprite(Imagen::Terraplen, {x, alturaDelSuelo - terraplen.y / 2.f});
        });
}
