#pragma once

#include "CuadrosDelPucara.h"
#include <SFML/Graphics.hpp>
#include <array>
#include <filesystem>

enum class Imagen
{
    QuebradaDeHumahuaca, Terraplen,
    AlabeoDelPucara, HeliceTripala,
    AvionIngles, TanqueIngles, Disparo, Bomba, Impacto, Cantidad
};

inline constexpr float alturaDelSuelo = -4.25f;

// El juego usa Y hacia arriba y ángulos antihorarios, como la escena de Unity.
// Dibujo convierte esas coordenadas a la vista de SFML.
class Dibujo
{
public:
    Dibujo(sf::RenderTarget& destino, const std::filesystem::path& carpetaArte);
    static sf::Vector2f medida(Imagen imagen);
    const PosesDelPucara& posesDelPucara() const { return poses; }
    void pucara(int cuadro, sf::Vector2f posicion, float rumbo);

    void paisaje(sf::Vector2f camara, sf::Vector2f vista);
    void sprite(Imagen imagen, sf::Vector2f posicion, float grados = 0.f,
                sf::Vector2f escala = {1.f, 1.f}, sf::Color color = sf::Color::White);
    void proyectado(Imagen imagen, sf::Vector2f posicion, sf::Vector2f ejeX,
                    sf::Vector2f ejeY, sf::Color color = sf::Color::White);

private:
    void dibujarTramo(sf::Vector2f centro);
    void medirPoses(const sf::Image& atlas);
    sf::RenderTarget& destino;
    PosesDelPucara poses{};
    std::array<sf::Texture, static_cast<std::size_t>(Imagen::Cantidad)> texturas;
};
