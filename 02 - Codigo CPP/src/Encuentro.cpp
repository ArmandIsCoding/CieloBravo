#include "Encuentro.h"
#include "Pucara.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace
{
constexpr float duracionImpacto = 0.22f;
constexpr float intervaloEntreTiros = 1.f / 15.f;
constexpr float pausaEntreRafagas = 0.32f;
constexpr float duracionDeRecarga = 1.4f;
constexpr float anchoImpacto = 0.88f;
constexpr float anchoImpactoBomba = 1.65f;
constexpr float sinContacto = std::numeric_limits<float>::infinity();
constexpr float duracionDelAviso = 0.46f;
constexpr float alturaTropa = 0.88f;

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
        {Tipo::Avion, false, -1.5f, 7.5f, 31.f, {0.04f, -0.13f}, {2.55f, 0.53f}, {}},
        {Tipo::Tanque, false, -0.8f, 11.75f, 15.f, {0.32f, -0.07f}, {2.03f, 0.83f}, {}},
        {Tipo::Infanteria, true, 0.48f, -1.5f, 10.5f, {}, {0.47f, alturaTropa}, {}},
        {Tipo::Infanteria, false, -0.39f, 5.3f, 11.3f, {}, {0.47f, alturaTropa}, {}},
        {Tipo::Avion, false, 1.5f, -8.f, 31.f, {0.04f, -0.13f}, {2.55f, 0.53f}, {}}
    }}
{
}

void Encuentro::moverCombatientes(float paso, float centroCamaraX, float anchoVista)
{
    tiempoDeMarcha += paso;
    constexpr std::array<float, 4> alturasDeVuelo{Pucara::alturaInicial, 9.f, Pucara::alturaInicial, 13.5f};
    const float alturaTanque = alturaDelSuelo + Dibujo::medida(Imagen::TanqueIngles).y * 0.5f;
    for (Columna& columna : columnas)
    {
        const double origen = columna.primerPuestoX + columna.velocidadX * tiempoDeMarcha;
        for (auto& [indice, unidad] : columna.puestos)
            unidad.presente = false;
        auto poblar = [&](float centro, float radio) {
            const auto primero = static_cast<std::int64_t>(std::ceil((centro - radio - origen) / columna.separacion));
            const auto ultimo = static_cast<std::int64_t>(std::floor((centro + radio - origen) / columna.separacion));
            for (auto indice = primero; indice <= ultimo; ++indice)
            {
                auto [puesto, nuevo] = columna.puestos.try_emplace(indice);
                auto& unidad = puesto->second;
                const unsigned fase = static_cast<unsigned>(indice);
                if (nuevo)
                {
                    unidad.derecha = columna.velocidadX > 0.f;
                    unidad.resistencia = columna.tipo == Tipo::Tanque ? 3 : 2;
                    unidad.espera = 0.18f + 0.13f * ((fase + static_cast<unsigned>(columna.tipo) * 3u) % 7u);
                }
                unidad.presente = true;
                unidad.posicion.x = static_cast<float>(origen + indice * static_cast<double>(columna.separacion));
                switch (columna.tipo)
                {
                case Tipo::Avion:
                    unidad.posicion.y = alturasDeVuelo[(fase + (columna.velocidadX > 0.f ? 1u : 0u)) % alturasDeVuelo.size()];
                    break;
                case Tipo::Tanque: unidad.posicion.y = alturaTanque; break;
                case Tipo::Infanteria: unidad.posicion.y = alturaDelSuelo + alturaTropa / 2.f; break;
                }
            }
        };
        poblar(centroCamaraX, anchoVista / 2.f + 24.f);
        // Una bomba que quedó atrás conserva sus posibles blancos sin poblar todo el valle entre ambos.
        for (const Efecto& efecto : efectos)
            if (efecto.imagen == Imagen::Bomba && efecto.posicion.y < alturasDeVuelo.back() + 2.f)
                poblar(efecto.posicion.x, 3.f);
        std::erase_if(columna.puestos, [](const auto& puesto) { return !puesto.second.presente; });
    }
}

