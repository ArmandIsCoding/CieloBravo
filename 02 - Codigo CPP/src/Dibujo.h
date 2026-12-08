#pragma once

#include "CuadrosDelPucara.h"
#include "FlotaBritanica.h"
#include <SFML/Graphics.hpp>
#include <array>
#include <filesystem>
#include <span>

enum class Imagen
{
    QuebradaDeHumahuaca, Serranias, Pueblo, Puna, Terraplen,
    AlabeoDelPucara, HeliceTripala,
    TanqueIngles, Disparo, Bomba, Impacto, Tropas, Trazadoras, Fuego, Cantidad
};

inline constexpr float alturaDelSuelo = -4.25f;

// El juego usa Y hacia arriba y ángulos antihorarios, como la escena de Unity.
// Dibujo convierte esas coordenadas a la vista de SFML.
class Dibujo
{
public:
    Dibujo(sf::RenderTarget& destino, const std::filesystem::path& carpetaArte);
    static sf::Vector2f medida(Imagen imagen);
    static constexpr float paralajeDelValle = 0.75f;
    sf::RenderTarget& superficie() { return destino; }
    const PosesDelPucara& posesDelPucara() const { return poses; }
    void pucara(int cuadro, sf::Vector2f posicion, float rumbo, sf::Color color = sf::Color::White);
    void aeronave(ModeloAereo modelo, sf::Vector2f centro, float rumboGrados, float tiempo,
                  float destello = 0.f, bool colaRoja = false);
    void tropa(sf::Vector2f pies, bool amiga, bool derecha, int cuadro);
    void tiroDeBando(sf::Vector2f centro, float grados, bool aliado);
    void avisoDeDisparo(sf::Vector2f centro, float intensidad);
    void nucleoDeFuego(sf::Vector2f centro, float edad, float escala, bool sobreTierra);

    void paisaje(sf::Vector2f camara, sf::Vector2f vista);
    void estelaDeBomba(std::span<const sf::Vector2f> puntos, bool hostil = false);
    void sprite(Imagen imagen, sf::Vector2f posicion, float grados = 0.f,
                sf::Vector2f escala = {1.f, 1.f}, sf::Color color = sf::Color::White);
    void proyectado(Imagen imagen, sf::Vector2f posicion, sf::Vector2f ejeX,
                    sf::Vector2f ejeY, sf::Color color = sf::Color::White);

private:
    void medirPoses(const sf::Image& atlas);
    sf::RenderTarget& destino;
    FlotaBritanica flota;
    PosesDelPucara poses{};
    std::array<sf::Texture, static_cast<std::size_t>(Imagen::Cantidad)> texturas;
};
