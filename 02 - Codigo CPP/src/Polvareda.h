#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <random>
#include <vector>

class Pucara;

class Polvareda
{
public:
    void actualizar(float paso, const Pucara& pucara);
    void dibujar(sf::RenderTarget& destino);

private:
    struct Bocanada
    {
        sf::Vector2f posicion;
        sf::Vector2f velocidad;
        float edad;
        float duracion;
        float radio;
        float intensidad;
        sf::Color color;
    };

    std::vector<Bocanada> nubes;
    std::vector<sf::Vertex> vertices;
    std::minstd_rand variacion{72};
    float emision = 0.f;
};
