#include "Encuentro.h"
#include "ConvoyEvacuacion.h"
#include "Pucara.h"
#include "VistaDelDuelo.h"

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

float contactoConAeronave(sf::Vector2f inicio, sf::Vector2f tramo, float radio, sf::Vector2f anterior,
                          sf::Vector2f actual, sf::Vector2f frente, sf::Vector2f mitad)
{
    const auto local = [&](sf::Vector2f v) { return sf::Vector2f{v.dot(frente), v.dot(frente.perpendicular())}; };
    return fraccionDeContacto(local(inicio - anterior), local(tramo - (actual - anterior)), radio, -mitad, mitad);
}
}

Encuentro::Encuentro(ConvoyEvacuacion* convoy)
    : columnas{{
        {Tipo::Avion, false, 0.f, 0.f, 0.f, {}, {}, {}},
        {Tipo::Tanque, false, -0.8f, 11.75f, 15.f, {0.32f, -0.07f}, {2.03f, 0.83f}, {}},
        {Tipo::Infanteria, true, 0.48f, -1.5f, 10.5f, {}, {0.47f, alturaTropa}, {}},
        {Tipo::Infanteria, false, -0.39f, 5.3f, 11.3f, {}, {0.47f, alturaTropa}, {}},
        {Tipo::Refuerzos, false, 0.f, 0.f, 0.f, {}, {0.47f, alturaTropa}, {}}
    }}, convoy(convoy)
{
    if (convoy)
    {
        reservarZonaDelDuelo = false;
        ubicarTropasDeLaMision();
    }
}

bool Encuentro::patrullaPuedeDisparar(const sf::FloatRect& vista) const
{
    if (convoy)
        return true;
    return respiro <= 0.f && !tanque.enDescanso() && (!reservarZonaDelDuelo
        || (treguaDePatrulla <= 0.f && !(tanque.presente() && vista.contains(tanque.posicion()))));
}

void Encuentro::desembarcarSoldado(sf::Vector2f pies, bool marchaALaDerecha)
{
    // Esta columna sólo contiene tropas que efectivamente salieron de una rampa.
    auto& refuerzos = columnas.back().puestos;
    if (refuerzos.size() >= 24)
    {
        // Al recorrer el nivel varias veces, conservamos las tropas cercanas al nuevo desembarco.
        const auto masLejano = std::ranges::max_element(refuerzos, {}, [&](const auto& puesto) {
            return std::abs(puesto.second.posicion.x - pies.x);
        });
        refuerzos.erase(masLejano);
    }
    auto& soldado = refuerzos[numeroDeRefuerzo++];
    soldado.posicion = pies + sf::Vector2f{0.f, alturaTropa * 0.5f};
    soldado.derecha = marchaALaDerecha;
    soldado.marcha = marchaALaDerecha ? 1.4f : -1.4f;
    soldado.espera = 0.85f;
}

void Encuentro::dispararDesdePatrulla(sf::Vector2f boca, sf::Vector2f velocidad)
{
    disparoDeBando(boca, velocidad, Origen::Rival, 3.6f);
    sonidosDelPaso.push_back({TipoDeSonido::DisparoAjeno, boca});
}

