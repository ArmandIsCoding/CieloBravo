#include "Pucara.h"
#include "Dibujo.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
constexpr float radianesPorGrado = 0.01745329252f;

float acercar(float actual, float destino, float maximoPaso)
{
    return actual + std::clamp(destino - actual, -maximoPaso, maximoPaso);
}

sf::Vector2f rotar(sf::Vector2f punto, float grados)
{
    const float coseno = std::cos(grados * radianesPorGrado);
    const float seno = std::sin(grados * radianesPorGrado);
    return {coseno * punto.x - seno * punto.y, seno * punto.x + coseno * punto.y};
}
}

sf::Vector2f Pucara::direccion() const
{
    return rotar({1.f, 0.f}, anguloDeCabeceo);
}

sf::Vector2f Pucara::anclaje(sf::Vector2f punto) const
{
    punto.y *= std::cos(anguloDeAlabeo * radianesPorGrado);
    return centro + rotar(punto, anguloDeCabeceo);
}

std::optional<sf::Vector2f> Pucara::actualizar(float paso, sf::Vector2f mando)
{
    faseDeHelices = std::fmod(faseDeHelices + 360.f * 2.2f * (1.f + empuje * 0.48f) * paso, 360.f);
    if (!enVuelo())
    {
        esperaTrasElChoque -= paso;
        if (enVuelo())
            reaparecer();
        return std::nullopt;
    }

    proteccionRestante = std::max(0.f, proteccionRestante - paso);
    avanzar(paso, mando);
    actualizarAlabeo(paso, mando.y);

    sf::Vector2f contacto = puntoInferior();
    if (contacto.y > alturaDelSuelo)
        return std::nullopt;
    centro.y += alturaDelSuelo - contacto.y;
    contacto.y = alturaDelSuelo;
    iniciarReaparicion();
    return contacto;
}

bool Pucara::recibirImpacto()
{
    if (!enVuelo() || proteccionRestante > 0.f)
        return false;
    if (--estructura == 0)
        iniciarReaparicion();
    else
        proteccionRestante = 1.15f;
    return true;
}

void Pucara::reiniciar(sf::Vector2f posicion)
{
    estructura = integridadMaxima;
    esperaTrasElChoque = 0.f;
    proteccionRestante = 0.f;
    centro = posicion;
    velocidadDeVuelo = {velocidadDeCrucero, 0.f};
    anguloDeCabeceo = 0.f;
    rapidez = velocidadDeCrucero;
    empuje = 0.f;
    aerofreno = 0.f;
    velocidadDeGiro = 0.f;
    sentidoHorizontal = 1.f;
    enPerdida = false;
    anguloDeAlabeo = 0.f;
    velocidadDeAlabeo = 0.f;
    deRegreso = false;
    faseDeHelices = 0.f;
}

void Pucara::iniciarReaparicion()
{
    estructura = 0;
    esperaTrasElChoque = 0.85f;
    velocidadDeVuelo = {};
    empuje = 0.f;
    aerofreno = 0.f;
}

