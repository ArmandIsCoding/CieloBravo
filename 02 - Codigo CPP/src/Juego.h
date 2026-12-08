#pragma once

#include "Dibujo.h"
#include "Encuentro.h"
#include "Polvareda.h"
#include "Pucara.h"
#include "Sonido.h"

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
    void dibujarTablero();

    sf::RenderWindow ventana;
    Dibujo dibujo;
    sf::Texture tablero;
    Pucara pucara;
    Polvareda polvareda;
    Encuentro encuentro;
    Sonido sonido;
    sf::Vector2f centroCamara{};
    sf::Vector2f tamanoVista{};
    float miradaHorizontal = 1.f;
    float velocidadVerticalCamara = 0.f;
    bool rafagaPendiente = false;
    bool bombaPendiente = false;
};