void Encuentro::avanzarAeronave(Combatiente& unidad, float paso, const Pucara& pucara,
                                const sf::FloatRect& vista, bool permiteFuego)
{
    unidad.posicionAnterior = unidad.posicion;
    unidad.brilloDeImpacto = std::max(0.f, unidad.brilloDeImpacto - 6.f * paso);
    unidad.destello = std::max(0.f, unidad.destello - paso);
    if (auto* caza = std::get_if<RivalDeDuelo>(&unidad.maniobra))
    {
        const auto tiro = caza->actualizar(paso, pucara, permiteFuego && vista.contains(caza->bocaDeTiro()));
        unidad.posicion = caza->posicion();
        unidad.rumbo = caza->direccion().angle().asDegrees();
        if (tiro && vista.contains(caza->bocaDeTiro()))
            dispararDesdePatrulla(caza->bocaDeTiro(), *tiro * 18.f);
    }
    else if (auto* pasada = std::get_if<PasadaVulcan>(&unidad.maniobra))
    {
        const auto zonaDeSuelta = convoy ? sf::FloatRect({convoy->cabezaX() - 8.f, alturaDelSuelo}, {37.f, 23.f}) : vista;
        if (pasada->actualizar(paso, zonaDeSuelta, permiteFuego))
        {
            const auto vuelo = pasada->velocidad();
            Efecto bomba{Imagen::Bomba, pasada->bodega(), {vuelo.x, -1.25f}, 0.f,
                         0.78f / Dibujo::medida(Imagen::Bomba).y};
            bomba.origen = Origen::Rival;
            efectos.push_back(bomba);
        }
        unidad.posicion = pasada->posicion();
        unidad.rumbo = pasada->rumbo();
    }
    else if (auto* desembarco = std::get_if<DesembarcoChinook>(&unidad.maniobra))
    {
        if (const auto pies = desembarco->actualizar(paso, convoy || vista.position.y <= alturaDelSuelo + 0.1f))
            desembarcarSoldado(*pies, !unidad.derecha);
        unidad.posicion = desembarco->posicion();
    }
    else if (auto* rasante = std::get_if<HostigamientoRasante>(&unidad.maniobra))
    {
        if (const auto tiro = rasante->actualizar(paso, pucara, vista, permiteFuego))
            dispararDesdePatrulla(rasante->boca(), *tiro);
        unidad.posicion = rasante->posicion();
        unidad.rumbo = rasante->rumbo();
    }
    else if (auto* escolta = std::get_if<Escolta>(&unidad.maniobra))
        avanzarEscolta(unidad, *escolta, paso, vista, permiteFuego);
    else if (auto* scout = std::get_if<RadioDelScout>(&unidad.maniobra))
    {
        const float antes = scout->aviso();
        if (scout->actualizar(paso, pucara, vista, !esperaDeRefuerzo))
        {
            esperaDeRefuerzo = 0.85f;
            unidad.destello = 0.65f;
            radioDeLaEscolta = RadioDeMision::Confirmada;
            sonidosDelPaso.push_back({TipoDeSonido::RadioConfirmada, scout->posicion()});
        }
        else if (scout->aviso() > 0.f)
        {
            radioDeLaEscolta = RadioDeMision::Transmitiendo;
            if (antes < 0.18f && scout->aviso() >= 0.18f)
                sonidosDelPaso.push_back({TipoDeSonido::RadioDetectada, scout->posicion()});
        }
        else if (antes > 0.f)
            radioDeLaEscolta = RadioDeMision::Interrumpida;
        unidad.posicion = scout->posicion();
        unidad.rumbo = scout->rumbo();
    }
}

void Encuentro::moverPatrulla(float paso, Columna& patrulla, const sf::FloatRect& vista, const Pucara& pucara)
{
    constexpr std::array orden{ModeloAereo::Chinook, ModeloAereo::HarrierGR3, ModeloAereo::SeaKing,
        ModeloAereo::AvroVulcan, ModeloAereo::Wessex, ModeloAereo::Lynx, ModeloAereo::Gazelle,
        ModeloAereo::Scout, ModeloAereo::SeaHarrier};
    const float izquierda = vista.position.x;
    const float derecha = izquierda + vista.size.x;
    const bool permiteFuego = pucara.enVuelo() && patrullaPuedeDisparar(vista);
    for (auto& [indice, unidad] : patrulla.puestos)
        if (unidad.resistencia > 0)
            avanzarAeronave(unidad, paso, pucara, vista, permiteFuego);
    std::erase_if(patrulla.puestos, [&](const auto& puesto) {
        const auto& unidad = puesto.second;
        if (unidad.resistencia <= 0)
        {
            if (unidad.modelo == ModeloAereo::Scout && radioDeLaEscolta != RadioDeMision::Confirmada)
                radioDeLaEscolta = RadioDeMision::Interrumpida;
            return true;
        }
        if (const auto* caza = std::get_if<RivalDeDuelo>(&unidad.maniobra))
        {
            const float margen = caza->enRetirada() ? 4.f : 48.f;
            return !pucara.enVuelo() || !sf::FloatRect(vista.position - sf::Vector2f{margen, margen},
                vista.size + sf::Vector2f{2.f * margen, 2.f * margen}).contains(unidad.posicion);
        }
        if (const auto* pasada = std::get_if<PasadaVulcan>(&unidad.maniobra); pasada && pasada->terminada())
            return true;
        if (const auto* escolta = std::get_if<Escolta>(&unidad.maniobra); escolta && escolta->vuelo.terminada())
            return true;
        if (convoy)
            return std::abs(unidad.posicion.x - convoy->cabezaX()) > 86.f;
        return unidad.posicion.x < izquierda - 16.f || unidad.posicion.x > derecha + 16.f;
    });

    if (!pucara.enVuelo())
    {
        esperaDeRefuerzo.reset();
        return;
    }
    if (convoy)
    {
        programarPatrullaDeMision(paso, patrulla, vista, pucara);
        return;
    }
    hastaSiguienteAeronave -= paso;
    if (esperaDeRefuerzo)
    {
        *esperaDeRefuerzo -= paso;
        // Los refuerzos pueden entrar durante la tregua; sus armas respetan el descanso del duelo.
        if (*esperaDeRefuerzo <= 0.f && patrulla.puestos.size() < 3)
        {
            const auto modelo = vista.position.y <= alturaDelSuelo + 0.1f
                ? ModeloAereo::Chinook : ModeloAereo::HarrierGR3;
            incorporarAeronave(patrulla, modelo, vista, pucara).destello = 2.f;
            esperaDeRefuerzo.reset();
            hastaSiguienteAeronave = std::max(hastaSiguienteAeronave, 2.1f);
        }
        return; // La llamada reserva la próxima plaza libre, sin saltar una patrulla regular.
    }
    if (hastaSiguienteAeronave > 0.f || patrulla.puestos.size() >= 3)
        return;
    incorporarAeronave(patrulla, orden[siguienteModelo], vista, pucara);
    siguienteModelo = (siguienteModelo + 1) % orden.size();
    hastaSiguienteAeronave = 4.2f;
}