void Pucara::avanzar(float paso, sf::Vector2f mando)
{
    empuje = acercar(empuje, std::clamp(mando.x, 0.f, 1.f), paso / 0.35f);
    aerofreno = acercar(aerofreno, std::clamp(-mando.x, 0.f, 1.f), paso / 0.30f);
    const float aceleracionDeGiro = std::abs(mando.y) > 0.01f ? 225.f : 480.f;
    velocidadDeGiro = acercar(velocidadDeGiro, mando.y * 97.f, aceleracionDeGiro * paso);

    sf::Vector2f nariz = direccion();
    if (std::abs(nariz.x) > 0.15f)
        sentidoHorizontal = nariz.x > 0.f ? 1.f : -1.f;
    // En una trepada sostenida cae la nariz. Durante un rizo el piloto ya la está girando.
    if (rapidez < velocidadDeCrucero * 0.4f && nariz.y > 0.5f && std::abs(velocidadDeGiro) < 40.f)
        enPerdida = true;
    if (nariz.y < -0.2f)
        enPerdida = false;

    const float caidaDeNariz = enPerdida ? -sentidoHorizontal * 46.f : 0.f;
    anguloDeCabeceo = std::remainder(anguloDeCabeceo + (velocidadDeGiro + caidaDeNariz) * paso, 360.f);
    nariz = direccion();
    const float velocidadDeMotor = velocidadDeCrucero * (1.f + empuje * 0.8f);
    const float respuesta = rapidez < velocidadDeMotor ? 0.65f : 0.14f;
    // El panel abierto disipa más envión al salir de una picada. A baja velocidad
    // el arrastre disminuye y el motor alcanza una marcha de vuelo más lenta.
    const float arrastreDelFreno = aerofreno * rapidez * (0.5f + 0.025f * rapidez);

    // Al levantar la nariz en una picada todavía se desciende unos instantes.
    // Se intercambia velocidad por altura cuando empieza a subir la trayectoria.
    const float rapidezMinima = velocidadDeCrucero * 0.24f;
    const float pendiente = velocidadDeVuelo.y / std::max(velocidadDeVuelo.length(), rapidezMinima);
    const float aceleracion = (velocidadDeMotor - rapidez) * respuesta - arrastreDelFreno - 8.2f * pendiente;
    rapidez = std::clamp(rapidez + aceleracion * paso, rapidezMinima, velocidadMaxima);
    sf::Vector2f velocidadBuscada = nariz * rapidez;
    if (enPerdida)
        velocidadBuscada.y -= 2.6f;

    // La trayectoria tarda en alcanzar el nuevo rumbo de la nariz.
    velocidadDeVuelo += (velocidadBuscada - velocidadDeVuelo) * (1.f - std::exp(-4.1f * paso));
    centro += velocidadDeVuelo * paso;
}

void Pucara::actualizarAlabeo(float paso, float mandoDeGiro)
{
    constexpr float inclinacionEnGiro = 35.f;
    constexpr float rapidezMaxima = 175.f;  // grados/s
    constexpr float aceleracion = 680.f;    // grados/s²

    // Al sostener el giro se puede pasar invertido por la cima del rizo. Al soltar
    // se toma como meta el lado que deja arriba la cabina, incluso a mitad del alabeo.
    const float horizontal = direccion().x;
    const bool mandoSuelto = std::abs(mandoDeGiro) < 0.12f;
    if (mandoSuelto && std::abs(horizontal) > 0.55f)
        deRegreso = horizontal < 0.f;
    const float nivelado = deRegreso ? 180.f : 0.f;
    const float objetivo = nivelado + (mandoSuelto ? 0.f : inclinacionEnGiro * mandoDeGiro);
    float diferencia = std::remainder(objetivo - anguloDeAlabeo, 360.f);
    if (std::abs(diferencia) == 180.f && velocidadDeAlabeo != 0.f)
        diferencia = std::copysign(180.f, velocidadDeAlabeo);

    const float cambioMaximo = aceleracion * paso;
    if (std::abs(diferencia) < 0.01f && std::abs(velocidadDeAlabeo) <= cambioMaximo)
    {
        anguloDeAlabeo += diferencia;
        velocidadDeAlabeo = 0.f;
        return;
    }

    // Reservamos el avance de este paso y la distancia de frenado v²/(2a).
    // Si cambia la orden, la nueva curva arranca con la velocidad angular que ya traía el avión.
    const float signo = std::copysign(1.f, diferencia);
    const float medioCambio = 0.5f * cambioMaximo;
    const float distanciaDisponible = std::abs(diferencia) - 0.5f * paso * signo * velocidadDeAlabeo;
    const float radicando = medioCambio * medioCambio + 2.f * aceleracion * distanciaDisponible;
    const float rapidezParaFrenar = std::sqrt(std::max(0.f, radicando)) - medioCambio;
    const float velocidadBuscada = signo * std::clamp(rapidezParaFrenar, 0.f, rapidezMaxima);
    const float velocidadAnterior = velocidadDeAlabeo;
    velocidadDeAlabeo = acercar(velocidadAnterior, velocidadBuscada, cambioMaximo);
    const float avance = (velocidadAnterior + velocidadDeAlabeo) * 0.5f * paso;
    if (std::abs(velocidadAnterior) <= cambioMaximo && signo * avance >= std::abs(diferencia))
    {
        anguloDeAlabeo += diferencia;
        velocidadDeAlabeo = 0.f;
    }
    else
        anguloDeAlabeo += avance;
}

