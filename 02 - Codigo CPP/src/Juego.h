#pragma once

#include "Dibujo.h"
#include "Encuentro.h"
#include "Pucara.h"

class Juego
{
public:
    explicit Juego(const std::filesystem::path& carpetaArte);
    void ejecutar();

private:
    void procesarEventos();
    void actualizar(float paso, sf::Vector2f mando, bool disparando);
    void seguirAlPucara(float paso);
    void dibujar();

    sf::RenderWindow ventana;
    Dibujo dibujo;
    Pucara pucara;
    Encuentro encuentro;
    sf::Vector2f centroCamara{};
    sf::Vector2f tamanoVista{};
    float miradaHorizontal = 1.f;
    float velocidadVerticalCamara = 0.f;
    bool bombaPendiente = false;
};