Encuentro::Combatiente& Encuentro::incorporarAeronave(Columna& patrulla, ModeloAereo modelo,
                                                     const sf::FloatRect& vista, const Pucara& pucara,
                                                     std::optional<sf::Vector2f> entrada)
{
    auto& unidad = patrulla.puestos[numeroDePasada++];
    unidad.modelo = modelo;
    const auto& perfil = perfilAereo(modelo);
    unidad.derecha = pucara.sentidoDeVuelo() < 0.f;
    // Cuando el terreno queda fuera de cuadro, el Scout patrulla la franja de vuelo del jugador.
    const float franjaInferior = modelo == ModeloAereo::Scout && vista.position.y > alturaDelSuelo + 0.1f ? 0.42f : 0.17f;
    const float altura = std::clamp(alturaDelSuelo + perfil.altura, vista.position.y + vista.size.y * franjaInferior,
                                    vista.position.y + vista.size.y * 0.82f);
    unidad.posicion = {vista.position.x + (unidad.derecha ? -4.f : vista.size.x + 4.f), altura};
    if (entrada)
    {
        unidad.posicion = *entrada;
        unidad.derecha = false;
    }
    unidad.posicionAnterior = unidad.posicion;
    unidad.rumbo = unidad.derecha ? 0.f : 180.f;
    if (unidad.modelo == ModeloAereo::SeaHarrier || unidad.modelo == ModeloAereo::HarrierGR3)
        unidad.maniobra.emplace<RivalDeDuelo>().iniciarPatrulla(unidad.modelo, unidad.posicion, pucara);
    else if (unidad.modelo == ModeloAereo::AvroVulcan)
        unidad.maniobra.emplace<PasadaVulcan>().iniciar(unidad.posicion, unidad.derecha, vista.size.x);
    else if (unidad.modelo == ModeloAereo::Chinook)
        unidad.maniobra.emplace<DesembarcoChinook>().iniciar(unidad.posicion, unidad.derecha);
    else if (modelo == ModeloAereo::Lynx || modelo == ModeloAereo::Gazelle)
    {
        auto& rasante = unidad.maniobra.emplace<HostigamientoRasante>();
        rasante.iniciar(modelo, unidad.posicion, unidad.derecha);
        unidad.posicion = unidad.posicionAnterior = rasante.posicion();
    }
    else if (modelo == ModeloAereo::SeaKing || modelo == ModeloAereo::Wessex)
        unidad.maniobra.emplace<Escolta>().vuelo.iniciar(modelo, unidad.posicion, unidad.derecha);
    else if (modelo == ModeloAereo::Scout)
        unidad.maniobra.emplace<RadioDelScout>().iniciar(unidad.posicion, unidad.derecha);
    unidad.resistencia = perfil.resistencia;
    return unidad;
}

void Encuentro::moverCombatientes(float paso, const sf::FloatRect& vista, const Pucara& pucara)
{
    tiempoDeMarcha += paso;
    const float alturaTanque = alturaDelSuelo + Dibujo::medida(Imagen::TanqueIngles).y * 0.5f;
    for (Columna& columna : columnas)
    {
        if (columna.tipo == Tipo::Avion)
        {
            moverPatrulla(paso, columna, vista, pucara);
            continue;
        }
        if (columna.tipo == Tipo::Refuerzos)
        {
            std::erase_if(columna.puestos, [](const auto& p) { return p.second.resistencia <= 0; });
            for (auto& [indice, unidad] : columna.puestos)
                unidad.posicion.x += unidad.marcha * paso;
            continue;
        }
        if (convoy)
            continue;
        if (reservarZonaDelDuelo && columna.tipo == Tipo::Tanque)
        {
            columna.puestos.clear();
            continue;
        }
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
                    unidad.marcha = columna.velocidadX;
                    unidad.resistencia = columna.tipo == Tipo::Tanque ? 3 : 2;
                    unidad.espera = 0.18f + 0.13f * ((fase + static_cast<unsigned>(columna.tipo) * 3u) % 7u);
                }
                unidad.presente = true;
                unidad.posicion.x = static_cast<float>(origen + indice * static_cast<double>(columna.separacion));
                unidad.posicion.y = columna.tipo == Tipo::Tanque ? alturaTanque : alturaDelSuelo + alturaTropa / 2.f;
            }
        };
        poblar(vista.position.x + vista.size.x / 2.f, vista.size.x / 2.f + 24.f);
        // Una bomba que quedó atrás conserva sus posibles blancos sin poblar todo el valle entre ambos.
        for (const Efecto& efecto : efectos)
            if (efecto.imagen == Imagen::Bomba && efecto.posicion.y < alturaTanque + 3.f)
                poblar(efecto.posicion.x, 3.f);
        std::erase_if(columna.puestos, [](const auto& puesto) { return !puesto.second.presente; });
    }
}