int Pucara::cuadroDeAlabeo() const
{
    const float vuelta = std::remainder(anguloDeAlabeo, 360.f);
    const int cuadro = static_cast<int>(std::lround(vuelta / gradosPorCuadro));
    return (cuadro + cuadrosDeAlabeo) % cuadrosDeAlabeo;
}

sf::Vector2f Pucara::puntoInferior() const
{
    sf::Vector2f inferior{0.f, std::numeric_limits<float>::max()};
    const auto& pose = posesDeAlabeo[cuadroDeAlabeo()];
    for (sf::Vector2f vertice : pose.contorno)
    {
        const sf::Vector2f mundo = centro + rotar(vertice, anguloDeCabeceo);
        if (mundo.y < inferior.y)
            inferior = mundo;
    }
    return inferior;
}

void Pucara::reaparecer()
{
    estructura = integridadMaxima;
    proteccionRestante = 1.6f;
    centro.y = alturaInicial;
    anguloDeCabeceo = sentidoHorizontal > 0.f ? 0.f : 180.f;
    velocidadDeGiro = 0.f;
    enPerdida = false;
    rapidez = velocidadDeCrucero;
    velocidadDeVuelo = direccion() * rapidez;
    deRegreso = sentidoHorizontal < 0.f;
    anguloDeAlabeo = deRegreso ? 180.f : 0.f;
    velocidadDeAlabeo = 0.f;
}

void Pucara::dibujar(Dibujo& dibujo) const
{
    if (!enVuelo())
        return;

    const int cuadro = cuadroDeAlabeo();
    const auto& pose = posesDeAlabeo[cuadro];
    const float profundidad = std::cos(anguloDeAlabeo * radianesPorGrado);
    const float fase = (faseDeHelices + anguloDeAlabeo) * radianesPorGrado;
    const float coseno = std::cos(fase);
    const float seno = std::sin(fase);
    auto color = sf::Color::White;
    if (proteccionRestante > 0.f)
    {
        const float pulso = std::abs(std::sin(proteccionRestante * 8.f));
        color.a = static_cast<std::uint8_t>(255.f - 130.f * pulso);
    }
    const auto dibujarHelice = [&](sf::Vector2f buje, float escala)
    {
        const sf::Vector2f ejeX{0.16f * escala * coseno, escala * seno};
        const sf::Vector2f ejeY{-0.16f * escala * seno, escala * coseno};
        dibujo.proyectado(Imagen::HeliceTripala, centro + rotar(buje, anguloDeCabeceo),
                          rotar(ejeX, anguloDeCabeceo), rotar(ejeY, anguloDeCabeceo), color);
    };
    // Los motores intercambian profundidad al mostrar el costado opuesto.
    const bool aDelante = profundidad >= 0.f;
    const float perspectiva = 0.08f * std::abs(profundidad);
    dibujarHelice(aDelante ? pose.motorB : pose.motorA, 0.92f - perspectiva);
    dibujo.pucara(cuadro, centro, anguloDeCabeceo, color);
    dibujarHelice(aDelante ? pose.motorA : pose.motorB, 0.92f + perspectiva);
}
