#include "Sonido.h"
#include "Dibujo.h"
#include "EventosSonoros.h"
#include "Pucara.h"

#include <SFML/Audio/Listener.hpp>
#include <SFML/Audio/PlaybackDevice.hpp>
#include <algorithm>
#include <cmath>

namespace
{
using Estado = sf::SoundSource::Status;

struct Mezcla
{
    float proximidad;
    float paneo;
};

Mezcla ubicar(sf::Vector2f posicion, sf::Vector2f camara, sf::Vector2f vista)
{
    const float x = (posicion.x - camara.x) / std::max(1.f, vista.x * 0.5f);
    const float y = (posicion.y - camara.y) / std::max(1.f, vista.y * 0.5f);
    return {std::clamp((1.72f - std::hypot(x, y)) / 1.3f, 0.f, 1.f), std::clamp(x, -1.f, 1.f) * 0.75f};
}

void prepararVoces(std::vector<sf::Sound>& voces, const sf::SoundBuffer& muestra, unsigned cantidad)
{
    voces.reserve(cantidad);
    for (unsigned i = 0; i < cantidad; ++i)
        voces.emplace_back(muestra).setSpatializationEnabled(false);
}

void tocar(std::vector<sf::Sound>& voces, float volumen, float tono, float paneo)
{
    if (volumen < 1.f)
        return;
    auto voz = std::find_if(voces.begin(), voces.end(), [](const sf::Sound& sonido) {
        return sonido.getStatus() == Estado::Stopped;
    });
    if (voz == voces.end())
    {
        // Si llega un impacto cercano puede reemplazar al más lejano de su grupo.
        voz = std::min_element(voces.begin(), voces.end(), [](const sf::Sound& a, const sf::Sound& b) {
            return a.getVolume() < b.getVolume();
        });
        if (volumen <= voz->getVolume())
            return;
    }
    voz->setPan(paneo);
    voz->setVolume(volumen);
    voz->setPitch(tono);
    voz->play();
}

void ajustarBucle(sf::Sound& bucle, float volumen, float tono, float respuesta)
{
    bucle.setPitch(std::lerp(bucle.getPitch(), tono, respuesta));
    bucle.setVolume(std::lerp(bucle.getVolume(), volumen, respuesta));
    if (bucle.getStatus() != Estado::Playing)
        bucle.play();
}
}

Sonido::Sonido(const std::filesystem::path& carpetaSonidos)
    : muestraMotor(carpetaSonidos / "Motor.wav"),
      muestraRasante(carpetaSonidos / "Rasante.wav"),
      muestraDisparo(carpetaSonidos / "Disparo.wav"),
      muestraImpacto(carpetaSonidos / "Impacto.wav"),
      muestraExplosion(carpetaSonidos / "Explosion.wav"),
      muestraRadio(carpetaSonidos / "Radio.wav"),
      muestraRescate(carpetaSonidos / "Rescate.wav"),
      muestraEntrega(carpetaSonidos / "Entrega.wav")
{
    // Una máquina sin salida de audio también puede ejecutar la demo.
    if (sf::PlaybackDevice::getAvailableDevices().empty())
        return;
    // Reservamos margen para el golpe grave cuando coincide con motor a fondo y ráfagas.
    sf::Listener::setGlobalVolume(82.f);
    motor.emplace(muestraMotor);
    rasante.emplace(muestraRasante);
    rotor.emplace(muestraRescate);
    for (auto* bucle : {&*motor, &*rasante, &*rotor})
    {
        bucle->setSpatializationEnabled(false);
        bucle->setLooping(true);
        bucle->setVolume(0.f);
    }
    // El fuego de fondo no ocupa las voces reservadas para el Pucará o las bombas.
    prepararVoces(tirosPropios, muestraDisparo, 3);
    prepararVoces(tirosAjenos, muestraDisparo, 4);
    prepararVoces(impactos, muestraImpacto, 4);
    prepararVoces(explosiones, muestraExplosion, 4);
    prepararVoces(radio, muestraRadio, 2);
    prepararVoces(entrega, muestraEntrega, 1);
}

