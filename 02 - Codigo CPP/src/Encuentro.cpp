#include "Encuentro.h"
#include "Pucara.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace
{
constexpr float duracionImpacto = 0.22f;
constexpr float anchoImpacto = 0.88f;
constexpr float sinContacto = std::numeric_limits<float>::infinity();

sf::Vector2f puntoMasCercano(sf::Vector2f punto, sf::Vector2f minimo, sf::Vector2f maximo)
{
    return {std::clamp(punto.x, minimo.x, maximo.x), std::clamp(punto.y, minimo.y, maximo.y)};
}

// Acota la parte del paso [0, 1] que transcurre entre dos bordes de un eje.
bool cruzarBanda(float inicio, float avance, float minimo, float maximo, float& entrada, float& salida)
{
    if (avance == 0.f)
        return inicio >= minimo && inicio <= maximo;

    const float t1 = (minimo - inicio) / avance;
    const float t2 = (maximo - inicio) / avance;
    entrada = std::max(entrada, std::min(t1, t2));
    salida = std::min(salida, std::max(t1, t2));
    return entrada <= salida;
}

// Primer contacto de un círculo en movimiento con la caja del sprite. Barrer todo
// el tramo impide que una bala atraviese el blanco entre dos pasos de simulación.
float fraccionDeContacto(sf::Vector2f inicio, sf::Vector2f tramo, float radio,
                        sf::Vector2f minimo, sf::Vector2f maximo)
{
    float entrada = 0.f;
    float salida = 1.f;
    if (!cruzarBanda(inicio.x, tramo.x, minimo.x - radio, maximo.x + radio, entrada, salida)
        || !cruzarBanda(inicio.y, tramo.y, minimo.y - radio, maximo.y + radio, entrada, salida))
        return sinContacto;

    const sf::Vector2f centro = inicio + tramo * entrada;
    const sf::Vector2f diferencia = centro - puntoMasCercano(centro, minimo, maximo);
    const float distanciaExtra = diferencia.lengthSquared() - radio * radio;
    if (distanciaExtra <= 0.000001f)
        return entrada;

    // Si la caja ampliada se alcanzó por una esquina, esperamos hasta rozar el vértice.
    const float proyeccion = diferencia.dot(tramo);
    const float discriminante = proyeccion * proyeccion - tramo.lengthSquared() * distanciaExtra;
    if (proyeccion >= 0.f || discriminante < 0.f)
        return sinContacto;

    const float contacto = entrada + distanciaExtra / (-proyeccion + std::sqrt(discriminante));
    return contacto <= salida ? contacto : sinContacto;
}
}

Encuentro::Encuentro()
    : columnas{{
        {Imagen::AvionIngles, 1.5f, 7.5f, 15.5f, {0.04f, -0.13f}, {2.55f, 0.53f}, {}},
        {Imagen::TanqueIngles, 0.8f, 11.75f, 15.f, {0.32f, -0.07f}, {2.03f, 0.83f}, {}}
    }}
{
}

void Encuentro::moverEnemigos(float paso, float centroCamaraX, float anchoVista)
{
    tiempoDeMarcha += paso;
    float izquierda = centroCamaraX - anchoVista * 0.5f;
    float derecha = centroCamaraX + anchoVista * 0.5f;
    // Las bombas siguen encontrando blancos aunque el jugador dé la vuelta durante la caída.
    for (const Efecto& efecto : efectos)
    {
        if (efecto.imagen == Imagen::Bomba)
        {
            izquierda = std::min(izquierda, efecto.posicion.x);
            derecha = std::max(derecha, efecto.posicion.x);
        }
    }

    constexpr float margen = 24.f;
    // Los índices pares mantienen un blanco al alcance del Pucará en crucero.
    constexpr std::array<float, 4> alturasDeVuelo{Pucara::alturaInicial, 9.f, Pucara::alturaInicial, 13.5f};
    const float alturaTanque = alturaDelSuelo + Dibujo::medida(Imagen::TanqueIngles).y * 0.5f;
    for (Columna& columna : columnas)
    {
        // Cada puesto recorre la quebrada incluso fuera de pantalla. Su X se puede
        // reconstruir al regresar por el tiempo que lleva en marcha la columna.
        const double origen = columna.primerPuestoX - columna.rapidez * tiempoDeMarcha;
        const auto primero = static_cast<std::int64_t>(std::ceil((izquierda - margen - origen) / columna.separacion));
        const auto ultimo = static_cast<std::int64_t>(std::floor((derecha + margen - origen) / columna.separacion));
        auto& puestos = columna.puestos;
        puestos.erase(puestos.begin(), puestos.lower_bound(primero));
        puestos.erase(puestos.upper_bound(ultimo), puestos.end());

        for (auto indice = primero; indice <= ultimo; ++indice)
        {
            auto& enemigo = puestos[indice];
            enemigo.posicion.x = static_cast<float>(origen + static_cast<double>(indice) * columna.separacion);
            const auto turno = std::abs(indice % static_cast<std::int64_t>(alturasDeVuelo.size()));
            enemigo.posicion.y = columna.imagen == Imagen::AvionIngles ? alturasDeVuelo[turno] : alturaTanque;
        }
    }
}