std::optional<sf::Vector2f> Encuentro::buscarObjetivo(const Columna& columna, sf::Vector2f desde,
                                                      const Pucara& pucara, const sf::FloatRect& vista) const
{
    const float alcance = columna.tipo == Tipo::Infanteria ? 13.f : 21.f;
    auto alAlcance = [&](sf::Vector2f punto) {
        const sf::Vector2f delta = punto - desde;
        const float distancia = delta.lengthSquared();
        if (!vista.contains(punto) || distancia < 2.f || distancia > alcance * alcance)
            return false;
        // Cada escuadrilla dispara hacia delante durante su pasada.
        const float adelante = columna.velocidadX > 0.f ? delta.x : -delta.x;
        return columna.tipo != Tipo::Avion || (adelante > 2.f && std::abs(delta.y) < 0.85f * adelante);
    };
    std::optional<sf::Vector2f> objetivo;
    float mejorDistancia = alcance * alcance;
    if (!columna.aliada && pucara.enVuelo() && alAlcance(pucara.posicion()))
    {
        objetivo = pucara.posicion();
        if (columna.tipo != Tipo::Infanteria)
            return objetivo;
        mejorDistancia = (*objetivo - desde).lengthSquared();
    }
    for (const auto& otra : columnas)
    {
        if (otra.aliada == columna.aliada)
            continue;
        for (const auto& [indice, unidad] : otra.puestos)
        {
            if (unidad.resistencia == 0 || !alAlcance(unidad.posicion))
                continue;
            const float distancia = (unidad.posicion - desde).lengthSquared();
            if (distancia < mejorDistancia)
            {
                objetivo = unidad.posicion;
                mejorDistancia = distancia;
            }
        }
    }
    return objetivo;
}

sf::Vector2f Encuentro::bocaDeTiro(const Columna& columna, const Combatiente& unidad)
{
    const float sentido = unidad.derecha ? 1.f : -1.f;
    switch (columna.tipo)
    {
    case Tipo::Avion: return unidad.posicion + sf::Vector2f{sentido * 1.45f, -0.13f};
    case Tipo::Tanque: return unidad.posicion + sf::Vector2f{sentido * 1.31f, 0.19f};
    default: return unidad.posicion + sf::Vector2f{sentido * 0.34f, 0.04f};
    }
}

void Encuentro::atacar(float paso, const Pucara& pucara, const sf::FloatRect& vista)
{
    const float intensidad = std::clamp(static_cast<float>((tiempoDeMarcha - 5.0) / 20.0), 0.f, 1.f);
    for (auto& columna : columnas)
    {
        for (auto& [indice, unidad] : columna.puestos)
        {
            unidad.destello = std::max(0.f, unidad.destello - paso);
            if (unidad.resistencia == 0 || !vista.contains(unidad.posicion))
            {
                unidad.aviso = 0.f;
                continue;
            }
            if (unidad.aviso > 0.f)
            {
                unidad.aviso -= paso;
                if (unidad.aviso <= 0.f && vista.contains(bocaDeTiro(columna, unidad)))
                {
                    lanzarSalva(columna, unidad);
                    unidad.destello = 0.16f;
                    const float pausa = columna.tipo == Tipo::Infanteria ? 1.4f : 2.15f;
                    unidad.espera = pausa * (1.f - 0.25f * intensidad) + 0.13f * (static_cast<unsigned>(indice) % 4u);
                }
                continue;
            }
            unidad.espera -= paso;
            if (unidad.espera > 0.f)
                continue;
            const auto objetivo = buscarObjetivo(columna, unidad.posicion, pucara, vista);
            if (!objetivo)
            {
                unidad.espera = 0.12f;
                continue;
            }
            unidad.derecha = objetivo->x >= unidad.posicion.x;
            const auto delta = *objetivo - bocaDeTiro(columna, unidad);
            if (delta.lengthSquared() > 0.01f)
            {
                unidad.direccionDeTiro = delta.normalized();
                unidad.aviso = duracionDelAviso;
            }
        }
    }
}

void Encuentro::lanzarSalva(const Columna& columna, const Combatiente& unidad)
{
    const float rapidez = columna.tipo == Tipo::Infanteria ? 6.8f : 9.f;
    const auto disparar = [&](float grados) {
        const auto direccion = unidad.direccionDeTiro.rotatedBy(sf::degrees(grados));
        Efecto tiro{Imagen::Disparo, bocaDeTiro(columna, unidad), direccion * rapidez,
                    direccion.angle().asDegrees(), 1.f};
        tiro.origen = columna.aliada ? Origen::Aliado : Origen::Rival;
        tiro.tiempoRestante = 3.6f;
        efectos.push_back(tiro);
    };
    disparar(0.f);
    if (columna.tipo == Tipo::Avion)
    {
        disparar(-14.f);
        disparar(14.f);
    }
}

