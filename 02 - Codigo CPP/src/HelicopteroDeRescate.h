#pragma once

#include "RutaDeEvacuacion.h"
#include <SFML/System/Vector2.hpp>
#include <cstddef>

class ConvoyEvacuacion;
class Dibujo;

enum class FaseDeRescate { Disponible, Acercamiento, Descarga, Entregado, SinCarga };

struct EstadoDeRescate
{
    FaseDeRescate fase = FaseDeRescate::Disponible;
    std::size_t vehiculo = 0;
    float cable = 0.f;
};

class HelicopteroDeRescate
{
public:
    // Devuelve true sólo en el paso en que la caja llega al vehículo.
    bool actualizar(float paso, ConvoyEvacuacion& convoy);
    sf::Vector2f posicion() const { return centro; }
    EstadoDeRescate estado() const { return apoyo; }
    void dibujar(Dibujo& dibujo, const ConvoyEvacuacion& convoy) const;

private:
    EstadoDeRescate apoyo;
    TramoDeMision tramo = TramoDeMision::Serranias;
    sf::Vector2f centro{};
    sf::Vector2f desfase{-12.5f, 8.3f};
    float inclinacion = 0.f;
    float tiempo = 0.f;
    float aviso = 0.f;
};
