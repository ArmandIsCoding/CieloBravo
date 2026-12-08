#include "PasadaVulcan.h"
#include "FlotaBritanica.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace
{
constexpr int bombasPorPasada = 3;
constexpr float avisoInicial = 0.72f;
constexpr float entreBombas = 0.46f;
constexpr float radioDelGiro = 1.65f;
constexpr float largoDelGiro = std::numbers::pi_v<float> * radioDelGiro;
}

void PasadaVulcan::iniciar(sf::Vector2f entrada, bool haciaLaDerecha, float anchoVista)
{
    origen = centro = entrada;
    sentido = haciaLaDerecha ? 1.f : -1.f;
    largo = std::max(20.f, anchoVista + 8.f);
    recorrido = 0.f;
    hastaSoltar = 0.f;
    bombasSueltas = 0;
    tramo = Tramo::Ida;
    avance = {sentido * perfilAereo(ModeloAereo::AvroVulcan).rapidez, 0.f};
}

sf::Vector2f PasadaVulcan::bodega() const
{
    return centro - sf::Vector2f{0.f, perfilAereo(ModeloAereo::AvroVulcan).tamanoDeColision.y * 0.5f};
}

float PasadaVulcan::rumbo() const
{
    return std::atan2(avance.y, avance.x) * (180.f / std::numbers::pi_v<float>);
}

float PasadaVulcan::aviso() const
{
    if (hastaSoltar <= 0.f || bombasSueltas >= bombasPorPasada)
        return 0.f;
    const float duracion = bombasSueltas == 0 ? avisoInicial : entreBombas;
    return 0.10f + 0.90f * std::clamp(1.f - hastaSoltar / duracion, 0.f, 1.f);
}

void PasadaVulcan::mover(float paso)
{
    const float rapidez = perfilAereo(ModeloAereo::AvroVulcan).rapidez;
    recorrido += rapidez * paso;
    if (recorrido < largo)
    {
        centro.x = origen.x + sentido * recorrido;
        return;
    }
    if (recorrido < largo + largoDelGiro)
    {
        tramo = Tramo::Giro;
        // Media vuelta en el extremo del tramo, anclada en el mundo aunque se mueva la cámara.
        const float angulo = (recorrido - largo) / radioDelGiro;
        const float seno = std::sin(angulo);
        const float coseno = std::cos(angulo);
        centro = origen + sf::Vector2f{sentido * (largo + radioDelGiro * seno), radioDelGiro * (1.f - coseno)};
        avance = {sentido * rapidez * coseno, rapidez * seno};
        return;
    }

    if (tramo != Tramo::Regreso)
    {
        hastaSoltar = 0.f;
        bombasSueltas = 0;
    }
    const float vuelta = recorrido - largo - largoDelGiro;
    centro = origen + sf::Vector2f{sentido * (largo - vuelta), 2.f * radioDelGiro};
    avance = {-sentido * rapidez, 0.f};
    tramo = vuelta < largo + 8.f ? Tramo::Regreso : Tramo::Salida;
}

bool PasadaVulcan::actualizar(float paso, const sf::FloatRect& vista, bool permitirBombas)
{
    if (terminada())
        return false;
    mover(paso);
    if (terminada() || tramo == Tramo::Giro || !permitirBombas || !vista.contains(bodega()))
    {
        // Una serie interrumpida se pierde. Si aún no soltó ninguna, al volver
        // a entrar en cuadro debe completar el aviso desde el principio.
        if (bombasSueltas > 0)
            bombasSueltas = bombasPorPasada;
        hastaSoltar = 0.f;
        return false;
    }
    if (bombasSueltas >= bombasPorPasada)
        return false;
    if (hastaSoltar <= 0.f)
    {
        hastaSoltar = avisoInicial;
        return false;
    }
    hastaSoltar -= paso;
    if (hastaSoltar > 0.00001f)
        return false;
    ++bombasSueltas;
    hastaSoltar = entreBombas;
    return true;
}
