#include "RivalDeDuelo.h"
#include "Dibujo.h"
#include "FlotaBritanica.h"
#include "Pucara.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace
{
constexpr float vuelta = 2.f * std::numbers::pi_v<float>;
constexpr float duracionAviso = 0.55f;
}

void RivalDeDuelo::iniciar(const Pucara& pucara)
{
    *this = RivalDeDuelo{};
    vida = 4;
    sentido = pucara.sentidoDeVuelo();
    centro = pucara.posicion() + sf::Vector2f{-8.5f * sentido, 2.f};
    ultimoCentro = centro;
    rumbo = sentido > 0.f ? 0.f : std::numbers::pi_v<float>;
    rapidez = std::max(9.f, std::abs(pucara.velocidad().x));
    espera = 0.6f;
}

void RivalDeDuelo::iniciarPatrulla(ModeloAereo modelo, sf::Vector2f entrada, const Pucara& pucara)
{
    *this = RivalDeDuelo{};
    modeloDePatrulla = modelo;
    vida = perfilAereo(modelo).resistencia;
    maniobra = Maniobra::Cruzar;
    sentido = pucara.sentidoDeVuelo();
    centro = ultimoCentro = entrada;
    rumbo = entrada.x < pucara.posicion().x ? 0.f : std::numbers::pi_v<float>;
    rapidez = perfilAereo(modelo).rapidez;
    espera = 0.35f;
}

sf::Vector2f RivalDeDuelo::direccion() const
{
    return {std::cos(rumbo), std::sin(rumbo)};
}

float RivalDeDuelo::aviso() const
{
    if (apoyoEnCurso && tirosPendientes == 2 && tiempoDeAviso <= 0.f)
        return 1.f;
    return tiempoDeAviso > 0.f ? 1.f - tiempoDeAviso / duracionAviso * 0.9f : 0.f;
}

bool RivalDeDuelo::recibirImpacto(int dano)
{
    if (!activo() || dano <= 0)
        return false;
    vida = std::max(0, vida - dano);
    brillo = 1.f;
    return !activo();
}

void RivalDeDuelo::mover(float paso, const Pucara& pucara)
{
    const auto jugador = pucara.posicion();
    const float avance = std::abs(pucara.velocidad().x);
    const float nuevoSentido = pucara.sentidoDeVuelo();
    if (nuevoSentido != sentido && maniobra != Maniobra::Salir)
    {
        sentido = nuevoSentido;
        maniobra = Maniobra::Alcanzar;
        tiempoEnManiobra = 0.f;
        veniaDetras = false;
    }

    const float ventaja = (centro.x - jugador.x) * sentido;
    tiempoEnManiobra += paso;
    if (modeloDePatrulla && maniobra != Maniobra::Salir)
    {
        tiempoDePatrulla += paso;
        if (cruces >= 2 || tiempoDePatrulla >= 22.f)
        {
            maniobra = Maniobra::Salir;
            sentido = -nuevoSentido;
        }
    }
    if (maniobra == Maniobra::Cruzar && ventaja < -4.f)
    {
        maniobra = Maniobra::Alcanzar;
        veniaDetras = true;
        tiempoEnManiobra = 0.f;
    }
    else if (maniobra == Maniobra::Alcanzar)
    {
        if (ventaja < -1.5f)
            veniaDetras = true;
        if (ventaja > 0.6f && direccion().x * sentido > 0.55f)
        {
            if (veniaDetras)
                ++cruces;
            maniobra = Maniobra::Extender;
            tiempoEnManiobra = 0.f;
        }
    }
    const bool gr3 = modeloDePatrulla == ModeloAereo::HarrierGR3;
    if (maniobra == Maniobra::Extender && tiempoEnManiobra >= (gr3 ? 1.85f : 1.5f))
    {
        maniobra = Maniobra::Volver;
        tiempoEnManiobra = 0.f;
    }
    else if (maniobra == Maniobra::Volver && ventaja < -6.f && tiempoEnManiobra >= 0.8f)
    {
        maniobra = Maniobra::Alcanzar;
        tiempoEnManiobra = 0.f;
        veniaDetras = true;
    }

    // En el alcance busca una línea casi a la altura del jugador. Después del cruce
    // conserva su envión antes de alejarse, dando tiempo a levantar la mira y disparar.
    sf::Vector2f destino = jugador + sf::Vector2f{sentido * 5.f, 0.65f};
    float velocidadBuscada = std::clamp(avance + (gr3 ? 2.9f : 1.6f) + std::max(0.f, -ventaja - 8.f) * 0.38f, 10.f, 31.f);
    if (maniobra == Maniobra::Cruzar)
    {
        // El primer cruce empieza en el borde; recién vira cuando ambas siluetas se han separado.
        destino = jugador + sf::Vector2f{-sentido * 6.f, 1.1f};
        velocidadBuscada = gr3 ? 12.f : 10.f;
    }
    else if (maniobra == Maniobra::Salir)
    {
        destino = centro + sf::Vector2f{sentido * 9.f, 6.f};
        velocidadBuscada = 18.f;
    }
    else if (maniobra == Maniobra::Extender)
    {
        destino = {centro.x + sentido * 8.f, jugador.y + 0.85f};
        velocidadBuscada = rapidez;
    }
    else if (maniobra == Maniobra::Volver)
    {
        // Al abrirse sube el ala hacia el cielo antes de apuntar detrás del Pucará.
        destino = tiempoEnManiobra < 0.8f
            ? centro + sf::Vector2f{sentido, 6.f}
            : jugador + sf::Vector2f{-sentido * 8.f, 2.5f};
        velocidadBuscada = 10.f;
    }

    destino.y = std::max(destino.y, alturaDelSuelo + 1.1f);
    auto haciaDestino = destino - centro;
    if (apoyoEnCurso)
        haciaDestino = direccionDeTiro;
    const auto nariz = direccion();
    // Anticipa el piso en una picada. El límite de giro sigue vigente al salir de ella.
    const float bajo = alturaDelSuelo + 0.9f - centro.y - std::min(0.f, nariz.y) * rapidez * 0.58f;
    if (bajo > 0.f)
        haciaDestino.y = std::max(haciaDestino.y, bajo * 2.8f);
    if (haciaDestino.lengthSquared() > 0.0001f)
    {
        const float objetivo = std::atan2(haciaDestino.y, haciaDestino.x);
        const float delta = std::remainder(objetivo - rumbo, vuelta);
        const float giroMaximo = (gr3 ? 1.80f : 2.1f) * paso;
        rumbo = std::remainder(rumbo + std::clamp(delta, -giroMaximo, giroMaximo), vuelta);
    }
    rapidez += std::clamp(velocidadBuscada - rapidez, -2.7f * paso, 4.2f * paso);
    centro += direccion() * (rapidez * paso);
    centro.y = std::max(centro.y, alturaDelSuelo + 0.65f);
}

