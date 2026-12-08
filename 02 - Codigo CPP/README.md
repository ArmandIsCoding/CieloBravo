# Cielo Bravo en C++ y SFML

Arrancás al mando de un Pucará gris claro, a ocho unidades sobre la pista de la Quebrada de Humahuaca. En la ventana inicial se ven 23 unidades de alto. La cámara anticipa la trepada y, a medida que ganás altura, los cerros salen de cuadro y aparecen otras capas de nubes. Podés seguir subiendo. En vuelo horizontal quedan dos tercios de pantalla delante de la nariz.

Si seguís hacia la derecha, los cerros estriados dan paso a un pueblo con cardones y puestos de tejidos. Después el horizonte se abre y aparece el mojón de la Ruta 40 entre los pastos de la puna. Si das media vuelta, vas a reconocer esos mismos lugares en orden inverso.

![El Pucará recorre las serranías, el pueblo y la puna.](capturas/VueloEnLaQuebrada.webp)

## Abrir y jugar

1. Abrí [CieloBravo.sln](CieloBravo.sln) en Visual Studio 2022 o 2026 con la carga de trabajo **Desarrollo para el escritorio con C++** y un SDK de Windows.
2. Elegí **Debug | x64** y presioná **F5**. La primera compilación descarga SFML 3.1.0 y verifica el archivo con SHA-256. Las siguientes usan la copia local.
3. Para ejecutar el juego por separado, compilá con **Release | x64** y abrí `bin\x64\Release\CieloBravo.exe`. Si lo copiás a otra carpeta, llevá también las DLL y las carpetas `arte` y `sonidos`.

| Control | Acción |
| --- | --- |
| **↑ / W** | Acelerás en cualquier rumbo. |
| **↓ / S** | Abrís el aerofreno. El Pucará pierde velocidad y sigue avanzando. |
| **Hacia la cola** | Levantás la nariz. Usá **← / A** si el avión mira a la derecha, o **→ / D** si mira a la izquierda. |
| **Hacia la punta** | Bajás la nariz. Usá **→ / D** si el avión mira a la derecha, o **← / A** si mira a la izquierda. |
| **Espacio** | Un toque suelta cuatro disparos. Si mantenés la barra, encadenás hasta tres ráfagas por cargador. Al vaciarlo, se recarga solo en 1,4 segundos. |
| **B** | Soltás una bomba por pulsación. Sale con el envión del avión, se adelanta y va inclinando la punta. La estela marca la curva que ya recorrió. |
| **Esc** | Cerrás la demo. |

Con el stick izquierdo usás las mismas direcciones. Hacia arriba das motor y hacia abajo abrís el aerofreno. Hacia la cola levantás la nariz y hacia la punta la bajás. Podés combinar los dos ejes en diagonal. El velocímetro marca **MOTOR +** al acelerar y **AEROFRENO** al frenar. Al soltar el mando, el freno se recoge y, en vuelo nivelado, la velocidad vuelve gradualmente a la marca blanca de crucero.

[![Pasada rasante con fuego cruzado. El tablero muestra MOTOR + durante la aceleración y AEROFRENO mientras el Pucará pierde velocidad.](capturas/VueloRasante.webp)](capturas/VueloRasante.webp)

Si bajás cerca del terraplén, las hélices levantan una estela de polvo. La nube es más densa cuanto más bajo y rápido pasás, y se queda en el camino cuando volvés a subir.

En una pasada baja, escuchá cómo sube el tono de los dos motores al dar potencia y cómo crece el soplido del aire sobre el terraplén. Al abrir el aerofreno, el tono baja a medida que perdés velocidad. Con **Espacio** se oyen cuatro golpes secos por ráfaga. Los impactos tienen un repique metálico corto. Cuando la bomba toca el suelo o un blanco, queda un retumbo grave que dura más. [Ver y escuchar una pasada de 10 segundos](capturas/PasadaConSonido.mp4)

### El duelo de la Ruta 40

[Ver y escuchar el duelo en la demo](capturas/DueloRuta40.mp4)

Al despegar, buscá la cola roja con dos franjas claras. Es el mismo rival en cada cruce. Si sale de cuadro, una flecha en el borde indica de qué lado va a volver. Para probar el sobrepaso, volá recto hacia la derecha un segundo y mantené **↓** para frenar. Cuando lo veas a punto de adelantarte, dale un toque a **←** para levantar la nariz y tocá **Espacio** al tenerlo delante. Cada acierto enciende su fuselaje y cuatro impactos lo derriban.

