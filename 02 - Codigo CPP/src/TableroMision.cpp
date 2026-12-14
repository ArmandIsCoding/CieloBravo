#include "TableroMision.h"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/View.hpp>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace
{
constexpr sf::Color fondo{20, 37, 49, 241};
constexpr sf::Color borde{70, 103, 118};
constexpr sf::Color blanco{243, 236, 214};
constexpr sf::Color claro{183, 205, 207};
constexpr sf::Color celeste{98, 216, 214};
constexpr sf::Color verde{149, 221, 176};
constexpr sf::Color ambar{248, 192, 106};
constexpr sf::Color coral{255, 138, 116};
constexpr sf::Color violeta{225, 189, 249};
constexpr sf::Color apagado{53, 74, 84};
constexpr std::array nombres{L"Unimog", L"Minibús", L"Camioneta"};

void rectangulo(sf::RenderTarget& destino, sf::Vector2f posicion, sf::Vector2f tamano, sf::Color color)
{
    sf::RectangleShape rect(tamano);
    rect.setPosition(posicion);
    rect.setFillColor(color);
    destino.draw(rect);
}

void placa(sf::RenderTarget& destino, sf::Vector2f posicion, sf::Vector2f tamano, sf::Color acento)
{
    rectangulo(destino, posicion + sf::Vector2f{4.f, 5.f}, tamano, {10, 19, 27, 156});
    rectangulo(destino, posicion, tamano, borde);
    rectangulo(destino, posicion + sf::Vector2f{1.f, 1.f}, tamano - sf::Vector2f{2.f, 2.f}, fondo);
    rectangulo(destino, posicion, {3.f, tamano.y}, acento);
}

void rotulo(sf::RenderTarget& destino, const sf::Font& fuente, std::wstring_view contenido, sf::Vector2f posicion,
            unsigned alto, sf::Color color, bool negrita = false, bool centrado = false)
{
    sf::Text texto(fuente, sf::String(std::wstring(contenido)), alto);
    texto.setFillColor(color);
    if (negrita)
        texto.setStyle(sf::Text::Bold);
    const auto caja = texto.getLocalBounds();
    texto.setPosition({posicion.x - caja.position.x - (centrado ? caja.size.x * 0.5f : 0.f), posicion.y - caja.position.y});
    destino.draw(texto);
}

std::wstring numero(int valor)
{
    return std::to_wstring(valor);
}

std::wstring reloj(float tiempo)
{
    const int segundos = static_cast<int>(std::max(0.f, tiempo));
    const int resto = segundos % 60;
    return numero(segundos / 60) + (resto < 10 ? L":0" : L":") + numero(resto);
}

std::wstring_view tramo(TramoDeMision valor)
{
    switch (valor)
    {
    case TramoDeMision::Serranias: return L"Serranías";
    case TramoDeMision::Pueblo: return L"Pueblo";
    case TramoDeMision::Puna: return L"Puna";
    }
    return L"";
}

std::wstring_view avisoDeRadio(RadioEnTablero radio)
{
    switch (radio)
    {
    case RadioEnTablero::Transmitiendo: return L"Scout transmitiendo";
    case RadioEnTablero::Interrumpida: return L"Llamada del Scout interrumpida";
    case RadioEnTablero::Confirmada: return L"Scout confirmó la llegada de refuerzos";
    case RadioEnTablero::Silencio: return {};
    }
    return {};
}

void tecla(sf::RenderTarget& destino, const sf::Font& fuente, sf::Vector2f pos,
           std::wstring_view tecla, float ancho, std::wstring_view accion, sf::Color acento)
{
    rectangulo(destino, pos, {ancho, 22.f}, apagado);
    rectangulo(destino, pos + sf::Vector2f{0.f, 21.f}, {ancho, 1.f}, acento);
    rotulo(destino, fuente, tecla, pos + sf::Vector2f{ancho * 0.5f, 4.f}, 13, acento, true, true);
    rotulo(destino, fuente, accion, pos + sf::Vector2f{ancho + 10.f, 3.f}, 16, blanco);
}

void dibujarVehiculos(sf::RenderTarget& destino, const sf::Font& fuente, const VistaDeMision& mision, sf::Vector2f pos)
{
    for (std::size_t i = 0; i < mision.vehiculos.size(); ++i)
    {
        const auto& vehiculo = mision.vehiculos[i];
        const auto punto = pos + sf::Vector2f{static_cast<float>(i) * 99.f, 0.f};
        sf::Color color = vehiculo.integridad <= 1 ? ambar : verde;
        std::wstring estado = numero(vehiculo.integridad) + L"/" + numero(vehiculo.integridadMaxima);
        if (vehiculo.estado == EstadoVehiculoEnTablero::Llego)
        {
            color = celeste;
            estado = L"Llegó";
        }
        else if (vehiculo.estado == EstadoVehiculoEnTablero::Perdido)
        {
            color = coral;
            estado = L"Perdido";
        }
        rotulo(destino, fuente, nombres[i], punto, 12, claro);
        const float salud = vehiculo.estado == EstadoVehiculoEnTablero::Llego
            ? 1.f : std::clamp(static_cast<float>(vehiculo.integridad) / std::max(1, vehiculo.integridadMaxima), 0.f, 1.f);
        rectangulo(destino, punto + sf::Vector2f{0.f, 18.f}, {84.f, 4.f}, apagado);
        rectangulo(destino, punto + sf::Vector2f{0.f, 18.f}, {84.f * salud, 4.f}, color);
        rotulo(destino, fuente, estado, punto + sf::Vector2f{0.f, 27.f}, 12, color, true);
    }
}

void dibujarRescate(sf::RenderTarget& destino, const sf::Font& fuente, const VistaDeMision& mision, sf::Vector2f pos)
{
    const auto& rescate = mision.rescate;
    const auto* nombre = nombres[rescate.vehiculo];
    std::wstring mensaje;
    sf::Color color = claro;
    switch (rescate.fase)
    {
    case FaseDeRescate::Disponible: mensaje = L"Suministros disponibles"; break;
    case FaseDeRescate::Acercamiento: mensaje = std::wstring(L"En camino → ") + nombre; break;
    case FaseDeRescate::Descarga:
        mensaje = std::wstring(L"Entrega → ") + nombre;
        color = celeste;
        rectangulo(destino, pos + sf::Vector2f{239.f, 5.f}, {55.f, 4.f}, apagado);
        rectangulo(destino, pos + sf::Vector2f{239.f, 5.f}, {55.f * rescate.cable, 4.f}, celeste);
        break;
    case FaseDeRescate::Entregado: mensaje = std::wstring(nombre) + L"   +1 de integridad"; color = verde; break;
    case FaseDeRescate::SinCarga:
        mensaje = mision.tramo == TramoDeMision::Puna ? L"Sin suministros" : L"Recarga en el próximo tramo";
        break;
    }
    rectangulo(destino, pos - sf::Vector2f{0.f, 7.f}, {294.f, 1.f}, apagado);
    rotulo(destino, fuente, L"CÓNDOR", pos, 12, celeste, true);
    rotulo(destino, fuente, mensaje, pos + sf::Vector2f{75.f, 0.f}, 13, color);
}

void dibujarVuelo(sf::RenderTarget& destino, const sf::Font& fuente, const VistaDeMision& mision, sf::Vector2f pantalla)
{
    const auto radio = avisoDeRadio(mision.radio);
    const int avisos = static_cast<int>(mision.lejos) + static_cast<int>(!radio.empty());
    const sf::Vector2f tamano{320.f, 166.f + 19.f * static_cast<float>(avisos)};
    const sf::Vector2f pos{pantalla.x - tamano.x - 16.f, 16.f};
    placa(destino, pos, tamano, mision.lejos ? ambar : celeste);
    rotulo(destino, fuente, L"ESCOLTA · RUTA 40", pos + sf::Vector2f{13.f, 10.f}, 12, celeste, true);
    rotulo(destino, fuente, tramo(mision.tramo), pos + sf::Vector2f{13.f, 30.f}, 21, blanco, true);
    rotulo(destino, fuente, reloj(mision.tiempo), pos + sf::Vector2f{272.f, 13.f}, 14, claro, true);
    constexpr float anchoDeRuta = 294.f;
    const auto inicio = pos + sf::Vector2f{13.f, 65.f};
    rectangulo(destino, inicio, {anchoDeRuta, 5.f}, apagado);
    rectangulo(destino, inicio, {anchoDeRuta * std::clamp(mision.progreso, 0.f, 1.f), 5.f}, celeste);
    for (float marca : {1.f / 3.f, 2.f / 3.f})
        rectangulo(destino, inicio + sf::Vector2f{anchoDeRuta * marca, -2.f}, {1.f, 9.f}, claro);
    dibujarVehiculos(destino, fuente, mision, pos + sf::Vector2f{13.f, 85.f});
    dibujarRescate(destino, fuente, mision, pos + sf::Vector2f{13.f, 141.f});
    float y = pos.y + 160.f;
    if (mision.lejos)
    {
        const auto indicacion = mision.direccionDelConvoy < 0 ? L"← Convoy" :
            mision.direccionDelConvoy > 0 ? L"Convoy →" : L"↓ Convoy";
        rotulo(destino, fuente, indicacion, {pos.x + 13.f, y}, 14, ambar, true);
        y += 19.f;
    }
    if (!radio.empty())
        rotulo(destino, fuente, radio, {pos.x + 13.f, y}, 14, violeta, true);
}

void dibujarIntroduccion(sf::RenderTarget& destino, const sf::Font& fuente, sf::Vector2f pantalla)
{
    const sf::Vector2f tamano{620.f, 370.f};
    const auto pos = (pantalla - tamano) * 0.5f;
    rectangulo(destino, {}, pantalla, {11, 23, 32, 120});
    placa(destino, pos, tamano, celeste);
    rotulo(destino, fuente, L"MISIÓN DE ESCOLTA · RUTA 40", pos + sf::Vector2f{25.f, 25.f}, 14, celeste, true);
    rotulo(destino, fuente, L"Último cruce de la Quebrada", pos + sf::Vector2f{25.f, 56.f}, 39, blanco, true);
    rotulo(destino, fuente, L"Protegé los tres vehículos de evacuación.", pos + sf::Vector2f{25.f, 117.f}, 22, blanco);
    rotulo(destino, fuente, L"Al menos dos tienen que llegar al final de la ruta.", pos + sf::Vector2f{25.f, 149.f}, 19, claro);
    rotulo(destino, fuente, L"Serranías  →  Pueblo  →  Puna", pos + sf::Vector2f{25.f, 195.f}, 19, ambar, true);
    rotulo(destino, fuente, L"Si el Scout transmite, todavía podés cortar la llamada.", pos + sf::Vector2f{25.f, 226.f}, 16, claro);
    rotulo(destino, fuente, L"Cóndor repara 1 punto de integridad del convoy por tramo.",
           pos + sf::Vector2f{25.f, 253.f}, 16, celeste);
    rotulo(destino, fuente, L"↑ / ↓  Velocidad    ← / →  Giro    Espacio  Ráfaga    B  Bomba",
           pos + sf::Vector2f{25.f, 280.f}, 15, claro);
    rectangulo(destino, pos + sf::Vector2f{25.f, 310.f}, {570.f, 1.f}, borde);
    tecla(destino, fuente, pos + sf::Vector2f{25.f, 328.f}, L"ENTER", 56.f, L"Iniciar escolta", celeste);
    tecla(destino, fuente, pos + sf::Vector2f{275.f, 328.f}, L"F2", 31.f, L"Vuelo libre", claro);
}

void dibujarResultado(sf::RenderTarget& destino, const sf::Font& fuente, const VistaDeMision& mision, sf::Vector2f pantalla)
{
    const bool ganaste = mision.fase == PantallaMision::Victoria;
    const auto acento = ganaste ? verde : coral;
    const sf::Vector2f tamano{620.f, 286.f};
    const auto pos = (pantalla - tamano) * 0.5f;
    rectangulo(destino, {}, pantalla, {11, 23, 32, 155});
    placa(destino, pos, tamano, acento);
    rotulo(destino, fuente, L"ÚLTIMO CRUCE DE LA QUEBRADA", pos + sf::Vector2f{25.f, 25.f}, 13, claro, true);
    rotulo(destino, fuente, ganaste ? L"Evacuación cumplida" : L"Escolta fallida", pos + sf::Vector2f{25.f, 53.f}, 41, acento, true);
    const int llegaron = static_cast<int>(std::ranges::count_if(mision.vehiculos, [](const VehiculoEnTablero& vehiculo) {
        return vehiculo.estado == EstadoVehiculoEnTablero::Llego;
    }));
    const float espaciado = 190.f;
    const auto dato = [&](int i, std::wstring_view nombre, std::wstring_view valor) {
        const auto punto = pos + sf::Vector2f{25.f + static_cast<float>(i) * espaciado, 140.f};
        rotulo(destino, fuente, nombre, punto, 14, claro, true);
        rotulo(destino, fuente, valor, punto + sf::Vector2f{0.f, 24.f}, 27, blanco, true);
    };
    if (!mision.resultado.empty())
        rotulo(destino, fuente, mision.resultado, pos + sf::Vector2f{25.f, 107.f}, 16, blanco);
    dato(0, L"Vehículos que llegaron", numero(llegaron) + L"/3");
    dato(1, L"Integridad del Pucará", numero(mision.integridadPucara) + L"/3");
    dato(2, L"Tiempo", reloj(mision.tiempo));
    rectangulo(destino, pos + sf::Vector2f{25.f, 220.f}, {570.f, 1.f}, borde);
    tecla(destino, fuente, pos + sf::Vector2f{25.f, 242.f}, L"ENTER / R", 77.f, L"Reintentar", acento);
    tecla(destino, fuente, pos + sf::Vector2f{275.f, 242.f}, L"F2", 31.f, L"Vuelo libre", claro);
}
}