std::optional<sf::Vector2f> RivalDeDuelo::actualizarRafaga(float paso, const Pucara& pucara, bool permitirFuego)
{
    if (!permitirFuego || (maniobra != Maniobra::Alcanzar && maniobra != Maniobra::Cruzar))
    {
        tirosPendientes = 0;
        tiempoDeAviso = 0.f;
        espera = std::max(espera, 0.25f);
        return std::nullopt;
    }
    espera = std::max(0.f, espera - paso);
    if (tiempoDeAviso > 0.f)
        tiempoDeAviso = std::max(0.f, tiempoDeAviso - paso);
    if (espera > 0.f || tiempoDeAviso > 0.f)
        return std::nullopt;

    const auto delta = pucara.posicion() - bocaDeTiro();
    const float distancia = delta.length();
    if (distancia < 2.f || distancia > 18.f || delta.dot(direccion()) < distancia * 0.74f)
    {
        tirosPendientes = 0;
        return std::nullopt;
    }
    if (tirosPendientes == 0)
    {
        // La dirección queda fijada al comenzar el aviso. Es posible esquivar la ráfaga.
        direccionDeTiro = delta / distancia;
        tiempoDeAviso = duracionAviso;
        tirosPendientes = 2;
        return std::nullopt;
    }
    --tirosPendientes;
    espera = tirosPendientes > 0 ? 0.15f : 2.3f;
    return direccionDeTiro;
}

std::optional<sf::Vector2f> RivalDeDuelo::cubrirCalleAlta(float paso, const Pucara& pucara)
{
    if (!apoyoAnunciado)
    {
        // Apunta a la calle por encima de la trayectoria del Pucará y conserva ese
        // rumbo hasta el segundo tiro. Ambos proyectiles se alejan del paso bajo.
        const auto calle = pucara.posicion() + sf::Vector2f{8.f * sentido, 7.f};
        const auto delta = calle - centro;
        const float lado = delta.x < 0.f ? -1.f : 1.f;
        const sf::Vector2f tiro{lado * std::max(1.5f, std::abs(delta.x)), std::max(0.3f, delta.y)};
        direccionDeTiro = tiro.normalized();
        tiempoDeAviso = duracionAviso;
        tirosPendientes = 2;
        espera = 0.f;
        apoyoAnunciado = true;
        apoyoEnCurso = true;
    }
    tiempoDeAviso = std::max(0.f, tiempoDeAviso - paso);
    espera = std::max(0.f, espera - paso);
    if (!apoyoEnCurso || tiempoDeAviso > 0.f || espera > 0.f
        || direccion().dot(direccionDeTiro) < 0.98f || bocaDeTiro().y < alturaDelSuelo + 3.f)
        return std::nullopt;
    --tirosPendientes;
    apoyoEnCurso = tirosPendientes > 0;
    espera = apoyoEnCurso ? 0.15f : 2.3f;
    return direccionDeTiro;
}

std::optional<sf::Vector2f> RivalDeDuelo::actualizar(float paso, const Pucara& pucara, bool permitirFuego,
                                                    bool apoyoAlTanque)
{
    if (!activo() || !pucara.enVuelo())
        return std::nullopt;
    brillo = std::max(0.f, brillo - paso * 6.f);
    ultimoCentro = centro;
    mover(paso, pucara);
    if (permitirFuego && apoyoAlTanque)
        return cubrirCalleAlta(paso, pucara);
    if (!apoyoAlTanque)
        apoyoAnunciado = false;
    if (apoyoEnCurso)
    {
        apoyoEnCurso = false;
        tirosPendientes = 0;
        tiempoDeAviso = 0.f;
    }
    return actualizarRafaga(paso, pucara, permitirFuego);
}