Después del primer cruce, acercate al suelo y seguí hasta la puna. El tanque que lleva las mismas franjas marca en ámbar los dos bordes del hueco por el que podés volar. Las dos oleadas de cinco rombos dejan libre esa abertura. Si el rival está en cuadro, puede cubrir la salida alta con dos tiros mientras vos acelerás por abajo. Después de la segunda oleada tenés más de tres segundos sin nuevas descargas para volver sobre el rival. Al regresar por la ruta podés encontrar al tanque donde lo dejaste y terminar de destruirlo con tres impactos o una bomba.

**Leé el fuego por su forma y color.** Tus tropas llevan casco verde con banda celeste y disparan trazos finos del mismo color. La infantería enemiga lleva una banda roja. Los rombos coral son disparos enemigos y se dibujan por encima del polvo y del fuego amigo. Durante el duelo la infantería se concentra en la pelea del terraplén. En el resto del recorrido también puede apuntarle al Pucará. Tus ráfagas y bombas pueden pasar entre los aliados.

El tablero muestra tres luces de **INTEGRIDAD**. Los tiros que llegan al centro del fuselaje quitan una luz. El avión parpadea mientras está protegido después de un impacto. Al perder la última luz o tocar el suelo, reaparecés a la altura inicial con la integridad y el cargador completos.

[Abrir los cuadros de marcha y tiro de ambos bandos](arte/Tropas.png)

### Aeronaves de la patrulla

Podés ver los encuentros tal como se juegan, desde el cruce de los Harrier con el Pucará hasta la suelta de bombas del Vulcan y la salida de los soldados por la rampa del Chinook. [Ver la grabación con sonido (MP4)](capturas/EncuentrosEnLaQuebrada.mp4)

![Lámina de reconocimiento de las nueve aeronaves de la patrulla.](capturas/FlotaBritanica.webp)

- **Sea Harrier y Harrier GR.3.** Entran de frente, te cruzan y viran para buscarte la cola. El Sea Harrier gira más cerrado. El GR.3 camuflado abre más el viraje y recupera distancia más rápido. El destello ámbar en el morro anticipa una ráfaga de dos tiros. Si frenás y el caza te sobrepasa, tenés una oportunidad de devolverle el fuego.
- **Avro Vulcan.** Un anillo ámbar bajo el fuselaje anuncia una tanda de hasta tres bombas. Salen espaciadas, conservan el envión de la pasada y dibujan curvas rojizas hacia el suelo. Si seguís en la zona, podés verlo dar la vuelta y hacer una segunda pasada.
- **Chinook.** En vuelo bajo podés verlo frenar, apoyar las ruedas y dejar salir hasta tres soldados por la rampa trasera. Los refuerzos marchan y disparan junto a las tropas enemigas. Si derribás el transporte durante la descarga, los que ya bajaron siguen peleando.

Los otros cinco helicópteros también se distinguen en movimiento. El Sea King alterna avance y vuelo lento, el Wessex apenas cambia de altura y el Lynx acelera en tramos cortos. El Gazelle dibuja ondulaciones amplias y el Scout avanza a impulsos más breves.

Los impactos comunes hacen saltar una chispa. Al derribar una aeronave aparece un fogonazo, se abre una onda y quedan brasas entre el humo. Si la bomba toca tierra, el polvo se extiende a ras del camino. Se oye un golpe grave al comienzo y una cola que se apaga después. [Ver y escuchar las explosiones (MP4, 8,2 s)](capturas/FlotaYExplosiones.mp4)

**Probá el medio rizo.** Volá hacia la derecha a velocidad de crucero, mantené **←** unos dos segundos y soltá cuando la nariz apunte hacia la izquierda, cerca del horizonte. El Pucará queda invertido durante la maniobra y gira sobre su eje longitudinal hasta recuperar la cabina arriba. Ahora que volvés hacia la izquierda, un toque a **→** levanta la nariz. Si volvés a tocar el mando, la animación continúa desde el ángulo y la velocidad de giro que ya tenía.

