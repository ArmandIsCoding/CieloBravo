#include "Juego.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
constexpr float altoMinimoDeVista = 23.f;

sf::VideoMode ventanaInicial(sf::Vector2u escritorio)
{
    // Reservamos sitio para el marco de la ventana y la barra de tareas.
    const float escala = std::min({1.f, escritorio.x * 0.95f / 1280.f, escritorio.y * 0.90f / 900.f});
    return sf::VideoMode({std::max(1u, static_cast<unsigned>(1280.f * escala)),
                          std::max(1u, static_cast<unsigned>(900.f * escala))});
}

sf::Vector2f vistaParaVentana(sf::Vector2u pixeles)
{
    const float aspecto = static_cast<float>(pixeles.x) / pixeles.y;
    const float alto = std::clamp(32.f / aspecto, altoMinimoDeVista, 32.f);
    return {alto * aspecto, alto};
}

float alturaMinimaDeCamara(float altoDeVista)
{
    return alturaDelSuelo + altoDeVista / 2.f - Dibujo::medida(Imagen::Terraplen).y;
}

sf::Vector2f leerMando()
{
    using Tecla = sf::Keyboard::Scancode;
    const auto pulsada = [](Tecla a, Tecla b)
    {
        return sf::Keyboard::isKeyPressed(a) || sf::Keyboard::isKeyPressed(b);
    };
    const sf::Vector2f teclado{
        static_cast<float>(pulsada(Tecla::Right, Tecla::D) - pulsada(Tecla::Left, Tecla::A)),
        static_cast<float>(pulsada(Tecla::Up, Tecla::W) - pulsada(Tecla::Down, Tecla::S))
    };
    if (teclado != sf::Vector2f{})
        return teclado;

    // El stick izquierdo usa la misma convención que el teclado y una zona muerta central.
    for (unsigned int i = 0; i < sf::Joystick::Count; ++i)
    {
        if (!sf::Joystick::isConnected(i))
            continue;
        const sf::Vector2f stick{sf::Joystick::getAxisPosition(i, sf::Joystick::Axis::X) / 100.f,
                                -sf::Joystick::getAxisPosition(i, sf::Joystick::Axis::Y) / 100.f};
        const float magnitud = stick.length();
        if (magnitud > 0.125f)
            return (stick / magnitud) * std::clamp((magnitud - 0.125f) / 0.8f, 0.f, 1.f);
    }
    return {};
}
}

Juego::Juego(const std::filesystem::path& carpetaArte)
    : ventana(ventanaInicial(sf::VideoMode::getDesktopMode().size), L"Cielo Bravo — Quebrada de Humahuaca"),
      dibujo(ventana, carpetaArte),
      pucara(dibujo.posesDelPucara())
{
    ventana.setKeyRepeatEnabled(false);
    ventana.setFramerateLimit(60);
}

void Juego::ejecutar()
{
    constexpr float paso = 1.f / 60.f;
    sf::Clock reloj;
    float acumulado = 0.f;
    while (ventana.isOpen())
    {
        // Al continuar desde un breakpoint sólo recuperamos unos pocos pasos.
        const float transcurrido = std::min(reloj.restart().asSeconds(), 0.1f);
        procesarEventos();
        if (!ventana.isOpen())
            break;
        const sf::Vector2u pixeles = ventana.getSize();
        if (pixeles.x == 0 || pixeles.y == 0)
        {
            sf::sleep(sf::milliseconds(16));
            continue;
        }
        const sf::Vector2f nuevaVista = vistaParaVentana(pixeles);
        if (nuevaVista != tamanoVista)
        {
            tamanoVista = nuevaVista;
            seguirAlPucara(0.f);
        }

        if (ventana.hasFocus())
        {
            acumulado += transcurrido;
            const sf::Vector2f mando = leerMando();
            const bool disparando = sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::Space);
            while (acumulado >= paso)
            {
                actualizar(paso, mando, disparando);
                acumulado -= paso;
            }
        }
        dibujar();
    }
}