TableroMision::TableroMision()
{
#ifdef _WIN32
    std::array<wchar_t, MAX_PATH> ruta{};
    const auto longitud = GetWindowsDirectoryW(ruta.data(), static_cast<UINT>(ruta.size()));
    if (longitud > 0 && longitud < ruta.size())
    {
        const auto carpeta = std::filesystem::path(ruta.data()) / L"Fonts";
        for (const auto* archivo : {L"segoeui.ttf", L"tahoma.ttf", L"arial.ttf"})
        {
            const auto candidato = carpeta / archivo;
            if (std::filesystem::exists(candidato) && fuente.openFromFile(candidato))
                return;
        }
    }
#else
    const auto candidato = std::filesystem::path("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    if (std::filesystem::exists(candidato) && fuente.openFromFile(candidato))
        return;
#endif
    throw std::runtime_error("No se pudo cargar una fuente del sistema para el tablero de misión.");
}

void TableroMision::dibujar(sf::RenderTarget& destino, const VistaDeMision& mision) const
{
    const sf::Vector2f pixeles(destino.getSize());
    if (pixeles.x <= 0.f || pixeles.y <= 0.f)
        return;
    const auto vistaAnterior = destino.getView();
    const float anchoMinimo = mision.fase == PantallaMision::Vuelo ? 720.f : 660.f;
    const float escala = std::min({pixeles.x / anchoMinimo, pixeles.y / 390.f,
                                  std::clamp(pixeles.x / 980.f, 1.f, 1.24f)});
    const auto pantalla = pixeles / escala;
    destino.setView(sf::View(sf::FloatRect({}, pantalla)));
    switch (mision.fase)
    {
    case PantallaMision::Introduccion: dibujarIntroduccion(destino, fuente, pantalla); break;
    case PantallaMision::Vuelo: dibujarVuelo(destino, fuente, mision, pantalla); break;
    case PantallaMision::Victoria:
    case PantallaMision::Derrota: dibujarResultado(destino, fuente, mision, pantalla); break;
    }
    destino.setView(vistaAnterior);
}
