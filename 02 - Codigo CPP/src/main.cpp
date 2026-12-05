#include "Juego.h"

#include <windows.h>

#include <cstdlib>
#include <exception>
#include <string>
#include <system_error>

namespace
{
std::filesystem::path carpetaDelEjecutable()
{
    // F5 y un doble clic pueden usar distintos directorios de trabajo.
    std::wstring ruta(260, L'\0');
    for (;;)
    {
        const DWORD largo = GetModuleFileNameW(nullptr, ruta.data(), static_cast<DWORD>(ruta.size()));
        if (largo == 0)
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category());
        if (largo < ruta.size())
        {
            ruta.resize(largo);
            return std::filesystem::path(ruta).parent_path();
        }
        ruta.resize(ruta.size() * 2);
    }
}
}

int main(int, char**)
{
    try
    {
        Juego juego(carpetaDelEjecutable() / "arte");
        juego.ejecutar();
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
        MessageBoxA(nullptr, error.what(), "Cielo Bravo", MB_OK | MB_ICONERROR);
        return EXIT_FAILURE;
    }
}