std::optional<sf::Vector2f> Encuentro::buscarObjetivo(const Columna& columna, const Combatiente& tirador,
                                                      const Pucara& pucara, const sf::FloatRect& vista) const
{
    const sf::Vector2f desde = tirador.posicion;
    const float alcance = columna.aPie() ? 13.f : 21.f;
    auto alAlcance = [&](sf::Vector2f punto) {
        const sf::Vector2f delta = punto - desde;
        const float distancia = delta.lengthSquared();
        return vista.contains(punto) && distancia >= 2.f && distancia <= alcance * alcance;
    };
    std::optional<sf::Vector2f> objetivo;
    float mejorDistancia = alcance * alcance;
    if (convoy && !columna.aliada)
        if (const auto vehiculo = objetivoEnElConvoy(desde))
            return vehiculo;
    const bool puedeBuscarAlPucara = !reservarZonaDelDuelo
        || (columna.tipo == Tipo::Refuerzos && patrullaPuedeDisparar(vista));
    if (puedeBuscarAlPucara && !columna.aliada && pucara.enVuelo() && alAlcance(pucara.posicion()))
    {
        objetivo = pucara.posicion();
        if (!columna.aPie())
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
    if (columna.tipo == Tipo::Tanque)
        return TanqueDeDuelo::bocaEn(unidad.posicion, unidad.derecha);
    return unidad.posicion + sf::Vector2f{sentido * 0.34f, 0.04f};
}

void Encuentro::atacar(float paso, const Pucara& pucara, const sf::FloatRect& vista)
{
    const float intensidad = std::clamp(static_cast<float>((tiempoDeMarcha - 5.0) / 20.0), 0.f, 1.f);
    const auto zonaDeTierra = convoy ? vistaDelConvoy() : vista;
    for (auto& columna : columnas)
    {
        if (columna.tipo == Tipo::Avion)
            continue; // Cada piloto decide si dispara mientras avanza su maniobra.
        for (auto& [indice, unidad] : columna.puestos)
        {
            unidad.destello = std::max(0.f, unidad.destello - paso);
            if (unidad.resistencia == 0 || !zonaDeTierra.contains(unidad.posicion)
                || respiro > 0.f || tanque.enDescanso())
            {
                unidad.aviso = 0.f;
                continue;
            }
            if (unidad.aviso > 0.f)
            {
                unidad.aviso -= paso;
                if (unidad.aviso <= 0.f && zonaDeTierra.contains(bocaDeTiro(columna, unidad)))
                {
                    lanzarSalva(columna, unidad);
                    unidad.destello = 0.16f;
                    const float pausa = columna.aPie() ? 1.4f : 2.15f;
                    unidad.espera = pausa * (1.f - 0.25f * intensidad) + 0.13f * (static_cast<unsigned>(indice) % 4u);
                }
                continue;
            }
            unidad.espera -= paso;
            if (unidad.espera > 0.f)
                continue;
            const auto objetivo = buscarObjetivo(columna, unidad, pucara, zonaDeTierra);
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

void Encuentro::disparoDeBando(sf::Vector2f boca, sf::Vector2f velocidad, Origen origen, float duracion, bool amenazaAlConvoy)
{
    Efecto tiro{Imagen::Disparo, boca, velocidad, velocidad.angle().asDegrees(), 1.f};
    tiro.origen = origen;
    tiro.amenazaAlConvoy = amenazaAlConvoy;
    tiro.tiempoRestante = duracion;
    efectos.push_back(tiro);
}

void Encuentro::avanzarDuelo(float paso, const Pucara& pucara, const sf::FloatRect& vista)
{
    if (!pucara.enVuelo())
    {
        if (duelo != FaseDelDuelo::Entrada)
        {
            rival.retirar();
            tanque = {};
            tanqueDesplegado = false;
            respiro = 0.f;
            duelo = FaseDelDuelo::Entrada;
            std::erase_if(efectos, [](const Efecto& efecto) {
                return efecto.imagen == Imagen::Disparo || (efecto.imagen == Imagen::Bomba && efecto.origen == Origen::Rival);
            });
        }
        return;
    }
    if (duelo == FaseDelDuelo::Entrada)
    {
        rival.iniciar(pucara);
        treguaDePatrulla = 12.f;
        duelo = FaseDelDuelo::EnCurso;
    }
    treguaDePatrulla = std::max(0.f, treguaDePatrulla - paso);
    if (duelo == FaseDelDuelo::Superado)
        return;

    respiro = std::max(0.f, respiro - paso);
    if (!tanqueDesplegado && (rival.pasadas() > 0 || !rival.activo()))
    {
        // Cada tercer panorama es la puna. Colocamos el tanque una sola vez,
        // junto a la ruta que tenemos por delante, también al volver hacia el oeste.
        const float ancho = Dibujo::medida(Imagen::Puna).x / Dibujo::paralajeDelValle;
        const float sentido = pucara.sentidoDeVuelo();
        const float puesto = pucara.posicion().x + sentido * 22.f;
        const float centroPuna = (2.f + 3.f * std::round((puesto / ancho - 2.f) / 3.f)) * ancho;
        const float avanceSobreLaPuna = sentido * (puesto - centroPuna) / ancho;
        if (avanceSobreLaPuna >= -0.26f && avanceSobreLaPuna <= 0.50f && vista.position.y < alturaDelSuelo + 1.f)
        {
            tanque.desplegar(puesto);
            tanqueDesplegado = true;
        }
    }
    if (tanque.presente())
    {
        if (const auto abanico = tanque.actualizar(paso, pucara.posicion(), vista.contains(tanque.boca()) && respiro <= 0.f))
        {
            sonidosDelPaso.push_back({TipoDeSonido::DisparoAjeno, tanque.boca()});
            for (const auto velocidad : *abanico)
                disparoDeBando(tanque.boca(), velocidad, Origen::Rival, 4.f);
        }
    }
    const bool permitirRafaga = vista.contains(rival.bocaDeTiro()) && !tanque.enDescanso() && respiro <= 0.f;
    if (const auto tiro = rival.actualizar(paso, pucara, permitirRafaga, tanque.aviso() > 0.f);
        tiro && vista.contains(rival.bocaDeTiro()))
    {
        disparoDeBando(rival.bocaDeTiro(), *tiro * 18.f, Origen::Rival, 3.6f);
        sonidosDelPaso.push_back({TipoDeSonido::DisparoAjeno, rival.bocaDeTiro()});
    }
    if (!rival.activo() && tanqueDesplegado && !tanque.presente() && respiro <= 0.f)
        duelo = FaseDelDuelo::Superado;
}

void Encuentro::lanzarSalva(const Columna& columna, const Combatiente& unidad)
{
    const auto boca = bocaDeTiro(columna, unidad);
    sonidosDelPaso.push_back({TipoDeSonido::DisparoAjeno, boca});
    const bool amenaza = convoy && !columna.aliada;
    const float rapidez = amenaza ? 10.f : (columna.aPie() ? 6.8f : 9.f);
    disparoDeBando(boca, unidad.direccionDeTiro * rapidez, columna.aliada ? Origen::Aliado : Origen::Rival, 3.6f, amenaza);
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
        const auto boca = pucara.anclaje({1.57f, 0.f});
        efectos.push_back({imagen, boca, direccion * (21.f + avanceDelAvion),
                           pucara.rumbo(), 0.58f / medida.x});
        sonidosDelPaso.push_back({TipoDeSonido::DisparoPropio, boca});
    }
}

Encuentro::Efecto Encuentro::crearImpacto(sf::Vector2f punto, float ancho, TipoDeSonido sonido)
{
    sonidosDelPaso.push_back({sonido, punto});
    switch (sonido)
    {
    case TipoDeSonido::ExplosionBomba: explosiones.emitir(punto, TipoDeExplosion::Bomba); break;
    case TipoDeSonido::Derribo: explosiones.emitir(punto, TipoDeExplosion::Derribo); break;
    case TipoDeSonido::Choque: explosiones.emitir(punto, TipoDeExplosion::Choque); break;
    default: break;
    }
    const float duracionChispa = sonido == TipoDeSonido::Impacto ? duracionImpacto : 0.f;
    return {Imagen::Impacto, punto, {}, 0.f, ancho / Dibujo::medida(Imagen::Impacto).x, duracionChispa};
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

    if (efecto.origen != Origen::Jugador && !esBomba)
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
    const Columna* columnaBlanco = nullptr;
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
            const bool aerea = columna.tipo == Tipo::Avion;
            const sf::Vector2f centro = aerea ? unidad.posicionAnterior : unidad.posicion + desplazamiento;
            const sf::Vector2f mitad = (aerea ? perfilAereo(unidad.modelo).tamanoDeColision : columna.tamanoDeColision) * 0.5f;
            const float contacto = aerea
                ? contactoConAeronave(inicio, tramo, radio, unidad.posicionAnterior, unidad.posicion,
                                      sf::Vector2f{1.f, 0.f}.rotatedBy(sf::degrees(unidad.rumbo)), mitad)
                : fraccionDeContacto(inicio, tramo, radio, centro - mitad, centro + mitad);
            if (contacto < primerContacto)
            {
                primerContacto = contacto;
                blanco = &unidad;
                columnaBlanco = &columna;
                puntoImpacto = aerea ? inicio + tramo * contacto
                    : puntoMasCercano(inicio + tramo * contacto, centro - mitad, centro + mitad);
            }
        }
    }

    std::optional<std::size_t> vehiculoAlcanzado;
    if (convoy && efecto.origen == Origen::Rival && (esBomba || efecto.amenazaAlConvoy))
    {
        const auto& vehiculos = convoy->vehiculos();
        for (std::size_t i = 0; i < vehiculos.size(); ++i)
        {
            const auto& vehiculo = vehiculos[i];
            if (!vehiculo.activo())
                continue;
            const auto mitad = ConvoyEvacuacion::semiextension(i);
            const auto avance = vehiculo.centro - vehiculo.centroAnterior;
            const float contacto = fraccionDeContacto(inicio, tramo - avance, radio,
                vehiculo.centroAnterior - mitad, vehiculo.centroAnterior + mitad);
            if (contacto < primerContacto)
            {
                primerContacto = contacto;
                vehiculoAlcanzado = i;
            }
        }
    }

    enum class BlancoDeDuelo { Ninguno, Avion, Tanque };
    auto blancoDeDuelo = BlancoDeDuelo::Ninguno;
    if (proyectilAliado && rival.activo())
    {
        // La caja gira con el fuselaje. Barrer en su marco de referencia también
        // detecta un disparo que lo cruza de frente entre dos cuadros.
        const sf::Vector2f mitad = perfilAereo(ModeloAereo::SeaHarrier).tamanoDeColision * 0.5f;
        const float t = contactoConAeronave(inicio, tramo, radio, rival.posicionAnterior(), rival.posicion(),
                                            rival.direccion(), mitad);
        if (t < primerContacto)
        {
            primerContacto = t;
            blancoDeDuelo = BlancoDeDuelo::Avion;
        }
    }
    if (proyectilAliado && tanque.presente())
    {
        const auto caja = tanque.caja();
        const float t = fraccionDeContacto(inicio, tramo, radio, caja.position, caja.position + caja.size);
        if (t < primerContacto)
        {
            primerContacto = t;
            blancoDeDuelo = BlancoDeDuelo::Tanque;
        }
    }
    if (blancoDeDuelo != BlancoDeDuelo::Ninguno)
    {
        const int dano = esBomba ? 4 : 1;
        bool destruido;
        if (blancoDeDuelo == BlancoDeDuelo::Avion)
            destruido = rival.recibirImpacto(dano);
        else
        {
            tanque.recibirImpacto(dano);
            destruido = !tanque.presente();
        }
        if (destruido)
            respiro = 2.7f;
        const auto golpe = destruido ? TipoDeSonido::Derribo : TipoDeSonido::Impacto;
        efecto = crearImpacto(inicio + tramo * primerContacto, destruido ? anchoImpactoBomba : anchoImpacto,
                              esBomba ? TipoDeSonido::ExplosionBomba : golpe);
        return true;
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
            if (esBomba)
            {
                detonarBombaRival(efecto, inicio + tramo * contacto, pucara);
                return true;
            }
            if (!pucara.recibirImpacto())
                return false;
            const bool derribado = !pucara.enVuelo();
            efecto = crearImpacto(inicio + tramo * contacto, derribado ? anchoImpacto * 2.6f : anchoImpacto,
                                  derribado ? TipoDeSonido::Choque : TipoDeSonido::Impacto);
            if (derribado)
                reiniciarCargador();
            return true;
        }
    }
    if (vehiculoAlcanzado)
    {
        const auto punto = inicio + tramo * primerContacto;
        if (esBomba)
            detonarBombaRival(efecto, punto, pucara, vehiculoAlcanzado);
        else
        {
            danarVehiculo(*vehiculoAlcanzado, 1, punto);
            efecto = crearImpacto(punto, anchoImpacto, TipoDeSonido::Impacto);
        }
        return true;
    }
    if (blanco)
    {
        if (esBomba && efecto.origen == Origen::Rival)
        {
            detonarBombaRival(efecto, puntoImpacto, pucara);
            return true;
        }
        if (!esBomba && columnaBlanco->aPie() && !columnaBlanco->aliada && absorberConEscudo(*blanco))
        {
            efecto = crearImpacto(puntoImpacto, anchoImpacto, TipoDeSonido::Impacto);
            return true;
        }
        if (auto* caza = std::get_if<RivalDeDuelo>(&blanco->maniobra))
        {
            caza->recibirImpacto(esBomba ? blanco->resistencia : 1);
            blanco->resistencia = caza->integridad();
        }
        else if (esBomba || (efecto.origen == Origen::Jugador && columnaBlanco->tipo != Tipo::Avion))
            blanco->resistencia = 0;
        else
            --blanco->resistencia;
        blanco->brilloDeImpacto = 1.f;
        const float ancho = blanco->resistencia == 0 ? anchoImpacto : anchoImpacto * 0.48f;
        const auto golpe = blanco->resistencia == 0 && !columnaBlanco->aPie()
            ? TipoDeSonido::Derribo : TipoDeSonido::Impacto;
        efecto = crearImpacto(puntoImpacto, esBomba ? anchoImpactoBomba : ancho,
                              esBomba ? TipoDeSonido::ExplosionBomba : golpe);
        return true;
    }

    efecto.posicion = inicio + tramo;
    if (tocaSuelo)
    {
        const sf::Vector2f punto{efecto.posicion.x, alturaDelSuelo};
        if (esBomba && efecto.origen == Origen::Rival)
            detonarBombaRival(efecto, punto, pucara);
        else
            efecto = crearImpacto(punto, esBomba ? anchoImpactoBomba : anchoImpacto,
                                  esBomba ? TipoDeSonido::ExplosionBomba : TipoDeSonido::Impacto);
        return true;
    }

    if (esBomba)
        efecto.estela[efecto.muestrasDeEstela] = efecto.posicion;

    // La bomba puede seguir cayendo fuera de cámara. La ráfaga se retira al salir del margen.
    const sf::Vector2f distancia = efecto.posicion - centroCamara;
    const bool sigueEnLaEscolta = convoy && (efecto.amenazaAlConvoy || efecto.origen == Origen::Aliado)
        && vistaDelConvoy().contains(efecto.posicion);
    return esBomba || sigueEnLaEscolta
        || (std::abs(distancia.x) <= tamanoVista.x * 0.55f
                       && std::abs(distancia.y) <= tamanoVista.y * 0.55f);
}

