#pragma once

#include <array>
#include <cstddef>

// Medidas en píxeles de cada fila de VehiculosDeEvacuacion.png.
// Los dos ejes se cuentan de atrás hacia adelante.
struct Chasis
{
    float escala;
    float alto;
    std::array<float, 2> ejes;
    float radio;
    float recorridoSuspension;
    float frecuenciaAngular;

    float desplazamientoX(std::size_t eje) const { return (ejes[eje] - 128.f) * escala; }
};

inline constexpr std::array<Chasis, 3> chasisDelConvoy{{
    {0.0142f, 108.f, {75.f,  188.f},  22.25f, 5.5f, 18.f}, // Unimog
    {0.0133f, 108.f, {66.5f, 210.f},  17.4f,  3.8f, 13.f}, // Minibús
    {0.0119f,  97.f, {63.5f, 208.5f}, 20.5f,  5.f,  23.f}  // Camioneta
}};

struct RodajeDelConvoy
{
    float recorrido = 0.f;
    std::array<float, 2> altura{};
    std::array<float, 2> velocidad{};

    void actualizar(const Chasis& chasis, float x, float paso, bool averiado);
    void sacudir();
};
