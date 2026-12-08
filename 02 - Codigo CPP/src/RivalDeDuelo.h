#pragma once

#include <SFML/System/Vector2.hpp>
#include <optional>

class Pucara;
enum class ModeloAereo;

class RivalDeDuelo
{
public:
    void iniciar(const Pucara& pucara);
    void iniciarPatrulla(ModeloAereo modelo, sf::Vector2f entrada, const Pucara& pucara);
    void retirar() { vida = 0; }
    // Cada dirección devuelta corresponde a un único disparo desde bocaDeTiro().
    std::optional<sf::Vector2f> actualizar(float paso, const Pucara& pucara, bool permitirFuego,
                                           bool apoyoAlTanque = false);
    bool recibirImpacto(int dano = 1);

    bool activo() const { return vida > 0; }
    bool enRetirada() const { return maniobra == Maniobra::Salir; }
    int integridad() const { return vida; }
    int pasadas() const { return cruces; }
    sf::Vector2f posicion() const { return centro; }
    sf::Vector2f posicionAnterior() const { return ultimoCentro; }
    sf::Vector2f direccion() const;
    sf::Vector2f bocaDeTiro() const { return centro + direccion() * 1.45f; }
    float aviso() const;
    float destello() const { return brillo; }

private:
    enum class Maniobra { Cruzar, Alcanzar, Extender, Volver, Salir };
    void mover(float paso, const Pucara& pucara);
    std::optional<sf::Vector2f> actualizarRafaga(float paso, const Pucara& pucara, bool permitirFuego);
    std::optional<sf::Vector2f> cubrirCalleAlta(float paso, const Pucara& pucara);

    Maniobra maniobra = Maniobra::Alcanzar;
    std::optional<ModeloAereo> modeloDePatrulla;
    float tiempoDePatrulla = 0.f;
    sf::Vector2f centro{};
    sf::Vector2f ultimoCentro{};
    float rumbo = 0.f;
    float rapidez = 0.f;
    float sentido = 1.f;
    float tiempoEnManiobra = 0.f;
    bool veniaDetras = true;
    int cruces = 0;
    int vida = 0;
    float brillo = 0.f;

    sf::Vector2f direccionDeTiro{};
    float espera = 0.f;
    float tiempoDeAviso = 0.f;
    int tirosPendientes = 0;
    bool apoyoAnunciado = false;
    bool apoyoEnCurso = false;
};