void Encuentro::detonarBombaRival(Efecto& bomba, sf::Vector2f punto, Pucara& pucara,
                                 std::optional<std::size_t> impactoDirecto)
{
    constexpr float radio = 1.2f;
    if (convoy)
    {
        const auto& vehiculos = convoy->vehiculos();
        for (std::size_t i = 0; i < vehiculos.size(); ++i)
        {
            const auto mitad = ConvoyEvacuacion::semiextension(i);
            const auto centro = vehiculos[i].centro;
            if (!vehiculos[i].activo())
                continue;
            if (impactoDirecto == i)
                danarVehiculo(i, 2, punto);
            else if ((punto - puntoMasCercano(punto, centro - mitad, centro + mitad)).lengthSquared() <= radio * radio)
                danarVehiculo(i, 1, punto);
        }
    }
    for (auto& columna : columnas)
        if (columna.aliada)
            for (auto& [indice, unidad] : columna.puestos)
                if ((unidad.posicion - punto).lengthSquared() <= radio * radio)
                    unidad.resistencia = 0;
    if (pucara.enVuelo() && (pucara.posicion() - punto).lengthSquared() <= radio * radio)
        if (pucara.recibirImpacto() && !pucara.enVuelo())
            reiniciarCargador();
    bomba = crearImpacto(punto, anchoImpactoBomba, TipoDeSonido::ExplosionBomba);
}

