#pragma once

#include "Dibujo.h"

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

class Pucara;

class Encuentro
{
public:
    Encuentro();
    static constexpr int capacidadDelCargador = 12;
    static constexpr int disparosPorRafaga = 4;
    int municionDisponible() const { return municion; }
    bool recargando() const { return municion == 0; }
    float progresoDeRecarga() const;

    void actualizar(float paso, Pucara& pucara, sf::Vector2f centroCamara,
                    sf::Vector2f tamanoVista, bool disparando, bool soltarBomba);
    void mostrarChoque(sf::Vector2f punto);
    void dibujarCombatientes(Dibujo& dibujo) const;
    void dibujarEfectos(Dibujo& dibujo) const;

private:
    enum class Tipo { Avion, Tanque, Infanteria };
    enum class Origen { Jugador, Aliado, Rival };

    struct Combatiente
    {
        sf::Vector2f posicion{};
        sf::Vector2f direccionDeTiro{};
        int resistencia = 2;
        float espera = 0.f;
        float aviso = 0.f;
        float destello = 0.f;
        bool derecha = false;
        bool presente = false;
    };

    struct Columna
    {
        Tipo tipo;
        bool aliada;
        float velocidadX;
        float primerPuestoX;
        float separacion;
        sf::Vector2f centroDeColisionLocal;
        sf::Vector2f tamanoDeColision;
        // La clave identifica al mismo rival durante la ida y la vuelta.
        std::map<std::int64_t, Combatiente> puestos;
    };

    struct Efecto
    {
        Imagen imagen;
        sf::Vector2f posicion;
        sf::Vector2f velocidad;
        float grados;
        float escala;
        float tiempoRestante = 0.f;
        Origen origen = Origen::Jugador;
        // En las bombas guardamos ocho muestras y dejamos el último punto para la punta en vuelo.
        std::array<sf::Vector2f, 9> estela{};
        std::size_t muestrasDeEstela = 0;
        float esperaDeMuestra = 0.f;
    };

    static Efecto crearImpacto(sf::Vector2f punto, float ancho);
    void reiniciarCargador();
    void actualizarRafagas(float paso, const Pucara& pucara, bool gatillo);
    void moverCombatientes(float paso, float centroCamaraX, float anchoVista);
    std::optional<sf::Vector2f> buscarObjetivo(const Columna& columna, sf::Vector2f desde,
                                                const Pucara& pucara, const sf::FloatRect& vista) const;
    static sf::Vector2f bocaDeTiro(const Columna& columna, const Combatiente& unidad);
    void atacar(float paso, const Pucara& pucara, const sf::FloatRect& vista);
    void lanzarSalva(const Columna& columna, const Combatiente& unidad);
    void lanzar(Imagen imagen, const Pucara& pucara);
    bool avanzarProyectil(Efecto& efecto, float paso, Pucara& pucara, sf::Vector2f centroCamara,
                          sf::Vector2f tamanoVista);

    std::array<Columna, 5> columnas;
    double tiempoDeMarcha = 0.0;
    std::vector<Efecto> efectos;
    int municion = capacidadDelCargador;
    int tirosPendientes = 0;
    bool gatilloAnterior = false;
    bool rafagaSolicitada = false;
    float esperaDisparo = 0.f;
    float esperaBomba = 0.f;
};
