#pragma once

#include "RodajeDelConvoy.h"
#include <SFML/System/Vector2.hpp>

#include <array>
#include <cstddef>

class Dibujo;

class ConvoyEvacuacion
{
public:
    static constexpr int integridadMaxima = 4;
    static constexpr std::size_t cantidad = chasisDelConvoy.size();

    struct Vehiculo
    {
        sf::Vector2f centro{};
        sf::Vector2f centroAnterior{};
        int integridad = integridadMaxima;
        bool llego = false;
        float destello = 0.f;
        RodajeDelConvoy rodaje;

        bool activo() const { return integridad > 0 && !llego; }
    };

    explicit ConvoyEvacuacion(float finX, float velocidad = 2.9f);
    void actualizar(float paso);
    bool aplicarImpacto(std::size_t indice, int dano = 1);
    bool recibirSuministros(std::size_t indice);
    void dibujar(Dibujo& dibujo) const;
    static sf::Vector2f semiextension(std::size_t indice);

    const std::array<Vehiculo, cantidad>& vehiculos() const { return unidades; }
    int llegados() const;
    int posibles() const;
    float progreso() const;
    float cabezaX() const;

private:
    std::array<Vehiculo, cantidad> unidades;
    float meta;
    float velocidad;
    float avance = 0.f;
};