std::span<const EventoSonoro> Encuentro::actualizar(float paso, Pucara& pucara, sf::Vector2f centroCamara,
    sf::Vector2f tamanoVista, bool disparando, bool soltarBomba, std::optional<sf::Vector2f> choqueConSuelo)
{
    sonidosDelPaso.clear();
    explosiones.actualizar(paso);
    if (choqueConSuelo)
    {
        efectos.push_back(crearImpacto(*choqueConSuelo, anchoImpacto * 2.6f, TipoDeSonido::Choque));
        reiniciarCargador();
    }
    const sf::FloatRect vista(centroCamara - tamanoVista / 2.f, tamanoVista);
    if (!convoy)
    {
        avanzarDuelo(paso, pucara, vista);
        // Si quedó un tanque atrás, recuperamos el tráfico del resto del valle;
        // al volver al puesto siguen allí el mismo tanque y el daño que recibió.
        reservarZonaDelDuelo = duelo != FaseDelDuelo::Superado
            && (rival.activo() || !tanqueDesplegado || !tanque.presente()
                || std::abs(tanque.posicion().x - centroCamara.x) < tamanoVista.x * 0.5f + 20.f);
    }
    moverCombatientes(paso, vista, pucara);
    atacar(paso, pucara, vista);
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
    return sonidosDelPaso;
}

