# Cielo Bravo

![Cielo Bravo. Un Pucará sobrevuela los cerros de la Quebrada de Humahuaca, en Jujuy.](00%20-%20Arte/portada.png)

**Cielo Bravo** es un juego de acción aérea en 2D con paisajes argentinos dibujados en píxeles. Volás de izquierda a derecha al mando de aeronaves inspiradas en modelos reales de la Fuerza Aérea Argentina y de la Aviación de Ejército. La campaña propone un nivel por cada una de las 23 provincias y una misión final en las islas Malvinas.

El primer prototipo permite pilotear el Pucará sobre la Quebrada de Humahuaca, dispararle a un avión que viene de frente y soltar bombas sobre un tanque en movimiento. La campaña sigue en diseño. Tomamos de *Carpet Bombing* el gusto por el vuelo lateral y por tener que mirar el cielo y el suelo a la vez. El arte, los escenarios y las misiones se diseñan para Cielo Bravo.

## Una pasada sobre el Paraná

![Vista lateral de Santa Fe. Un helicóptero argentino se cruza con un avión rival mientras un tanque avanza por el terraplén.](00%20-%20Arte/vuelo-en-santa-fe.png)

En esta propuesta para **Santa Fe**, los sauces y una casa isleña sobre pilotes dan paso al río abierto. Desde la derecha entra un avión a tu altura. Debajo, un tanque viene de frente por el terraplén. Los dos llevan la bandera de Inglaterra, con la cruz roja de San Jorge sobre fondo blanco.

El encuentro cambia según lo que pilotes. Con el Pucará, la idea es que tengas que elegir entre ganar altura para enfrentar al avión o seguir bajo para bombardear el tanque en la misma pasada. Con el helicóptero, podés frenar sobre una isla para recoger a una tripulación mientras el avión rival se acerca.

## Del avión real al dibujo

| Aeronave propuesta | Qué conservar al dibujarla en pocos píxeles |
| --- | --- |
| **IA-58 Pucará · Fuerza Aérea Argentina** | Una hélice en cada ala y una cabina alargada con un asiento detrás del otro. Es el avión de la portada, diseñado y construido en Córdoba. [Referencia del Ministerio de Defensa](https://www.argentina.gob.ar/noticias/autoridades-del-ministerio-de-defensa-brindaron-un-homenaje-al-sistema-de-armas-pucara-y) |
| **Bell UH-1H · Aviación de Ejército** | El rotor de dos palas, la cabina de puertas anchas y los patines largos hacen reconocible su perfil en la escena del Paraná. [Fotografías del Ejército Argentino](https://www.argentina.gob.ar/node/489604) |

## De las provincias a Malvinas

Queremos que puedas reconocer un nivel antes de que aparezca su nombre. En **Jujuy**, los cerros de la quebrada dibujan franjas de color detrás del Pucará. Para **Buenos Aires**, una idea del boceto es aprovechar la silueta de la fragata Libertad. Sus tres mástiles podrían asomar al entrar al puerto de Mar del Plata. El orden de las provincias y la aeronave de cada nivel siguen abiertos.

![Llegada a las islas Malvinas. Una aeronave cruza un cielo de nubes bajas sobre el mar y las lomas de pasto.](00%20-%20Arte/llegada-a-malvinas.png)

Para la **misión final en Malvinas**, imaginamos unos segundos de vuelo sobre mar abierto antes de que asome la primera isla. La paleta pasa a azules fríos y pastos ocres. El sonido del viento y la aparición de la costa anuncian la llegada. La campaña cuenta una historia de ficción.

El proyecto se desarrolla en español, desde los nombres de archivos y carpetas hasta el código, los comentarios y los textos en pantalla.

## Abrir el proyecto en Unity

En Unity Hub, elegí **Proyectos → Añadir desde disco** y seleccioná la carpeta [02 - Codigo/CieloBravo](02%20-%20Codigo/CieloBravo). Es la que contiene `Assets`, `Packages` y `ProjectSettings`. El proyecto usa la plantilla **Universal 2D** y el editor **6000.6.12f1**. Al abrirlo por primera vez, Unity descarga los paquetes e importa los recursos.

Para probar el vuelo, abrí la escena [Inicio](02%20-%20Codigo/CieloBravo/Assets/Escenas/Inicio.unity), presioná **▶** y hacé clic en la vista **Juego** (*Game*). El Pucará arranca en crucero hacia la derecha. La cámara acompaña el vuelo por la quebrada y gana altura con el avión.

| Teclas | Qué pasa en el aire |
| --- | --- |
| **↑ / W** | Gira la nariz en sentido antihorario. Desde el rumbo inicial, empezás a trepar. |
| **↓ / S** | Gira la nariz en sentido horario. Desde el rumbo inicial, empezás a bajar. |
| **→ / D** y **← / A** | Acelerás o frenás en el rumbo que llevás. Al soltar, el motor vuelve al crucero. |
| **Espacio** | Mantené la barra apretada para disparar. Cada tiro sale en la dirección de la nariz y conserva esa trayectoria aunque sigas girando. |
| **B** | Tocá la tecla para soltar una bomba. Lleva la velocidad del avión al desprenderse y la gravedad curva su trayectoria. |

Para ver el alabeo, tocá **↑**, soltá y después tocá **↓**. Cambia la cara del ala que queda a la vista y las hélices acompañan a sus motores. Si mantenés **Espacio** durante la maniobra, la ráfaga dibuja el cambio de rumbo mientras el avión todavía lleva impulso en la dirección anterior.

Podés sostener el giro para completar un rizo de **360°**. Si soltás cuando la nariz apunta hacia la izquierda, el avión termina el alabeo y vuelve con la cabina arriba. En una trepada pronunciada pierde velocidad y termina bajando la nariz. En picada gana velocidad: empezá a levantarlo con margen. Si choca contra el camino, aparece un destello y volvés a entrar en vuelo.

![Detalle de una pasada en Inicio. Al ladearse el Pucará se ven primero el lomo y después la panza gris. Al regresar, recupera la cabina arriba.](00%20-%20Arte/alabeo-del-pucara.webp)

El avión y el tanque con la cruz roja de San Jorge siguen su camino aunque salgan de pantalla. Si uno te pasa, podés volver por la quebrada, alcanzarlo y disparar en el regreso. Al acertarle aparece un destello y después entra su reemplazo desde la derecha.

[Ver la primera pasada con disparos y bombas](00%20-%20Arte/primera-pasada.gif)
