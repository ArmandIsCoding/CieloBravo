#pragma once

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/System/Vector2.hpp>
#include <filesystem>
#include <optional>
#include <vector>

struct EventoSonoro;
class Pucara;

class Sonido
{
public:
    explicit Sonido(const std::filesystem::path& carpetaSonidos);
    Sonido(const Sonido&) = delete;
    Sonido& operator=(const Sonido&) = delete;

    void actualizarMotor(float paso, const Pucara& pucara);
    void actualizarRescate(float paso, sf::Vector2f posicion, sf::Vector2f centroCamara,
                           sf::Vector2f tamanoVista, bool entrego);
    void detenerMotores();
    void reproducir(const EventoSonoro& evento, sf::Vector2f camara, sf::Vector2f vista);
    void pausar();

private:
    // Las muestras deben vivir más que las voces que las tienen asociadas.
    sf::SoundBuffer muestraMotor, muestraRasante, muestraDisparo, muestraImpacto, muestraExplosion, muestraRadio;
    sf::SoundBuffer muestraRescate, muestraEntrega;
    std::optional<sf::Sound> motor, rasante, rotor;
    std::vector<sf::Sound> tirosPropios, tirosAjenos, impactos, explosiones, radio, entrega;
};