void Encuentro::dibujarCombatientes(Dibujo& dibujo) const
{
    for (const Columna& columna : columnas)
    {
        for (const auto& [indice, unidad] : columna.puestos)
        {
            if (unidad.resistencia == 0)
                continue;
            if (columna.aPie())
            {
                const auto pies = unidad.posicion - sf::Vector2f{0.f, alturaTropa * 0.5f};
                const auto fase = static_cast<std::int64_t>(tiempoDeMarcha * 5.0) + indice;
                const bool disparando = unidad.aviso > 0.f || unidad.destello > 0.f;
                const int cuadro = disparando ? 2 : static_cast<int>(std::abs(fase % 2));
                dibujo.tropa(pies, columna.aliada, disparando ? unidad.derecha : unidad.marcha > 0.f, cuadro);
            }
            else if (columna.tipo == Tipo::Avion)
            {
                dibujo.aeronave(unidad.modelo, unidad.posicion, unidad.rumbo,
                    static_cast<float>(tiempoDeMarcha) + static_cast<float>(indice % 9), unidad.brilloDeImpacto);
                if (const auto* caza = std::get_if<RivalDeDuelo>(&unidad.maniobra); caza && caza->aviso() > 0.f)
                    dibujo.avisoDeDisparo(caza->bocaDeTiro(), caza->aviso());
                if (const auto* pasada = std::get_if<PasadaVulcan>(&unidad.maniobra); pasada && pasada->aviso() > 0.f)
                    dibujo.avisoDeDisparo(pasada->bodega(), pasada->aviso());
                if (const auto* rasante = std::get_if<HostigamientoRasante>(&unidad.maniobra); rasante && rasante->aviso() > 0.f)
                    dibujo.avisoDeDisparo(rasante->boca(), rasante->aviso());
                if (const auto* escolta = std::get_if<Escolta>(&unidad.maniobra))
                {
                    if (escolta->vuelo.aviso() > 0.f)
                        dibujo.avisoDeDisparo(escolta->vuelo.boca(), escolta->vuelo.aviso());
                    if (escolta->vuelo.escudoActivo())
                        if (const auto* tropa = soldadoEn(escolta->tropa))
                            dibujo.escudoDeTropa(unidad.posicion, tropa->posicion);
                }
                if (unidad.destello > 0.f)
                    dibujo.senalDeRadio(unidad.posicion, 1.f);
                else if (const auto* scout = std::get_if<RadioDelScout>(&unidad.maniobra); scout && scout->aviso() > 0.f)
                    dibujo.senalDeRadio(unidad.posicion, scout->aviso());
            }
            else
            {
                dibujo.sprite(Imagen::TanqueIngles, unidad.posicion, 0.f, {unidad.derecha ? -1.f : 1.f, 1.f});
            }
            if (!columna.aliada && unidad.aviso > 0.f)
                dibujo.avisoDeDisparo(bocaDeTiro(columna, unidad), 1.f - unidad.aviso / duracionDelAviso);
        }
    }
    if (tanque.presente())
        VistaDelDuelo::tanque(dibujo, tanque.posicion(), tanque.miraALaDerecha(), tanque.boca(),
            tanque.aviso() > 0.f ? tanque.aviso() : -1.f, tanque.bordesDelCorredor());
    if (rival.activo())
        VistaDelDuelo::rival(dibujo, rival.posicion(), rival.direccion().angle().asDegrees(),
            rival.bocaDeTiro(), rival.aviso() > 0.f ? rival.aviso() : -1.f, rival.destello());
}

