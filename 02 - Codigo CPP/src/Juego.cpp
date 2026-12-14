#include "Juego.h"
#include "RutaDeEvacuacion.h"
#include "VistaDelDuelo.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
	constexpr float altoMinimoDeVista = 23.f;

	sf::VideoMode ventanaInicial(sf::Vector2u escritorio)
	{
		// Reservamos sitio para el marco de la ventana y la barra de tareas.
		const float escala = std::min({ 1.f, escritorio.x * 0.95f / 1280.f, escritorio.y * 0.90f / 900.f });
		return sf::VideoMode({ std::max(1u, static_cast<unsigned>(1280.f * escala)),
							  std::max(1u, static_cast<unsigned>(900.f * escala)) });
	}

	sf::Vector2f vistaParaVentana(sf::Vector2u pixeles)
	{
		const float aspecto = static_cast<float>(pixeles.x) / pixeles.y;
		const float alto = std::clamp(32.f / aspecto, altoMinimoDeVista, 32.f);
		return { alto * aspecto, alto };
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
			const sf::Vector2f stick{ sf::Joystick::getAxisPosition(i, sf::Joystick::Axis::X) / 100.f,
									-sf::Joystick::getAxisPosition(i, sf::Joystick::Axis::Y) / 100.f };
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
	tablero(carpetaArte / "Tablero.png"),
	pucara(dibujo.posesDelPucara()),
	convoy(RutaDeEvacuacion::destino, RutaDeEvacuacion::velocidad),
	encuentro(&convoy),
	sonido(carpetaArte.parent_path() / "sonidos")
{
	ventana.setKeyRepeatEnabled(false);
	ventana.setFramerateLimit(60);
	tamanoVista = vistaParaVentana(ventana.getSize());
	reiniciarVuelo(false);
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
			sonido.pausar();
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
	sonido.pausar();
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
		{
			sonido.pausar();
			rafagaPendiente = false;
			bombaPendiente = false;
		}
		if (const auto* tecla = evento->getIf<sf::Event::KeyPressed>())
		{
			using Tecla = sf::Keyboard::Scancode;
			if (tecla->scancode == Tecla::Escape)
			{
				ventana.close();
				return;
			}
			if (tecla->scancode == Tecla::F2)
			{
				reiniciarVuelo(!vueloLibre);
				continue;
			}
			if (!vueloLibre)
			{
				const bool iniciar = tecla->scancode == Tecla::Enter && mision.fase != PantallaMision::Vuelo;
				const bool reintentar = tecla->scancode == Tecla::R && mision.fase != PantallaMision::Introduccion;
				if (iniciar || reintentar)
				{
					reiniciarVuelo(false, PantallaMision::Vuelo);
					continue;
				}
				if (mision.fase != PantallaMision::Vuelo)
					continue;
			}
			if (tecla->scancode == Tecla::B)
				bombaPendiente = true;
			if (tecla->scancode == Tecla::Space)
				rafagaPendiente = true;
		}
	}
}

void Juego::actualizar(float paso, sf::Vector2f mando, bool disparando)
{
	if (!vueloLibre && mision.fase != PantallaMision::Vuelo)
		return;
	const float potencia = mando.y;
	// Izquierda gira en sentido antihorario: levanta la nariz al ir a la derecha
	// y la baja al volver hacia la izquierda. El giro es continuo al pasar la vertical.
	const float giro = -mando.x;
	const auto contacto = pucara.actualizar(paso, {potencia, giro});
	seguirAlPucara(paso);
	if (!vueloLibre)
		convoy.actualizar(paso);
	// Conservamos incluso un toque que empezó y terminó entre dos pasos de simulación.
	const bool pedirRafaga = std::exchange(rafagaPendiente, false) || disparando;
	const auto eventos = encuentro.actualizar(paso, pucara, centroCamara, tamanoVista, pedirRafaga,
		std::exchange(bombaPendiente, false), contacto);
	if (!vueloLibre)
	{
		const bool entrego = rescate.actualizar(paso, convoy);
		sonido.actualizarRescate(paso, rescate.posicion(), centroCamara, tamanoVista, entrego);
	}
	polvareda.actualizar(paso, pucara);
	sonido.actualizarMotor(paso, pucara);
	for (const auto& evento : eventos)
		sonido.reproducir(evento, centroCamara, tamanoVista);
	if (!vueloLibre)
		actualizarMision(paso);
}

