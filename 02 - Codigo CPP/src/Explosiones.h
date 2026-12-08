#pragma once

#include <SFML/Graphics/Vertex.hpp>
#include <array>
#include <random>
#include <vector>

class Dibujo;

enum class TipoDeExplosion { Bomba, Derribo, Choque };

class Explosiones
{
public:
    void emitir(sf::Vector2f posicion, TipoDeExplosion tipo);
    void actualizar(float paso);
    void dibujar(Dibujo& dibujo) const;

private:
    struct LenguaDeFuego
    {
        sf::Vector2f salida;
        float radio;
        float demora;
    };
    struct Estallido
    {
        sf::Vector2f centro;
        float escala;
        bool sobreTierra;
        float edad;
        std::array<LenguaDeFuego, 8> fuego;
        std::array<sf::Vector2f, 14> chispas;
    };

    std::vector<Estallido> activos;
    std::minstd_rand variacion{1942};
    mutable std::vector<sf::Vertex> vertices;
};