void Sonido::actualizarMotor(float paso, const Pucara& pucara)
{
    if (!motor)
        return;
    if (!pucara.enVuelo())
    {
        if (motor->getStatus() != Estado::Stopped)
            detenerMotores();
        return;
    }

    const float rapidez = pucara.velocidad().length();
    const float velocidad = std::clamp(rapidez / Pucara::velocidadMaxima, 0.f, 1.f);
    const float potencia = pucara.nivelDeAcelerador();
    const float altura = pucara.posicion().y - alturaDelSuelo;
    const float cercania = std::clamp(1.f - altura / 5.f, 0.f, 1.f);
    const float pasada = cercania * std::clamp(std::abs(pucara.velocidad().x) / 15.f, 0.f, 1.f);
    const float respuesta = 1.f - std::exp(-7.f * paso);
    ajustarBucle(*motor, 25.f + 13.f * potencia + 7.f * velocidad + 5.f * pasada,
                 0.81f + 0.28f * velocidad + 0.39f * potencia, respuesta);
    ajustarBucle(*rasante, 27.f * pasada, 0.78f + 0.55f * velocidad, respuesta);
}

void Sonido::actualizarRescate(float paso, sf::Vector2f posicion, sf::Vector2f centroCamara,
                               sf::Vector2f tamanoVista, bool entrego)
{
    if (!rotor)
        return;
    const auto [proximidad, paneo] = ubicar(posicion, centroCamara, tamanoVista);
    // La confirmación de entrega se escucha incluso si el convoy quedó lejos.
    if (entrego)
        tocar(entrega, 19.f + 11.f * proximidad, 1.f, paneo * 0.5f);
    if (proximidad == 0.f && rotor->getVolume() < 0.1f)
    {
        if (rotor->getStatus() == Estado::Playing)
            rotor->pause();
        return;
    }
    const float respuesta = 1.f - std::exp(-5.f * paso);
    rotor->setPan(std::lerp(rotor->getPan(), paneo, respuesta));
    ajustarBucle(*rotor, 15.f * proximidad, 0.96f + 0.06f * proximidad, respuesta);
}

void Sonido::detenerMotores()
{
    if (!motor)
        return;
    for (auto* bucle : {&*motor, &*rasante, &*rotor})
    {
        bucle->stop();
        bucle->setVolume(0.f);
    }
}

void Sonido::reproducir(const EventoSonoro& evento, sf::Vector2f camara, sf::Vector2f vista)
{
    if (!motor)
        return;
    const auto [proximidad, paneo] = ubicar(evento.posicion, camara, vista);
    switch (evento.tipo)
    {
    case TipoDeSonido::DisparoPropio:
        tocar(tirosPropios, 49.f, 1.f, paneo * 0.35f);
        break;
    case TipoDeSonido::DisparoAjeno:
        tocar(tirosAjenos, 17.f * proximidad, 0.81f, paneo);
        break;
    case TipoDeSonido::Impacto:
        tocar(impactos, 46.f * proximidad, 1.f, paneo);
        break;
    case TipoDeSonido::ExplosionBomba:
        tocar(explosiones, 62.f * proximidad, .94f, paneo);
        break;
    case TipoDeSonido::Choque:
        tocar(explosiones, 60.f * proximidad, .86f, paneo);
        break;
    case TipoDeSonido::Derribo:
        tocar(explosiones, 55.f * proximidad, 1.10f, paneo);
        break;
    case TipoDeSonido::RadioDetectada:
        tocar(radio, 26.f * proximidad, 0.90f, paneo);
        break;
    case TipoDeSonido::RadioConfirmada:
        tocar(radio, 34.f * proximidad, 1.30f, paneo);
        break;
    }
}

void Sonido::pausar()
{
    if (!motor)
        return;
    for (auto* bucle : {&*motor, &*rasante, &*rotor})
    {
        bucle->pause();
        bucle->setVolume(0.f);
    }
    for (auto* grupo : {&tirosPropios, &tirosAjenos, &impactos, &explosiones, &radio, &entrega})
        for (auto& voz : *grupo)
            voz.stop();
}
