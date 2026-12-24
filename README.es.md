<p align="center"><img src="docs/lineup.png" alt="El mapache trabajando en una laptop, acampando, pescando, bailando, durmiendo, flotando con un paraguas y escondido en una caja" width="100%"></p>

# Tomcoonery

Un mapache se muda a tu escritorio. Camina por encima de tus ventanas, se echa siestas en ellas, se sube cuando las arrastras y se cae cuando minimizas la ventana en la que está parado. También se lleva cosas. Las guarda en su madriguera.

[English](README.md)

**[Descargar para Windows o Mac](https://github.com/dani-uiu/tomcoonery/releases/latest)** · una descarga pequeña, sin instalador. Windows 10 y 11, macOS 11 o más reciente.

## Lo que hace

- Camina, trepa y sube a otras ventanas colgado de un globo. Si mueves la ventana donde está, se va de paseo en ella. Si la mueves muy rápido, sale volando.
- Duerme, se estira, estornuda, barre, trabaja en una laptop diminuta, acampa con bombones y pesca desde la orilla de una ventana.
- Toca en la parte de arriba de una ventana para ver si hay alguien. A veces le contestan.
- Persigue su propia cola y luego necesita un momento.
- Trae cosas que encontró y te las enseña antes de guardarlas. A veces es un calcetín. A veces es un sombrero, y se va directo a su clóset.
- Está pendiente de tu cursor. Si lo dejas quieto cerca de él un rato, de pronto encuentra algo que barrer. Si lo dejas a su alcance, a lo mejor se le avienta. Si le haces boop demasiadas veces, intenta robártelo.
- Teje, lee, pinta, toca la guitarra y en las noches mira las estrellas con un telescopio.
- Algunas cosas pasan muy de vez en cuando. No vamos a decir cuáles.

Se hace a un lado cuando un juego, un video o una presentación ocupa toda la pantalla.

## Invierno

Del 20 de diciembre al 20 de marzo, de vez en cuando nieva en tu escritorio. La nieve se junta encima de tus ventanas y de la barra de tareas, y se derrite después de un rato. Él atrapa copos, hace muñecos de nieve que se quedan ahí hasta que se derrite la nieve, patina, se avienta en trineo por una ventana, toma chocolate caliente tapado con una cobija y de vez en cuando le avienta una bola de nieve a tu cursor. También encuentra gorros de invierno y cosas que solo aparecen en invierno.

Si prefieres no tener nieve en la pantalla, apaga **Temporadas** en la madriguera. Él sigue paseándose como siempre.

## Cómo jugar con él

| | |
|---|---|
| **Clic** | Boop. |
| **Arrastrar** | Lo levantas del pescuezo. Suéltalo a medio columpio para lanzarlo. |
| **Sobar** | Pasa el cursor de un lado a otro encima de él para acariciarlo. |
| **Clic derecho** | Su menú: visitar la madriguera, aventarle un antojito, jugar con él, mandarlo a casa, sonido. |
| **Ícono de la bandeja** (barra de menús en Mac) | Abre la madriguera. |

Sobre los antojitos: las fresas y las donas no dan problema. Los mapaches lavan su comida antes de comérsela. El algodón de azúcar es casi puro aire con azúcar. Ya aprenderá.

Tres juegos, en **Jugar con él**:

- **Estambre con hilo:** un estambre cuelga de tu cursor y él va tras él. Si lo dejas bajito, salta para atraparlo. Elígelo otra vez para guardar el estambre.
- **¿En qué caja está?:** se esconde en una de tres cajas y se revuelven. Haz clic en la que creas. Si tardas mucho, su cola te da una pista. Al terminar, haz clic en él para jugar otra vez, un poco más rápido cada vez que ganas.
- **Hoyitos:** cava cuatro hoyos y se asoma por uno a la vez. Haz clic en él antes de que se esconda. A veces sale un calcetín en su lugar: a ese no le des. Con cinco estrellas sale a festejar.

## La madriguera

<p align="center"><img src="docs/burrow.png" alt="Corte de la madriguera: un clóset de sombreros, una sala con el mapache, un escondite de cosas encontradas y los ajustes" width="100%"></p>

Su casa, y donde cambias las cosas. Haz clic en cualquier cosa para probársela.

- **Clóset**: 19 sombreros y 8 cosas para el cuello. Empiezas con unos cuantos; el resto los encuentra él cuando sale a hurgar.
- **Sala**: también trae muebles a casa. Haz clic en una pared, una repisa, una esquina, el piso o el techo para cambiar lo que hay ahí.
- **Escondite**: 28 cosas que puede encontrar en tu escritorio, y cuántas veces encontró cada una.
- **Pelaje y estambre**: 8 pelajes y 8 colores para la bufanda, la pañoleta y compañía.
- **Ajustes**: tamaño, sonido, cuánta travesura hace, si sale solo cuando prendes la computadora, temporadas, e inglés o español.
- Haz clic en el letrero de arriba a la izquierda para cambiarle el nombre.

## Abrirlo la primera vez

**Windows**: la descarga no tiene firma digital, así que la primera vez SmartScreen puede advertirte. Elige **Más información** y luego **Ejecutar de todas formas**.

**Mac**: la app tampoco está firmada por Apple, así que la primera vez lleva unos pasos extra.

1. Descomprímela y arrastra **Tomcoonery** a tu carpeta de Aplicaciones.
2. Ábrela. macOS dice que no puede revisarla. Elige **OK**.
3. Abre **Ajustes del Sistema > Privacidad y seguridad**, baja hasta el final y elige **Abrir de todos modos** junto a Tomcoonery.
4. Confirma con tu contraseña. De ahí en adelante abre como cualquier otra app.

## Notas

- Su memoria vive en `%APPDATA%\Tomcoonery\raccoon.ini` en Windows y en `~/Library/Application Support/Tomcoonery/raccoon.ini` en Mac.
- Para quitarlo: apaga **Al encender** en la madriguera, dile **Adiós** desde su menú y borra la app y esa carpeta.
- Es ligero: no lo vas a notar en el Administrador de tareas ni en el Monitor de Actividad.

## Compilar

C simple, sin librerías. El pixel art, la tipografía y todos los sonidos los genera el propio programa, así que no hay archivos de recursos.

En Windows necesitas gcc de [MinGW-w64](https://winlibs.com) en tu PATH:

```
build.bat
```

Eso genera `Tomcoonery.exe`. En Mac necesitas las herramientas de línea de comandos de Xcode (`xcode-select --install`):

```
./build-mac.sh
```

Eso genera `build/Tomcoonery.app` y un zip.

## Licencia

Código disponible, no código abierto: puedes leerlo, compilarlo y modificarlo para ti, pero no compartir ni vender copias. Los videos y streams son bienvenidos. Los términos completos están en [LICENSE](LICENSE) (en inglés). Las versiones hasta la 1.1.1 se publicaron con licencia MIT y la conservan.
