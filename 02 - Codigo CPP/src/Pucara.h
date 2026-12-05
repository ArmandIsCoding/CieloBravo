#pragma once

#include "CuadrosDelPucara.h"
#include <SFML/System/Vector2.hpp>
#include <optional>

class Dibujo;

class Pucara
{
public:
    static constexpr float alturaInicial = 3.75f;
    explicit Pucara(const PosesDelPucara& poses) : posesDeAlabeo(poses) {}

    // El paso se expresa en segundos. El contacto sólo se devuelve en el instante del choque.
    std::optional<sf::Vector2f> actualizar(float paso, sf::Vector2f mando);
    void dibujar(Dibujo& dibujo) const;

    sf::Vector2f posicion() const { return centro; }
    sf::Vector2f velocidad() const { return velocidadDeVuelo; }
    sf::Vector2f direccion() const;
    float rumbo() const { return anguloDeCabeceo; }
    bool enVuelo() const { return esperaTrasElChoque <= 0.f; }

    // Usa el mismo pivote y orientación que el dibujo para ubicar las bocas de salida.
    sf::Vector2f anclaje(sf::Vector2f punto) const;

private:
    static constexpr float velocidadDeCrucero = 5.2f;

    void avanzar(float paso, sf::Vector2f mando);
    void actualizarAlabeo(float paso, float mandoDeGiro);
    int cuadroDeAlabeo() const;
    void reaparecer();
    sf::Vector2f puntoInferior() const;

    sf::Vector2f centro{-3.f, alturaInicial};
    sf::Vector2f velocidadDeVuelo{velocidadDeCrucero, 0.f};
    float anguloDeCabeceo = 0.f;
    float rapidez = velocidadDeCrucero;
    float empuje = 0.f;
    float velocidadDeGiro = 0.f;
    float sentidoHorizontal = 1.f;
    float esperaTrasElChoque = 0.f;
    bool enPerdida = false;

    const PosesDelPucara& posesDeAlabeo;
    float anguloDeAlabeo = 0.f;
    float velocidadDeAlabeo = 0.f;
    bool deRegreso = false;
    float faseDeHelices = 0.f;
};
