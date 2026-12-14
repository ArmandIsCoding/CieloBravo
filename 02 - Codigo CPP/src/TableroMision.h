#pragma once

#include "HelicopteroDeRescate.h"
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

#include <array>
#include <string_view>

enum class PantallaMision { Introduccion, Vuelo, Victoria, Derrota };
enum class EstadoVehiculoEnTablero { EnRuta, Llego, Perdido };
enum class RadioEnTablero { Silencio, Transmitiendo, Interrumpida, Confirmada };

struct VehiculoEnTablero
{
    EstadoVehiculoEnTablero estado = EstadoVehiculoEnTablero::EnRuta;
    int integridad = 0;
    int integridadMaxima = 1;
};

struct VistaDeMision
{
    PantallaMision fase = PantallaMision::Introduccion;
    TramoDeMision tramo = TramoDeMision::Serranias;
    std::array<VehiculoEnTablero, 3> vehiculos{};
    float progreso = 0.f;
    int integridadPucara = 3;
    float tiempo = 0.f;
    bool lejos = false;
    int direccionDelConvoy = 0; // -1 a la izquierda, 0 debajo, 1 a la derecha.
    RadioEnTablero radio = RadioEnTablero::Silencio;
    EstadoDeRescate rescate;
    std::wstring_view resultado;
};

class TableroMision
{
public:
    TableroMision();
    void dibujar(sf::RenderTarget& destino, const VistaDeMision& mision) const;

private:
    sf::Font fuente;
};