void Juego::reiniciarVuelo(bool libre, PantallaMision fase)
{
	sonido.pausar();
	vueloLibre = libre;
	mision = {};
	mision.fase = fase;
	convoy = ConvoyEvacuacion(RutaDeEvacuacion::destino, RutaDeEvacuacion::velocidad);
	rescate = {};
	if (!libre)
		rescate.actualizar(0.f, convoy);
	encuentro = Encuentro(libre ? nullptr : &convoy);
	if (libre)
		pucara.reiniciar();
	else
		pucara.reiniciar({convoy.cabezaX() - 5.f, alturaDelSuelo + 5.3f});
	polvareda = {};
	miradaHorizontal = 1.f;
	rafagaPendiente = false;
	bombaPendiente = false;
	seguirAlPucara(0.f);
	actualizarVistaDeMision();
}

void Juego::actualizarMision(float paso)
{
	mision.tiempo += paso;
	actualizarVistaDeMision();
	const int llegados = convoy.llegados();
	if (llegados >= 2 && (llegados == convoy.posibles() || !pucara.enVuelo()))
	{
		mision.fase = PantallaMision::Victoria;
		mision.resultado = llegados == 3 ? L"Llegaron los tres vehículos." : L"Llegaron dos vehículos.";
	}
	else if (!pucara.enVuelo())
	{
		mision.fase = PantallaMision::Derrota;
		mision.resultado = L"Perdiste el Pucará durante la escolta.";
	}
	else if (convoy.posibles() < 2)
	{
		mision.fase = PantallaMision::Derrota;
		mision.resultado = L"Se perdieron dos vehículos de evacuación.";
	}
	if (mision.fase != PantallaMision::Vuelo)
		sonido.detenerMotores(); // Los últimos impactos todavía pueden sonar sobre el resultado.
}

void Juego::actualizarVistaDeMision()
{
	const float cabeza = convoy.cabezaX();
	mision.tramo = RutaDeEvacuacion::tramo(cabeza);
	mision.rescate = rescate.estado();
	mision.progreso = convoy.progreso();
	mision.integridadPucara = pucara.enVuelo() ? pucara.integridad() : 0;
	const auto distancia = pucara.posicion() - sf::Vector2f{cabeza - 4.f, alturaDelSuelo};
	mision.lejos = distancia.lengthSquared() > RutaDeEvacuacion::alcanceDeEscolta * RutaDeEvacuacion::alcanceDeEscolta;
	mision.direccionDelConvoy = std::abs(distancia.x) < 7.f ? 0 : (distancia.x > 0.f ? -1 : 1);
	switch (encuentro.radioDeMision())
	{
	case Encuentro::RadioDeMision::Silencio: mision.radio = RadioEnTablero::Silencio; break;
	case Encuentro::RadioDeMision::Transmitiendo: mision.radio = RadioEnTablero::Transmitiendo; break;
	case Encuentro::RadioDeMision::Interrumpida: mision.radio = RadioEnTablero::Interrumpida; break;
	case Encuentro::RadioDeMision::Confirmada: mision.radio = RadioEnTablero::Confirmada; break;
	}
	if (mision.tramo != TramoDeMision::Pueblo)
		mision.radio = RadioEnTablero::Silencio;
	for (std::size_t i = 0; i < convoy.vehiculos().size(); ++i)
	{
		const auto& vehiculo = convoy.vehiculos()[i];
		const auto estado = vehiculo.llego ? EstadoVehiculoEnTablero::Llego :
			vehiculo.activo() ? EstadoVehiculoEnTablero::EnRuta : EstadoVehiculoEnTablero::Perdido;
		mision.vehiculos[i] = {estado, vehiculo.integridad, ConvoyEvacuacion::integridadMaxima};
	}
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
	ventana.setView(sf::View({ centroCamara.x, -centroCamara.y }, tamanoVista));
	ventana.clear(sf::Color(94, 172, 221));
	dibujo.paisaje(centroCamara, tamanoVista, !vueloLibre);
	polvareda.dibujar(ventana);
	if (!vueloLibre)
		rescate.dibujar(dibujo, convoy);
	encuentro.dibujarCombatientes(dibujo);
	if (!vueloLibre)
		convoy.dibujar(dibujo);
	pucara.dibujar(dibujo);
	encuentro.dibujarEfectos(dibujo);
	dibujarTablero();
	if (!vueloLibre)
		tableroMision.dibujar(ventana, mision);
	ventana.display();
}

