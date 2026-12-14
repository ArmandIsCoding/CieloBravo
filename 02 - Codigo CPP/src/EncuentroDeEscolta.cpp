#include "Encuentro.h"
#include "ConvoyEvacuacion.h"
#include "RutaDeEvacuacion.h"

namespace
{
struct Llegada
{
    float posicion;
    ModeloAereo modelo;
};

constexpr float pueblo = RutaDeEvacuacion::limiteDeSerranias;
constexpr float puna = RutaDeEvacuacion::limiteDelPueblo;
constexpr std::array llegadas{
    Llegada{8.f, ModeloAereo::Lynx},
    Llegada{93.f, ModeloAereo::Gazelle},
    Llegada{177.f, ModeloAereo::SeaKing},
    Llegada{245.f, ModeloAereo::Lynx},
    Llegada{323.f, ModeloAereo::Wessex},
    Llegada{401.f, ModeloAereo::Gazelle},
    Llegada{pueblo + 23.f, ModeloAereo::Scout},
    Llegada{pueblo + 133.f, ModeloAereo::SeaKing},
    Llegada{pueblo + 224.f, ModeloAereo::Wessex},
    Llegada{pueblo + 315.f, ModeloAereo::Gazelle},
    Llegada{pueblo + 412.f, ModeloAereo::HarrierGR3},
    Llegada{puna + 35.f, ModeloAereo::AvroVulcan},
    Llegada{puna + 35.f, ModeloAereo::SeaHarrier},
    Llegada{puna + 165.f, ModeloAereo::Lynx},
    Llegada{puna + 260.f, ModeloAereo::HarrierGR3},
    Llegada{puna + 346.f, ModeloAereo::AvroVulcan},
    Llegada{puna + 346.f, ModeloAereo::SeaHarrier}
};
}

void Encuentro::ubicarTropasDeLaMision()
{
    constexpr std::array puestos{74.f, 208.f, 352.f, pueblo + 90.f, pueblo + 252.f,
                                 pueblo + 420.f, puna + 133.f, puna + 236.f, puna + 408.f};
    for (std::size_t i = 0; i < puestos.size(); ++i)
    {
        for (auto& columna : columnas)
        {
            if (columna.tipo != Tipo::Infanteria)
                continue;
            auto& soldado = columna.puestos[static_cast<std::int64_t>(i)];
            soldado.posicion = {puestos[i] + (columna.aliada ? -6.f : 0.f), alturaDelSuelo + columna.tamanoDeColision.y / 2.f};
            soldado.derecha = columna.aliada;
            soldado.espera = columna.aliada ? 0.85f : 0.35f;
        }
    }
}

sf::FloatRect Encuentro::vistaDelConvoy() const
{
    return {{convoy->cabezaX() - 21.f, alturaDelSuelo - 1.f}, {47.f, 24.f}};
}

std::optional<sf::Vector2f> Encuentro::objetivoEnElConvoy(sf::Vector2f desde) const
{
    for (const auto& vehiculo : convoy->vehiculos())
    {
        const float falta = desde.x - vehiculo.centro.x;
        if (vehiculo.activo() && falta >= 2.5f && falta <= 10.f)
            return vehiculo.centro + sf::Vector2f{falta * 0.55f, 0.f};
    }
    return std::nullopt;
}

void Encuentro::programarPatrullaDeMision(float paso, Columna& patrulla, const sf::FloatRect& vista, const Pucara& pucara)
{
    const float cabeza = convoy->cabezaX();
    if (esperaDeRefuerzo)
    {
        *esperaDeRefuerzo -= paso;
        if (*esperaDeRefuerzo <= 0.f && patrulla.puestos.size() < 3)
        {
            // El apoyo aparece más adelante en la ruta aunque el jugador haya subido.
            incorporarAeronave(patrulla, ModeloAereo::Chinook, vista, pucara,
                               sf::Vector2f{cabeza + 33.f, alturaDelSuelo + 7.4f}).destello = 2.f;
            esperaDeRefuerzo.reset();
        }
    }
    while (siguienteEncuentroDeMision < llegadas.size() && patrulla.puestos.size() < 3)
    {
        const auto llegada = llegadas[siguienteEncuentroDeMision];
        if (cabeza < llegada.posicion)
            break;
        const auto modelo = llegada.modelo;
        const float altura = alturaDelSuelo + perfilAereo(modelo).altura;
        const float adelante = modelo == ModeloAereo::AvroVulcan ? 40.f : 25.f;
        incorporarAeronave(patrulla, modelo, vista, pucara, sf::Vector2f{cabeza + adelante, altura});
        ++siguienteEncuentroDeMision;
    }
}

void Encuentro::danarVehiculo(std::size_t indice, int dano, sf::Vector2f punto)
{
    if (convoy->aplicarImpacto(indice, dano) && convoy->vehiculos()[indice].integridad == 0)
    {
        explosiones.emitir(punto, TipoDeExplosion::Derribo);
        sonidosDelPaso.push_back({TipoDeSonido::Derribo, punto});
    }
}