**Probá el envión de una picada.** Volá hacia la derecha. Mantené **↑** para acelerar y tocá **←** para levantar la nariz. Cuando hayas ganado altura, soltá el acelerador y usá **→** para entrar en una picada suave. La barra celeste de **VELOCIDAD** pasa la marca blanca de crucero. Antes de llegar al suelo, levantá la nariz con **←**. El Pucará sigue rápido al salir de la picada y la barra baja a medida que ganás altura.

Abajo del velocímetro, el **CARGADOR** muestra doce cartuchos agrupados de a cuatro. Cada disparo apaga uno. Cuando aparece **RECARGA**, la barra ámbar indica cuánto falta para volver a disparar.

## Seguir un cuadro en el depurador

Poné un punto de interrupción con **F9** en la primera línea de [Juego::actualizar](src/Juego.cpp). Presioná **F5** y usá **F11** para entrar en la actualización del Pucará. Inspeccioná `mando`, `anguloDeCabeceo` y `velocidadDeVuelo` en **Variables locales**. Al girar, la nariz cambia de rumbo antes que la velocidad. La simulación avanza en pasos de 1/60 de segundo y limita el tiempo acumulado al continuar desde una pausa del depurador.

| Archivo | Qué podés seguir |
| --- | --- |
| [main.cpp](src/main.cpp) | Ubica el arte junto al ejecutable e inicia el juego. |
| [Juego.cpp](src/Juego.cpp) | Lee los controles, avanza la simulación, sigue al avión con la cámara y ordena el dibujo del cuadro. |
| [Pucara.cpp](src/Pucara.cpp) | Calcula empuje, giro, inercia y pérdida de velocidad en trepada. Selecciona la pose, anima ambas hélices y detecta el contacto con el camino. |
| [Encuentro.cpp](src/Encuentro.cpp) | Distribuye los aviones, tanques y tropas. En `buscarObjetivo` podés seguir a quién apunta cada unidad. En `avanzarProyectil` podés ver qué bando recibe el impacto. |
| [RivalDeDuelo.cpp](src/RivalDeDuelo.cpp) | Controla el duelo del rival de cola roja y los cruces, persecuciones y virajes de los dos Harrier de patrulla. |
| [PasadaVulcan.cpp](src/PasadaVulcan.cpp) | Recorre la ida y la vuelta del bombardero y marca el aviso y la suelta de cada bomba. |
| [DesembarcoChinook.cpp](src/DesembarcoChinook.cpp) | Controla el descenso, la parada y el despegue. En cada salida por la rampa entrega la posición del nuevo soldado a `Encuentro`. |
| [TanqueDeDuelo.cpp](src/TanqueDeDuelo.cpp) | Fija el rumbo al dar el aviso, emite las dos oleadas y mide el descanso. |
| [Sonido.cpp](src/Sonido.cpp) | Mezcla los motores según el acelerador, la velocidad y la altura. Reproduce cada disparo, impacto o explosión cuando ocurre y ubica el fuego cruzado en estéreo. |
| [FlotaBritanica.cpp](src/FlotaBritanica.cpp) | Contiene los nueve perfiles, la escala de sus fuselajes y los puntos de giro de las palas. |
| [Explosiones.cpp](src/Explosiones.cpp) | Anima el fogonazo, la onda, las brasas, el polvo y el humo en el punto de impacto. |
| [Polvareda.cpp](src/Polvareda.cpp) | Emite polvo según la altura y el avance del Pucará. Cada bocanada conserva su posición en el mundo y se dispersa tras la pasada. |
| [Dibujo.cpp](src/Dibujo.cpp) | Carga las texturas, conserva sus pivotes y dibuja las capas del paisaje. El mundo del juego tiene Y hacia arriba. La conversión al eje de SFML ocurre al dibujar. |

En `Dibujo::paisaje`, el arreglo `recorrido` ordena las tres láminas. Comparten el borde inferior y un cielo transparente que deja ver las nubes del juego. [Serranías](arte/Serranias.png) · [Pueblo](arte/Pueblo.png) · [Puna](arte/Puna.png) · [Indicaciones de arte](../00%20-%20Arte/galeria/paisajes-de-jujuy.txt)

## Cómo se dibuja el Pucará