void Encuentro::dibujarEfectos(Dibujo& dibujo) const
{
    explosiones.dibujar(dibujo);
    for (const Efecto& efecto : efectos)
    {
        if (efecto.origen == Origen::Rival)
            continue;
        if (efecto.origen == Origen::Aliado)
        {
            dibujo.tiroDeBando(efecto.posicion, efecto.grados, true);
            continue;
        }
        if (efecto.imagen == Imagen::Bomba)
            dibujo.estelaDeBomba(std::span(efecto.estela).first(efecto.muestrasDeEstela + 1));
        sf::Color color = sf::Color::White;
        if (efecto.imagen == Imagen::Impacto)
            color.a = static_cast<std::uint8_t>(255.f * efecto.tiempoRestante / duracionImpacto);
        dibujo.sprite(efecto.imagen, efecto.posicion, efecto.grados, {efecto.escala, efecto.escala}, color);
    }
    // El contorno de las trazadoras hostiles queda visible sobre polvo, destellos y tiros amigos.
    for (const Efecto& efecto : efectos)
    {
        if (efecto.origen != Origen::Rival)
            continue;
        if (efecto.imagen == Imagen::Bomba)
        {
            dibujo.estelaDeBomba(std::span(efecto.estela).first(efecto.muestrasDeEstela + 1), true);
            dibujo.sprite(Imagen::Bomba, efecto.posicion, efecto.grados, {efecto.escala, efecto.escala},
                          sf::Color(255, 166, 145));
        }
        else
            dibujo.tiroDeBando(efecto.posicion, efecto.grados, false);
    }
}
