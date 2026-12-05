#pragma once

#include "Dibujo.h"

#include <array>
#include <cstdint>
#include <map>
#include <vector>

class Pucara;

class Encuentro
{
public:
    Encuentro();
    void actualizar(float paso, const Pucara& pucara, sf::Vector2f centroCamara,
                    sf::Vector2f tamanoVista, bool disparando, bool soltarBomba);
    void mostrarChoque(sf::Vector2f punto);
    void dibujarEnemigos(Dibujo& dibujo) const;
    void dibujarEfectos(Dibujo& dibujo) const;

private:
    struct Enemigo
    {
        sf::Vector2f posicion{};
        bool activo = true;
    };

    struct Columna
    {
        Imagen imagen;
        float rapidez;
        float primerPuestoX;
        float separacion;
        sf::Vector2f centroDeColisionLocal;
        sf::Vector2f tamanoDeColision;
        // La clave identifica al mismo rival durante la ida y la vuelta.
        std::map<std::int64_t, Enemigo> puestos;
    };

    struct Efecto
    {
        Imagen imagen;
        sf::Vector2f posicion;
        sf::Vector2f velocidad;
        float grados;
        float escala;
        float tiempoRestante = 0.f;
    };

    static Efecto crearImpacto(sf::Vector2f punto, float ancho);
    void moverEnemigos(float paso, float centroCamaraX, float anchoVista);
    void lanzar(Imagen imagen, const Pucara& pucara);
    bool avanzarProyectil(Efecto& efecto, float paso, sf::Vector2f centroCamara,
                          sf::Vector2f tamanoVista);

    std::array<Columna, 2> columnas;
    double tiempoDeMarcha = 0.0;
    std::vector<Efecto> efectos;
    float esperaDisparo = 0.f;
    float esperaBomba = 0.f;
};
