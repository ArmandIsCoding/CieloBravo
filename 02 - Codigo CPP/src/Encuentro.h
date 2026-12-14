#pragma once

#include "ApoyoDeTropas.h"
#include "Dibujo.h"
#include "DesembarcoChinook.h"
#include "EventosSonoros.h"
#include "Explosiones.h"
#include "FlotaBritanica.h"
#include "HostigamientoRasante.h"
#include "PasadaVulcan.h"
#include "RadioDelScout.h"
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
class ConvoyEvacuacion;

class Encuentro
{
public:
    explicit Encuentro(ConvoyEvacuacion* convoy = nullptr);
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

    enum class RadioDeMision { Silencio, Transmitiendo, Interrumpida, Confirmada };
    RadioDeMision radioDeMision() const { return radioDeLaEscolta; }

private:
    enum class Tipo { Avion, Tanque, Infanteria, Refuerzos };
    enum class Origen { Jugador, Aliado, Rival };
    enum class FaseDelDuelo { Entrada, EnCurso, Superado };

    struct PuestoDeTropa
    {
        std::size_t columna;
        std::int64_t indice;
    };

    struct Escolta
    {
        ApoyoDeTropas vuelo;
        std::optional<PuestoDeTropa> tropa;
    };

    struct Combatiente
    {
        sf::Vector2f posicion{};
        sf::Vector2f posicionAnterior{};
        sf::Vector2f direccionDeTiro{};
        ModeloAereo modelo = ModeloAereo::SeaHarrier;
        std::variant<std::monostate, RivalDeDuelo, PasadaVulcan, DesembarcoChinook,
                     HostigamientoRasante, Escolta, RadioDelScout> maniobra;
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
        bool amenazaAlConvoy = false;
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
    Combatiente& incorporarAeronave(Columna& patrulla, ModeloAereo modelo, const sf::FloatRect& vista, const Pucara& pucara,
                                    std::optional<sf::Vector2f> entrada = std::nullopt);
    void avanzarAeronave(Combatiente& unidad, float paso, const Pucara& pucara,
                         const sf::FloatRect& vista, bool permiteFuego);
    void avanzarEscolta(Combatiente& unidad, Escolta& escolta, float paso, const sf::FloatRect& vista, bool permiteFuego);
    const Combatiente* soldadoEn(const std::optional<PuestoDeTropa>& puesto) const;
    std::optional<PuestoDeTropa> tropaCercana(sf::Vector2f desde, bool aliada, const sf::FloatRect& vista) const;
    bool absorberConEscudo(const Combatiente& blanco);
    void dispararDesdePatrulla(sf::Vector2f boca, sf::Vector2f velocidad);
    void desembarcarSoldado(sf::Vector2f pies, bool marchaALaDerecha);
    void detonarBombaRival(Efecto& bomba, sf::Vector2f centro, Pucara& pucara,
                           std::optional<std::size_t> impactoDirecto = std::nullopt);
    bool patrullaPuedeDisparar(const sf::FloatRect& vista) const;
    std::optional<sf::Vector2f> buscarObjetivo(const Columna& columna, const Combatiente& tirador,
                                                const Pucara& pucara, const sf::FloatRect& vista) const;
    static sf::Vector2f bocaDeTiro(const Columna& columna, const Combatiente& unidad);
    void atacar(float paso, const Pucara& pucara, const sf::FloatRect& vista);
    void avanzarDuelo(float paso, const Pucara& pucara, const sf::FloatRect& vista);
    void disparoDeBando(sf::Vector2f boca, sf::Vector2f velocidad, Origen origen, float duracion, bool amenazaAlConvoy = false);
    void lanzarSalva(const Columna& columna, const Combatiente& unidad);
    void lanzar(Imagen imagen, const Pucara& pucara);
    bool avanzarProyectil(Efecto& efecto, float paso, Pucara& pucara, sf::Vector2f centroCamara,
                          sf::Vector2f tamanoVista);

    void ubicarTropasDeLaMision();
    void programarPatrullaDeMision(float paso, Columna& patrulla, const sf::FloatRect& vista, const Pucara& pucara);
    sf::FloatRect vistaDelConvoy() const;
    std::optional<sf::Vector2f> objetivoEnElConvoy(sf::Vector2f desde) const;
    void danarVehiculo(std::size_t indice, int dano, sf::Vector2f punto);

    std::array<Columna, 5> columnas;
    ConvoyEvacuacion* convoy;
    std::size_t siguienteEncuentroDeMision = 0;
    RadioDeMision radioDeLaEscolta = RadioDeMision::Silencio;
    std::int64_t numeroDeRefuerzo = 0;
    std::int64_t numeroDePasada = 0;
    std::size_t siguienteModelo = 0;
    std::optional<float> esperaDeRefuerzo;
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