La [plancha de alabeo](arte/AlabeoDelPucara.png) contiene 72 cuadros de 300 × 300 píxeles, con el mismo pivote y un paso de 5°. El [perfil original](arte/Pucara.png) y las [vistas desde arriba y abajo](arte/PucaraVistasEnPlanta.png) dan color a las distintas caras del avión. El cuadro 0 muestra el costado, el 18 muestra el dorso, el 36 muestra el costado opuesto con la cabina abajo y el 54 muestra el vientre.

Para seguir la maniobra en Visual Studio, poné un punto de interrupción en `Pucara::actualizarAlabeo` e inspeccioná `anguloDeAlabeo` y `velocidadDeAlabeo`. El cabeceo rota el avión entero. Al dibujar, cada [hélice](arte/HeliceTripala.png) gira sobre el eje de su motor. Al cargar el atlas se mide la silueta de cada cuadro para que el contacto de las alas con la pista coincida con lo que ves.

![Detalle de la recuperación desde vuelo invertido capturada con SFML.](capturas/RecuperacionDelPucara.webp)

<details>
<summary>Indicaciones de arte usadas con ImageGen</summary>

La foto aportada fue la referencia del fuselaje, las alas y la librea. Se generaron las vistas de referencia y una hélice independiente con estas indicaciones. Para formar los 72 cuadros se proyectaron las vistas registradas alrededor del eje longitudinal.

```text
Use case: stylized-concept. Production art asset: ONE precisely registered transparent sprite atlas for an original 2D side-scrolling flight game. Use the attached photograph ONLY as the model sheet for the AIRCRAFT identity, shape, livery and cockpit. Generate a new illustration, not a photo cutout.
Compose THREE separate complete sprites stacked vertically in ONE square atlas, with generous transparent horizontal gutters and margins. Same plane in every row, level, side-on, tail left and nose pointed exactly right, no yaw, no pitch, no perspective change, same nose-to-tail length and tail and nose x positions. An animator's turnaround sheet of one specific Argentine FMA IA-58 Pucará: slender light ivory/aluminium-gray fuselage, long two-seat inline stepped smoked-blue canopy ahead of the wing, tapered pointed nose, low straight wings with two wing-mounted turboprop nacelles and black small propeller spinners, single tall swept fin and high-set horizontal tail, small Argentine light-blue/white/light-blue fin flash, tiny Argentine roundels on wings, gear retracted. Original game pixel illustration: human-drawn, crisp restrained stepped edges, quiet gray-blue undersides, warm off-white highlight, charcoal outline only where needed, very clear silhouette when reduced to just 112px wide. Clean deliberate small clusters of color, no photorealism, no digital-painting haze, no fake lettering. Only black spinners on the engine nacelles, leave off the propeller blades and motion blur, the developer will overlay animated propellers. No nose propeller.
Row 1 upper third: steady cruise, essentially level side elevation, very slight view down over near wing, tail at left with canopy above the centreline. Row 2 middle third: banked 30 degrees TOWARD the observer, see UPPER face of wing and canopy, near wing extends below fuselage and far wing above, face of wing still somewhat narrow. Row 3 lower third: banked 30 degrees AWAY, see shadowed UNDERSIDE and near wing above midline and far wing below it, still with upright tail and canopy on top. All three drawings are side elevations of the same rigid airframe rotating around its own longitudinal tail-to-nose axis, nose and tail remain horizontal; preserve the slender fuselage and same tandem canopy, tail and nose shape in all frames. Avoid head-on, 3/4 front, or flat top view. No captions, no labels, no grid, no separating lines, no shadows on backdrop. Real transparent background. Entire silhouette of each row visible, no cropped tails or wingtips.
```

```text
Use case: stylized-concept. Create ONE transparent game sprite of a spinning assembly seen perfectly FACE ON: an aircraft three-bladed turboprop PROPELLER by itself, for a 2D illustration of the silver Argentine IA-58 Pucará. The hub is centred exactly at the geometrical middle of a square transparent canvas. Three matching long narrow tapered charcoal-gray blades spaced 120 degrees, one pointing straight up, the other two down and out. Small golden yellow paint band near the outer tip of each blade, a little bit of cool gray highlight on the leading edges. Compact dark charcoal round central hub. Quiet hand-pixelled style, crisp edges, simple flat shaded shapes, highly readable tiny. Symmetric propeller blade lengths. Show the whole silhouette with comfortable clear margins, no motion blur, no disc, no shadow, no background, no scenery, no plane, no engine or lettering. True transparency.
```