void Juego::dibujarTablero()
{
	// Debajo de la placa, el atlas guarda los rótulos de munición y velocidad.
	constexpr sf::Vector2i placa{ 148, 51 };
	const sf::Vector2f pantalla(ventana.getSize());
	const float escala = std::max(1.f, std::round(std::min(pantalla.x / 640.f, pantalla.y / 420.f)));
	const float escalaVisible = std::min({ escala, pantalla.x / (placa.x + 16.f), pantalla.y / (placa.y + 16.f) });
	if (escalaVisible <= 0.f)
		return;
	ventana.setView(sf::View(sf::FloatRect({ 0.f, 0.f }, pantalla / escalaVisible)));
	const sf::Vector2f margen{ 8.f, 8.f };
	sf::Sprite fondo(tablero, sf::IntRect({ 0, 0 }, placa));
	fondo.setPosition(margen);
	ventana.draw(fondo);

	int filaVelocidad = 61; // VELOCIDAD en vuelo libre
	if (pucara.aperturaDeAerofreno() > 0.05f)
		filaVelocidad = 77; // AEROFRENO
	else if (pucara.nivelDeAcelerador() > 0.05f)
		filaVelocidad = 69; // MOTOR +
	sf::Sprite rotuloVelocidad(tablero, sf::IntRect({ 0, filaVelocidad }, { 56, 7 }));
	rotuloVelocidad.setPosition(margen + sf::Vector2f{ 9.f, 6.f });
	ventana.draw(rotuloVelocidad);

	const bool recargando = encuentro.recargando();
	sf::Sprite rotulo(tablero, sf::IntRect({ recargando ? 55 : 0, 52 }, { 50, 7 }));
	rotulo.setPosition(margen + sf::Vector2f{ 9.f, 21.f });
	ventana.draw(rotulo);
	sf::RectangleShape rectangulo;
	auto barra = [&](float x, float y, float ancho, float alto, sf::Color color)
		{
			rectangulo.setSize({ ancho, alto });
			rectangulo.setPosition(margen + sf::Vector2f{ x, y });
			rectangulo.setFillColor(color);
			ventana.draw(rectangulo);
		};

	constexpr float anchoBarra = 69.f;
	const float velocidad = std::min(pucara.velocidad().length() / Pucara::velocidadMaxima, 1.f);
	const float crucero = Pucara::velocidadDeCrucero / Pucara::velocidadMaxima;
	barra(70.f, 7.f, std::round(anchoBarra * velocidad), 5.f, sf::Color(91, 210, 209));
	barra(70.f + std::round(anchoBarra * crucero), 6.f, 1.f, 8.f, sf::Color(220, 238, 231));

	const auto luzDeIntegridad = pucara.integridad() == 1 ? sf::Color(255, 132, 109) : sf::Color(149, 221, 176);
	for (int i = 0; i < Pucara::integridadMaxima; ++i)
		barra(70.f + i * 24.f, 38.f, 20.f, 5.f,
			i < pucara.integridad() ? luzDeIntegridad : sf::Color(62, 77, 80));

	if (recargando)
	{
		barra(70.f, 22.f, anchoBarra, 5.f, sf::Color(74, 65, 57));
		barra(70.f, 22.f, std::round(anchoBarra * encuentro.progresoDeRecarga()), 5.f, sf::Color(247, 171, 88));
	}
	else
	{
		for (int i = 0; i < Encuentro::capacidadDelCargador; ++i)
		{
			const float x = 70.f + 5.f * i + 4.f * (i / Encuentro::disparosPorRafaga);
			const auto color = i < encuentro.municionDisponible() ? sf::Color(244, 198, 122) : sf::Color(71, 81, 82);
			barra(x, 21.f, 4.f, 7.f, color);
		}
	}
	const auto& rival = encuentro.rivalDelDuelo();
	if (pucara.enVuelo() && rival.activo())
		VistaDelDuelo::indicador(ventana, rival.posicion(), centroCamara, tamanoVista, { margen, sf::Vector2f(placa) });
}
