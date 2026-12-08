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
      muestraExplosion(carpetaSonidos / "Explosion.wav")
{
    // Una máquina sin salida de audio también puede ejecutar la demo.
    if (sf::PlaybackDevice::getAvailableDevices().empty())
        return;
    // Reservamos margen para el golpe grave cuando coincide con motor a fondo y ráfagas.
    sf::Listener::setGlobalVolume(82.f);
    motor.emplace(muestraMotor);
    rasante.emplace(muestraRasante);
    for (auto* bucle : {&*motor, &*rasante})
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
}

void Sonido::actualizarMotor(float paso, const Pucara& pucara)
{
    if (!motor)
        return;
    if (!pucara.enVuelo())
    {
        if (motor->getStatus() != Estado::Stopped)
        {
            motor->stop();
            rasante->stop();
            motor->setVolume(0.f);
            rasante->setVolume(0.f);
        }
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

void Sonido::reproducir(const EventoSonoro& evento, sf::Vector2f camara, sf::Vector2f vista)
{
    if (!motor)
        return;
    const float x = (evento.posicion.x - camara.x) / std::max(1.f, vista.x * 0.5f);
    const float y = (evento.posicion.y - camara.y) / std::max(1.f, vista.y * 0.5f);
    const float proximidad = std::clamp((1.72f - std::hypot(x, y)) / 1.3f, 0.f, 1.f);
    const float paneo = std::clamp(x, -1.f, 1.f) * 0.75f;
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
    }
}

void Sonido::pausar()
{
    if (!motor)
        return;
    motor->pause();
    rasante->pause();
    motor->setVolume(0.f);
    rasante->setVolume(0.f);
    for (auto* grupo : {&tirosPropios, &tirosAjenos, &impactos, &explosiones})
        for (auto& voz : *grupo)
            voz.stop();
}