```text
Use case: stylized-concept. Create a new orthographic turnaround texture atlas for the SAME Argentine IA-58 Pucará drawn in the supplied two reference sprites. Preserve the beautiful original steel/off-white fuselage and blue-grey canopy, the slim tandem two-place canopy, the single tail fin with high tailplane, blue and white Argentine roundels, the TWO nacelles in the wings and black spinners. Production texture art for a 2D arcade game. Need EXACT straight-down and straight-up views of the same rigid airplane to animate a barrel roll. A WIDE LANDSCAPE transparent 2:1 canvas, TWO large whole airplanes SIDE BY SIDE separated by a clean transparent gap; both noses face RIGHT, exactly horizontal. Each aircraft nearly fills its own square, wings up/down symmetrically in the square, fuselage horizontal. Left half of sheet: true 90-degree DORSAL PLAN view, as if camera were directly over the center looking straight down. The canopy is painted on centerline toward nose and roundels on wings. Right half: true 90-degree VENTRAL PLAN view of the same aircraft (camera directly below, belly up toward camera), identical wingspan, shape and dimensions, same nose direction to the right. Gray belly and wing undersides with hints of retracted gear doors; no cockpit drawn on belly. In both panels: medium-width low-mounted tapered straight wings extending to top and bottom of canvas, located at mid-fuselage; shorter horizontal tailplane at far left; twin distinct wing nacelles extend forward of the leading edge with black pointed spinners at about 70% of fuselage length, behind the tandem canopy; gear up. Wingspan approximately equal to the length of fuselage. Keep pixel illustration style reference, sharp readable grayscale panels with a dark blue-grey thin edge. No propeller blades, no propeller discs, no lettering, no labels, no grid or captions, no cast shadows, leave margins around wingtips, NO oblique or 3/4 views. The side-profile inputs are for identity and artistic style only; we already have the side view, do not repeat it. True transparent background.
```

El atlas de infantería usa tres cuadros de 80 × 72 píxeles por bando. Las columnas alternan dos pasos de marcha y una pose de tiro con los pies en la misma línea. En la fila enemiga se distinguen la mochila, el casco de banda roja y el cambio de apoyo entre pasos. Esta fue la indicación para el atlas original.

```text
Use case: stylized-concept. Asset: original transparent pixel-art animation SPRITE SHEET for a 2D side-scrolling aviation arcade videogame 'Cielo Bravo'. Produce one contact sheet exactly 3 columns x 2 rows, each isolated character centered in its own equal square-ish cell, with broad empty alpha gutters. Exactly six poses. SINGLE FULL-BODY INFANTRYMAN per cell, no scenery, no ground or shadow. Orthographic side profile looking RIGHT in every frame. Upper row: same friendly character in all 3 poses. Round domed olive painted helmet with an especially clear light blue/white horizontal band, sage green/ochre uniform, turquoise/celeste shoulder patch, warm stylized face, combat boots, canvas pack, carrying a small simplified arcade rifle pointing right. Lower row: same opposing character in all 3 poses. Squared-off slate helmet with conspicuous coral red band and vertical stripe, dark blue-grey tunic and gloves, coral shoulder marker, dark boots; carries small simplified arcade rifle pointing right. No actual flags/lettering. Silhouettes designed to be easily told apart, believable body proportions with slightly larger head for a thumbnail; bold dark outline, deliberately stepped edges, clean hand-crafted pixel clusters. 90s hand-pixelled illustration, restrained palette, opaque color blocks, one coherent light from upper left. All six figures same scale and vertical foot registration. Column 1: broad walking stride with forward boot planted and back leg reaching back. Column 2: distinct passing stride, weight on almost vertical planted leg, rear knee bent and back boot raised closely behind. Column 3: stationary braced shooting pose, both boots on ground, leans forward slightly, hands at chest and barrel extended horizontally. Do not draw projectiles or muzzle flashes. Keep rifle inside cell. No grid lines, boxes, backgrounds, cast shadows, captions, groundline, action arrows, border or additional elements, true transparent alpha. Clear anatomy and fine but economical game art, usually viewed at ~32 pixels tall.
```

</details>