void Juego::procesarEventos()
{
    while (auto evento = ventana.pollEvent())
    {
        if (evento->is<sf::Event::Closed>())
        {
            ventana.close();
            return;
        }
        if (evento->is<sf::Event::FocusLost>())
            bombaPendiente = false;
        if (const auto* tecla = evento->getIf<sf::Event::KeyPressed>())
        {
            if (tecla->scancode == sf::Keyboard::Scancode::Escape)
            {
                ventana.close();
                return;
            }
            if (tecla->scancode == sf::Keyboard::Scancode::B)
                bombaPendiente = true;
        }
    }
}

void Juego::actualizar(float paso, sf::Vector2f mando, bool disparando)
{
    if (const auto contacto = pucara.actualizar(paso, mando))
        encuentro.mostrarChoque(*contacto);
    seguirAlPucara(paso);
    encuentro.actualizar(paso, pucara, centroCamara, tamanoVista, disparando, std::exchange(bombaPendiente, false));
}

void Juego::seguirAlPucara(float paso)
{
    const auto posicion = pucara.posicion();
    // En vuelo recto quedan dos tercios de la pantalla por delante del avión.
    // Al girar, la mirada cruza suavemente el centro hasta el otro lado.
    const float respuesta = 1.f - std::exp(-paso / 0.45f);
    miradaHorizontal += (pucara.direccion().x - miradaHorizontal) * respuesta;
    centroCamara.x = posicion.x + miradaHorizontal * tamanoVista.x / 6.f;

    // El impulso y la nariz anticipan tanto una trepada como una picada.
    // Cerca del piso dejamos la última baldosa apoyada en el borde inferior.
    const float minimo = alturaMinimaDeCamara(tamanoVista.y);
    centroCamara.y = std::max(centroCamara.y, minimo);
    const float anticipacion = std::clamp(pucara.velocidad().y * 0.9f + pucara.direccion().y * 1.6f,
                                          -tamanoVista.y * 0.16f, tamanoVista.y * 0.20f);
    const float objetivo = std::max(minimo, posicion.y + anticipacion);
    // Un cambio de tamaño o una reaparición necesita el encuadre nuevo de inmediato.
    if (paso == 0.f || std::abs(posicion.y - centroCamara.y) > tamanoVista.y / 2.f)
    {
        centroCamara.y = objetivo;
        velocidadVerticalCamara = 0.f;
        return;
    }

    // Mismo amortiguamiento vertical que SeguimientoDeVuelo, con respuesta de 0,22 s.
    constexpr float frecuencia = 2.f / 0.22f;
    const float x = frecuencia * paso;
    const float atenuacion = 1.f / (1.f + x + 0.48f * x * x + 0.235f * x * x * x);
    const float diferencia = centroCamara.y - objetivo;
    const float desplazamiento = (velocidadVerticalCamara + frecuencia * diferencia) * paso;
    velocidadVerticalCamara = (velocidadVerticalCamara - frecuencia * desplazamiento) * atenuacion;
    const float nuevaAltura = objetivo + (diferencia + desplazamiento) * atenuacion;
    if ((nuevaAltura - objetivo) * diferencia < 0.f)
    {
        centroCamara.y = objetivo;
        velocidadVerticalCamara = 0.f;
    }
    else
        centroCamara.y = std::max(nuevaAltura, minimo);
}

void Juego::dibujar()
{
    ventana.setView(sf::View({centroCamara.x, -centroCamara.y}, tamanoVista));
    ventana.clear(sf::Color(94, 172, 221));
    dibujo.paisaje(centroCamara, tamanoVista);
    encuentro.dibujarEnemigos(dibujo);
    pucara.dibujar(dibujo);
    encuentro.dibujarEfectos(dibujo);
    ventana.display();
}