void Encuentro::lanzar(Imagen imagen, const Pucara& pucara)
{
    const sf::Vector2f medida = Dibujo::medida(imagen);
    if (imagen == Imagen::Bomba)
    {
        const auto vuelo = pucara.velocidad();
        // El empujón al soltarla separa la bomba del avión incluso con la cámara siguiéndolo.
        const sf::Vector2f velocidad{vuelo.x + 7.5f * pucara.direccion().x, vuelo.y - 0.65f};
        efectos.push_back({imagen, pucara.anclaje({0.f, -0.48f}), velocidad, 0.f, 0.68f / medida.y});
    }
    else
    {
        const auto direccion = pucara.direccion();
        const float avanceDelAvion = std::max(0.f, pucara.velocidad().dot(direccion));
        efectos.push_back({imagen, pucara.anclaje({1.57f, 0.f}), direccion * (21.f + avanceDelAvion),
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
    reiniciarCargador();
}

void Encuentro::reiniciarCargador()
{
    municion = capacidadDelCargador;
    tirosPendientes = 0;
    esperaDisparo = 0.f;
    gatilloAnterior = false;
    rafagaSolicitada = false;
}

float Encuentro::progresoDeRecarga() const
{
    return recargando() ? std::clamp(1.f - esperaDisparo / duracionDeRecarga, 0.f, 1.f) : 1.f;
}

void Encuentro::actualizarRafagas(float paso, const Pucara& pucara, bool gatillo)
{
    // Un nuevo toque durante la pausa reserva la próxima ráfaga.
    if (gatillo && !gatilloAnterior && !recargando())
        rafagaSolicitada = true;
    gatilloAnterior = gatillo;

    esperaDisparo = std::max(0.f, esperaDisparo - paso);
    if (esperaDisparo > 0.000001f)
        return;
    if (recargando())
        municion = capacidadDelCargador;

    if (tirosPendientes == 0)
    {
        if (!rafagaSolicitada && !gatillo)
            return;
        tirosPendientes = std::min(disparosPorRafaga, municion);
        rafagaSolicitada = false;
    }
    lanzar(Imagen::Disparo, pucara);
    --tirosPendientes;
    --municion;
    if (recargando())
    {
        esperaDisparo = duracionDeRecarga;
        rafagaSolicitada = false;
    }
    else
        esperaDisparo = tirosPendientes > 0 ? intervaloEntreTiros : pausaEntreRafagas;
}

bool Encuentro::avanzarProyectil(Efecto& efecto, float paso, Pucara& pucara, sf::Vector2f centroCamara,
                                 sf::Vector2f tamanoVista)
{
    const bool esBomba = efecto.imagen == Imagen::Bomba;
    if (esBomba)
    {
        efecto.esperaDeMuestra -= paso;
        if (efecto.esperaDeMuestra <= 0.f)
        {
            if (efecto.muestrasDeEstela == efecto.estela.size() - 1)
            {
                std::rotate(efecto.estela.begin(), efecto.estela.begin() + 1, efecto.estela.end());
                --efecto.muestrasDeEstela;
            }
            efecto.estela[efecto.muestrasDeEstela++] = efecto.posicion;
            efecto.esperaDeMuestra += 0.06f;
        }
        // La zaga se va levantando al perder avance y ganar caída.
        efecto.velocidad.x *= std::exp(-0.4f * paso);
        efecto.velocidad.y -= 9.5f * paso;
        // En el PNG la punta mira hacia abajo cuando el giro es cero.
        efecto.grados = 90.f + sf::radians(std::atan2(efecto.velocidad.y, efecto.velocidad.x)).asDegrees();
    }

    if (efecto.origen != Origen::Jugador)
    {
        efecto.tiempoRestante -= paso;
        if (efecto.tiempoRestante <= 0.f)
            return false;
    }
    const float radio = esBomba ? 0.13f : 0.055f;
    const sf::Vector2f inicio = efecto.posicion;
    sf::Vector2f tramo = efecto.velocidad * paso;
    const bool tocaSuelo = inicio.y + tramo.y - radio <= alturaDelSuelo;
    if (tocaSuelo && inicio.y - radio > alturaDelSuelo)
        tramo *= (alturaDelSuelo + radio - inicio.y) / tramo.y;

    Combatiente* blanco = nullptr;
    float primerContacto = sinContacto;
    sf::Vector2f puntoImpacto{};
    const bool proyectilAliado = efecto.origen != Origen::Rival;
    for (Columna& columna : columnas)
    {
        if (columna.aliada == proyectilAliado)
            continue;
        for (auto& [indice, unidad] : columna.puestos)
        {
            if (unidad.resistencia == 0)
                continue;

            sf::Vector2f desplazamiento = columna.centroDeColisionLocal;
            if (unidad.derecha)
                desplazamiento.x = -desplazamiento.x;
            const sf::Vector2f centro = unidad.posicion + desplazamiento;
            const sf::Vector2f mitad = columna.tamanoDeColision * 0.5f;
            const float contacto = fraccionDeContacto(inicio, tramo, radio, centro - mitad, centro + mitad);
            if (contacto < primerContacto)
            {
                primerContacto = contacto;
                blanco = &unidad;
                puntoImpacto = puntoMasCercano(inicio + tramo * contacto, centro - mitad, centro + mitad);
            }
        }
    }

    if (efecto.origen == Origen::Rival && pucara.enVuelo())
    {
        // En el bullet hell cuenta el centro del fuselaje. Comparamos el movimiento
        // relativo de ambos durante el paso, incluso al cruzarse en sentidos opuestos.
        const auto avanceDelAvion = pucara.velocidad() * paso;
        const auto centroAnterior = pucara.posicion() - avanceDelAvion;
        const float contacto = fraccionDeContacto(inicio, tramo - avanceDelAvion, 0.32f + radio,
                                                  centroAnterior, centroAnterior);
        if (contacto < primerContacto)
        {
            if (!pucara.recibirImpacto())
                return false;
            const bool derribado = !pucara.enVuelo();
            efecto = crearImpacto(inicio + tramo * contacto, derribado ? anchoImpacto * 2.6f : anchoImpacto);
            if (derribado)
                reiniciarCargador();
            return true;
        }
    }
    if (blanco)
    {
        blanco->resistencia = efecto.origen == Origen::Jugador ? 0 : blanco->resistencia - 1;
        const float ancho = blanco->resistencia == 0 ? anchoImpacto : anchoImpacto * 0.48f;
        efecto = crearImpacto(puntoImpacto, esBomba ? anchoImpactoBomba : ancho);
        return true;
    }

    efecto.posicion = inicio + tramo;
    if (tocaSuelo)
    {
        efecto = crearImpacto({efecto.posicion.x, alturaDelSuelo}, esBomba ? anchoImpactoBomba : anchoImpacto);
        return true;
    }

    if (esBomba)
        efecto.estela[efecto.muestrasDeEstela] = efecto.posicion;

    // La bomba puede seguir cayendo fuera de cámara. La ráfaga se retira al salir del margen.
    const sf::Vector2f distancia = efecto.posicion - centroCamara;
    return esBomba || (std::abs(distancia.x) <= tamanoVista.x * 0.55f
                       && std::abs(distancia.y) <= tamanoVista.y * 0.55f);
}

void Encuentro::actualizar(float paso, Pucara& pucara, sf::Vector2f centroCamara,
                          sf::Vector2f tamanoVista, bool disparando, bool soltarBomba)
{
    moverCombatientes(paso, centroCamara.x, tamanoVista.x);
    atacar(paso, pucara, sf::FloatRect(centroCamara - tamanoVista / 2.f, tamanoVista));
    esperaBomba -= paso;
    if (pucara.enVuelo())
        actualizarRafagas(paso, pucara, disparando);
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
            sigueActivo = avanzarProyectil(*it, paso, pucara, centroCamara, tamanoVista);

        if (sigueActivo)
            ++it;
        else
            it = efectos.erase(it);
    }
}

void Encuentro::dibujarCombatientes(Dibujo& dibujo) const
{
    for (const Columna& columna : columnas)
    {
        for (const auto& [indice, unidad] : columna.puestos)
        {
            if (unidad.resistencia == 0)
                continue;
            if (columna.tipo == Tipo::Infanteria)
            {
                const auto pies = unidad.posicion - sf::Vector2f{0.f, alturaTropa * 0.5f};
                const auto fase = static_cast<std::int64_t>(tiempoDeMarcha * 5.0) + indice;
                const bool disparando = unidad.aviso > 0.f || unidad.destello > 0.f;
                const int cuadro = disparando ? 2 : static_cast<int>(std::abs(fase % 2));
                dibujo.tropa(pies, columna.aliada, disparando ? unidad.derecha : columna.velocidadX > 0.f, cuadro);
            }
            else
            {
                const auto imagen = columna.tipo == Tipo::Avion ? Imagen::AvionIngles : Imagen::TanqueIngles;
                dibujo.sprite(imagen, unidad.posicion, 0.f, {unidad.derecha ? -1.f : 1.f, 1.f});
            }
            if (!columna.aliada && unidad.aviso > 0.f)
                dibujo.avisoDeDisparo(bocaDeTiro(columna, unidad), 1.f - unidad.aviso / duracionDelAviso);
        }
    }
}

void Encuentro::dibujarEfectos(Dibujo& dibujo) const
{
    for (const Efecto& efecto : efectos)
    {
        if (efecto.origen != Origen::Jugador)
        {
            dibujo.tiroDeBando(efecto.posicion, efecto.grados, efecto.origen == Origen::Aliado);
            continue;
        }
        if (efecto.imagen == Imagen::Bomba)
            dibujo.estelaDeBomba(std::span(efecto.estela).first(efecto.muestrasDeEstela + 1));
        sf::Color color = sf::Color::White;
        if (efecto.imagen == Imagen::Impacto)
            color.a = static_cast<std::uint8_t>(255.f * efecto.tiempoRestante / duracionImpacto);
        dibujo.sprite(efecto.imagen, efecto.posicion, efecto.grados, {efecto.escala, efecto.escala}, color);
    }
}