void Encuentro::lanzar(Imagen imagen, const Pucara& pucara)
{
    const sf::Vector2f medida = Dibujo::medida(imagen);
    if (imagen == Imagen::Bomba)
    {
        const sf::Vector2f velocidad = pucara.velocidad() + sf::Vector2f{0.f, -1.8f};
        efectos.push_back({imagen, pucara.anclaje({0.f, -0.42f}), velocidad, 0.f, 0.58f / medida.y});
    }
    else
    {
        efectos.push_back({imagen, pucara.anclaje({1.57f, 0.f}), pucara.direccion() * 17.f,
                           pucara.rumbo(), 0.58f / medida.x});
    }
}

Encuentro::Efecto Encuentro::crearImpacto(sf::Vector2f punto, float ancho)
{
    return {Imagen::Impacto, punto, {}, 0.f, ancho / Dibujo::medida(Imagen::Impacto).x, duracionImpacto};
}

void Encuentro::mostrarChoque(sf::Vector2f punto)
{
    efectos.push_back(crearImpacto(punto, anchoImpacto * 2.6f));
}

bool Encuentro::avanzarProyectil(Efecto& efecto, float paso, sf::Vector2f centroCamara,
                                 sf::Vector2f tamanoVista)
{
    const bool esBomba = efecto.imagen == Imagen::Bomba;
    if (esBomba)
    {
        efecto.velocidad.y -= 9.f * paso;
        // En el PNG la punta mira hacia abajo cuando el giro es cero.
        efecto.grados = 90.f + sf::radians(std::atan2(efecto.velocidad.y, efecto.velocidad.x)).asDegrees();
    }

    const float radio = esBomba ? 0.13f : 0.055f;
    const sf::Vector2f inicio = efecto.posicion;
    sf::Vector2f tramo = efecto.velocidad * paso;
    const bool tocaSuelo = inicio.y + tramo.y - radio <= alturaDelSuelo;
    if (tocaSuelo && inicio.y - radio > alturaDelSuelo)
        tramo *= (alturaDelSuelo + radio - inicio.y) / tramo.y;

    Enemigo* blanco = nullptr;
    float primerContacto = sinContacto;
    sf::Vector2f puntoImpacto{};
    for (Columna& columna : columnas)
    {
        for (auto& [indice, enemigo] : columna.puestos)
        {
            if (!enemigo.activo)
                continue;

            const sf::Vector2f centro = enemigo.posicion + columna.centroDeColisionLocal;
            const sf::Vector2f mitad = columna.tamanoDeColision * 0.5f;
            const float contacto = fraccionDeContacto(inicio, tramo, radio, centro - mitad, centro + mitad);
            if (contacto < primerContacto)
            {
                primerContacto = contacto;
                blanco = &enemigo;
                puntoImpacto = puntoMasCercano(inicio + tramo * contacto, centro - mitad, centro + mitad);
            }
        }
    }

    if (blanco)
    {
        // El siguiente integrante ya viene en camino, a su distancia habitual.
        blanco->activo = false;
        efecto = crearImpacto(puntoImpacto, anchoImpacto);
        return true;
    }

    efecto.posicion = inicio + tramo;
    if (tocaSuelo)
    {
        efecto = crearImpacto({efecto.posicion.x, alturaDelSuelo}, anchoImpacto);
        return true;
    }

    // La bomba puede seguir cayendo fuera de cámara. La ráfaga se retira al salir del margen.
    const sf::Vector2f distancia = efecto.posicion - centroCamara;
    return esBomba || (std::abs(distancia.x) <= tamanoVista.x * 0.55f
                       && std::abs(distancia.y) <= tamanoVista.y * 0.55f);
}

void Encuentro::actualizar(float paso, const Pucara& pucara, sf::Vector2f centroCamara,
                          sf::Vector2f tamanoVista, bool disparando, bool soltarBomba)
{
    moverEnemigos(paso, centroCamara.x, tamanoVista.x);
    esperaDisparo -= paso;
    esperaBomba -= paso;
    if (pucara.enVuelo() && disparando && esperaDisparo <= 0.000001f)
    {
        lanzar(Imagen::Disparo, pucara);
        esperaDisparo = 0.16f;
    }
    if (pucara.enVuelo() && soltarBomba && esperaBomba <= 0.000001f)
    {
        lanzar(Imagen::Bomba, pucara);
        esperaBomba = 0.35f;
    }

    for (auto it = efectos.begin(); it != efectos.end();)
    {
        bool sigueActivo;
        if (it->imagen == Imagen::Impacto)
        {
            it->tiempoRestante -= paso;
            sigueActivo = it->tiempoRestante > 0.f;
        }
        else
            sigueActivo = avanzarProyectil(*it, paso, centroCamara, tamanoVista);

        if (sigueActivo)
            ++it;
        else
            it = efectos.erase(it);
    }
}

void Encuentro::dibujarEnemigos(Dibujo& dibujo) const
{
    for (const Columna& columna : columnas)
        for (const auto& [indice, enemigo] : columna.puestos)
            if (enemigo.activo)
                dibujo.sprite(columna.imagen, enemigo.posicion);
}

void Encuentro::dibujarEfectos(Dibujo& dibujo) const
{
    for (const Efecto& efecto : efectos)
    {
        sf::Color color = sf::Color::White;
        if (efecto.imagen == Imagen::Impacto)
            color.a = static_cast<std::uint8_t>(255.f * efecto.tiempoRestante / duracionImpacto);
        dibujo.sprite(efecto.imagen, efecto.posicion, efecto.grados, {efecto.escala, efecto.escala}, color);
    }
}
