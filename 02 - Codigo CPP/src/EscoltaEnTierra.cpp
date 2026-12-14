#include "Encuentro.h"

#include <cmath>
#include <limits>

const Encuentro::Combatiente* Encuentro::soldadoEn(const std::optional<PuestoDeTropa>& puesto) const
{
    if (!puesto)
        return nullptr;
    const auto& soldados = columnas[puesto->columna].puestos;
    const auto it = soldados.find(puesto->indice);
    return it != soldados.end() && it->second.resistencia > 0 ? &it->second : nullptr;
}

std::optional<Encuentro::PuestoDeTropa> Encuentro::tropaCercana(sf::Vector2f desde, bool aliada,
                                                               const sf::FloatRect& vista) const
{
    std::optional<PuestoDeTropa> puesto;
    float menorDistancia = std::numeric_limits<float>::infinity();
    for (std::size_t i = 0; i < columnas.size(); ++i)
    {
        const auto& columna = columnas[i];
        if (!columna.aPie() || columna.aliada != aliada)
            continue;
        for (const auto& [indice, soldado] : columna.puestos)
        {
            const float distancia = (soldado.posicion - desde).lengthSquared();
            if (soldado.resistencia > 0 && vista.contains(soldado.posicion) && distancia < menorDistancia)
            {
                menorDistancia = distancia;
                puesto = PuestoDeTropa{i, indice};
            }
        }
    }
    return puesto;
}

void Encuentro::avanzarEscolta(Combatiente& unidad, Escolta& escolta, float paso, const sf::FloatRect& vista,
                               bool permiteFuego)
{
    const auto* soldado = soldadoEn(escolta.tropa);
    if (!soldado || !vista.contains(soldado->posicion) || std::abs(soldado->posicion.x - unidad.posicion.x) >= 10.f)
    {
        escolta.tropa = tropaCercana(unidad.posicion, false, vista);
        soldado = soldadoEn(escolta.tropa);
    }
    std::optional<sf::Vector2f> propia, contraria;
    if (soldado)
    {
        propia = soldado->posicion;
        if (unidad.modelo == ModeloAereo::Wessex)
            if (const auto* enemigo = soldadoEn(tropaCercana(*propia, true, vista)))
                contraria = enemigo->posicion;
    }
    if (const auto tiro = escolta.vuelo.actualizar(paso, vista, propia, contraria, permiteFuego))
        dispararDesdePatrulla(escolta.vuelo.boca(), *tiro);
    unidad.posicion = escolta.vuelo.posicion();
    unidad.rumbo = escolta.vuelo.rumbo();
}

bool Encuentro::absorberConEscudo(const Combatiente& blanco)
{
    for (auto& [indice, aeronave] : columnas.front().puestos)
    {
        auto* escolta = std::get_if<Escolta>(&aeronave.maniobra);
        if (aeronave.resistencia > 0 && escolta && soldadoEn(escolta->tropa) == &blanco && escolta->vuelo.consumirEscudo())
            return true;
    }
    return false;
}
