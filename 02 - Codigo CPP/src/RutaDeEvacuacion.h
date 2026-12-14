#pragma once

enum class TramoDeMision { Serranias, Pueblo, Puna };

namespace RutaDeEvacuacion
{
inline constexpr float paralaje = 0.33f;
inline constexpr int laminasPorTramo = 5;
inline constexpr float anchoDeLamina = 1024.f / 30.f;
inline constexpr float limiteDeSerranias = (laminasPorTramo - 0.5f) * anchoDeLamina / paralaje;
inline constexpr float limiteDelPueblo = (2 * laminasPorTramo - 0.5f) * anchoDeLamina / paralaje;
inline constexpr float destino = (3 * laminasPorTramo - 0.85f) * anchoDeLamina / paralaje;
inline constexpr float velocidad = 8.25f;
inline constexpr float alcanceDeEscolta = 27.f;

constexpr TramoDeMision tramo(float cabeza)
{
    return cabeza < limiteDeSerranias ? TramoDeMision::Serranias
         : cabeza < limiteDelPueblo ? TramoDeMision::Pueblo : TramoDeMision::Puna;
}
}
