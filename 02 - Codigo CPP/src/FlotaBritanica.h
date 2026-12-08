#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>

// El orden corresponde a las filas de FlotaBritanica.png.
enum class ModeloAereo { SeaHarrier, HarrierGR3, AvroVulcan, Chinook, SeaKing, Wessex, Lynx, Gazelle, Scout, Cantidad };

struct PerfilAereo
{
    float rapidez;
    float altura; // Altura de patrulla sobre el terreno, en unidades del juego.
    sf::Vector2f tamanoDeColision;
    int resistencia;
};

const PerfilAereo& perfilAereo(ModeloAereo modelo);
bool esHelicoptero(ModeloAereo modelo);

class FlotaBritanica
{
public:
    explicit FlotaBritanica(const std::filesystem::path& archivoAtlas);
    void dibujar(sf::RenderTarget& destino, ModeloAereo modelo, sf::Vector2f centro,
                 float rumboGrados, float tiempo, float destello, bool colaRoja) const;

private:
    sf::Texture atlas;
    sf::Texture harrierDelDuelo;
};
