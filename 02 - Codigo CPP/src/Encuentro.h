#pragma once

#include "Dibujo.h"
#include "DesembarcoChinook.h"
#include "EventosSonoros.h"
#include "Explosiones.h"
#include "FlotaBritanica.h"
#include "PasadaVulcan.h"
#include "RivalDeDuelo.h"
#include "TanqueDeDuelo.h"

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <variant>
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

    // Los eventos pertenecen a este paso y se conservan hasta la próxima actualización.
    std::span<const EventoSonoro> actualizar(float paso, Pucara& pucara, sf::Vector2f centroCamara,
        sf::Vector2f tamanoVista, bool disparando, bool soltarBomba,
        std::optional<sf::Vector2f> choqueConSuelo = std::nullopt);
    void dibujarCombatientes(Dibujo& dibujo) const;
    void dibujarEfectos(Dibujo& dibujo) const;
    const RivalDeDuelo& rivalDelDuelo() const { return rival; }

private:
    enum class Tipo { Avion, Tanque, Infanteria, Refuerzos };
    enum class Origen { Jugador, Aliado, Rival };
    enum class FaseDelDuelo { Entrada, EnCurso, Superado };

    struct Combatiente
    {
        sf::Vector2f posicion{};
        sf::Vector2f posicionAnterior{};
        sf::Vector2f direccionDeTiro{};
        ModeloAereo modelo = ModeloAereo::SeaHarrier;
        std::variant<std::monostate, RivalDeDuelo, PasadaVulcan, DesembarcoChinook> maniobra;
        float alturaDePasada = 0.f;
        float rumbo = 0.f;
        float marcha = 0.f;
        float brilloDeImpacto = 0.f;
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
        bool aPie() const { return tipo == Tipo::Infanteria || tipo == Tipo::Refuerzos; }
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

    Efecto crearImpacto(sf::Vector2f punto, float ancho, TipoDeSonido sonido);
    void reiniciarCargador();
    void actualizarRafagas(float paso, const Pucara& pucara, bool gatillo);
    void moverCombatientes(float paso, const sf::FloatRect& vista, const Pucara& pucara);
    void moverPatrulla(float paso, Columna& patrulla, const sf::FloatRect& vista, const Pucara& pucara);
    void avanzarAeronave(Combatiente& unidad, std::int64_t indice, float paso, const Pucara& pucara,
                         const sf::FloatRect& vista, bool permiteFuego);
    void desembarcarSoldado(sf::Vector2f pies, bool marchaALaDerecha);
    void detonarBombaRival(Efecto& bomba, sf::Vector2f centro, Pucara& pucara);
    bool patrullaPuedeDisparar(const sf::FloatRect& vista) const;
    std::optional<sf::Vector2f> buscarObjetivo(const Columna& columna, const Combatiente& tirador,
                                                const Pucara& pucara, const sf::FloatRect& vista) const;
    static sf::Vector2f bocaDeTiro(const Columna& columna, const Combatiente& unidad);
    void atacar(float paso, const Pucara& pucara, const sf::FloatRect& vista);
    void avanzarDuelo(float paso, const Pucara& pucara, const sf::FloatRect& vista);
    void disparoDeBando(sf::Vector2f boca, sf::Vector2f velocidad, Origen origen, float duracion);
    void lanzarSalva(const Columna& columna, const Combatiente& unidad);
    void lanzar(Imagen imagen, const Pucara& pucara);
    bool avanzarProyectil(Efecto& efecto, float paso, Pucara& pucara, sf::Vector2f centroCamara,
                          sf::Vector2f tamanoVista);

    std::array<Columna, 5> columnas;
    std::int64_t numeroDeRefuerzo = 0;
    std::int64_t numeroDePasada = 0;
    float hastaSiguienteAeronave = 2.7f;
    float treguaDePatrulla = 0.f;
    Explosiones explosiones;
    RivalDeDuelo rival;
    TanqueDeDuelo tanque;
    FaseDelDuelo duelo = FaseDelDuelo::Entrada;
    bool tanqueDesplegado = false;
    bool reservarZonaDelDuelo = true;
    float respiro = 0.f;
    double tiempoDeMarcha = 0.0;
    std::vector<Efecto> efectos;
    std::vector<EventoSonoro> sonidosDelPaso;
    int municion = capacidadDelCargador;
    int tirosPendientes = 0;
    bool gatilloAnterior = false;
    bool rafagaSolicitada = false;
    float esperaDisparo = 0.f;
    float esperaBomba = 0.f;
};
