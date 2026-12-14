#pragma once

#include "ConvoyEvacuacion.h"
#include "Dibujo.h"
#include "Encuentro.h"
#include "HelicopteroDeRescate.h"
#include "Polvareda.h"
#include "Pucara.h"
#include "Sonido.h"
#include "TableroMision.h"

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
    void reiniciarVuelo(bool libre, PantallaMision fase = PantallaMision::Introduccion);
    void actualizarMision(float paso);
    void actualizarVistaDeMision();

    sf::RenderWindow ventana;
    Dibujo dibujo;
    sf::Texture tablero;
    TableroMision tableroMision;
    Pucara pucara;
    Polvareda polvareda;
    ConvoyEvacuacion convoy;
    HelicopteroDeRescate rescate;
    Encuentro encuentro;
    Sonido sonido;
    VistaDeMision mision;
    bool vueloLibre = false;
    sf::Vector2f centroCamara{};
    sf::Vector2f tamanoVista{};
    float miradaHorizontal = 1.f;
    float velocidadVerticalCamara = 0.f;
    bool rafagaPendiente = false;
    bool bombaPendiente = false;
};
