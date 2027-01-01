# OpenMKGold en español · [v1.4.1](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.4.1)

**[Juego en línea](#cómo-jugar-en-línea-entre-dos-personas)** · [English](../README.md) · [Última versión](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Instalación](play.md) · [Controles](controls.md) · [Actualizaciones](updates.md)

> [!IMPORTANT]
> **Descarga OpenMKGold solo desde la sección «Assets» de las [versiones oficiales](https://github.com/CodaLilitari/OpenMKGold/releases).** Nunca desactives el antivirus ni ejecutes comandos o scripts que te envíen sin que los hayas pedido. Si un comentario es engañoso, usa su menú **…** para denunciarlo en GitHub.
>
> [¿Problemas con la instalación?](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) Cuéntanos qué ocurrió y en qué paso. Indica tu sistema operativo, la versión de OpenMKGold, el nombre del archivo descargado. Si el antivirus mostró una alerta, incluye el nombre de la detección. Copia solo la primera línea del error y borra los datos personales. Nunca subas la imagen del disco, los archivos del juego ni el registro completo.

Cada descarga ofrece dos versiones de **Mortal Kombat Gold**. El **port nativo en C** ejecuta directamente el código de OpenMKGold y solo lee los datos del disco. La otra versión, **Recomp**, se crea en tu equipo mediante la recompilación estática del programa de Dreamcast. Ambas permiten elegir entre las reglas originales y el modo Enhanced.

Para jugar necesitas tu propia imagen CHD o GDI de la edición estadounidense **US V1.006** (Rev 1, `T-9701N`). La versión nativa está lista para jugar sin instalar Python, un compilador ni una BIOS.

## Descarga e instalación

1. En **Assets** de la [última versión](https://github.com/CodaLilitari/OpenMKGold/releases/latest), elige `windows-x64.zip`, `linux-x64.tar.gz` o `macos-arm64.tar.gz` para Mac con Apple silicon. Las cuatro descargas son de 64 bits. Para los modos nativos basta el ZIP pequeño. Elige **Windows Full** si quieres compilar también los modos Recomp sin instalar otras herramientas.
2. Extrae todo el archivo en una carpeta nueva con permisos de escritura. Abre **OpenMKGold.exe** en Windows o **OpenMKGold** en Linux y macOS.
3. En **One-Time Disc Setup**, pulsa **Browse Disc Image** o arrastra tu `.chd` o `.gdi` a la ventana. Mantén juntas todas las pistas del GDI. **Verify Disc** comprueba el disco sin cambiar tus ajustes.
4. Elige la resolución y pulsa **Play Native Enhanced Port** para guardar la configuración y jugar con las mejoras. **Play Native Classic Port** conserva los menús y personajes originales. Ninguna de estas opciones necesita un compilador.
5. Deja la imagen en su ubicación. **OpenMKGold** inicia directamente el último modo elegido. Abre **OpenMKGold-Setup** para cambiarlo. Si hay un error, pulsa **Setup Log**.

**Paquetes HD opcionales.** Selecciona tu disco y pulsa **Build HD Packs → Build Art and Sound**. Reserva 350 MB. El programa comprueba tu disco y prepara 52 hojas de texturas a 4×, 113 a 2× y 812 grabaciones a 48 kHz. No necesitas conexión ni un compilador. Elige **Picture → HD Pack** y **HD Sound → Disc Pack** por separado. Pulsa **Play** para guardar. **Refined** mejora los vídeos durante la reproducción sin crear copias. [Guía ilustrada](hd-packs.md)

**Vídeos HD opcionales.** En **Build HD Packs → HD Cinematics**, elige **Portable** y **Preview Intro**. Mantén pulsada la barra espaciadora o el botón inferior del mando para ver el original. Si necesitas FFmpeg, **Get FFmpeg** solicita permiso para descargarlo. Reserva 2 GB para **Build All 46**. Para volver a los vídeos originales, selecciona **Playback → Disc**. Pulsa **Play** para guardar. [Guía de vídeos en inglés](cinematics.md)

![Pantalla de HD Cinematics con la receta Portable](screenshots/setup-movies.png)

En **OpenMKGold-Setup**, **Picture → Refined** suaviza los bordes del texto y los efectos. **HD Sound → On (48 kHz)** mejora el remuestreo de voces y efectos y reproduce la mezcla estéreo a 48 kHz. Ambas opciones funcionan en los cuatro modos sin descargas. Elige **Original** y **Off** para volver a los ajustes predeterminados. Pulsa un botón **Play** para guardar los cambios. Si tienes un [paquete de audio local](sound.md#local-sound-packs), elige **Local Pack** para usarlo o **Filter Only** para escuchar solo el filtro.

**Play Enhanced Recomp** incluye las mejoras. **Play Original Recomp** usa las reglas originales. La primera vez que eliges cada uno, se compila en tu equipo a partir de tu disco. En Windows, usa el paquete Full o instala GCC de MinGW-w64 para x64. En Linux y macOS necesitas Python 3.10 o posterior y un compilador de C. Las partidas normales se comparten entre los modos. Usa el mismo modo y versión para cargar un estado rápido.

![Configuración inicial del juego nativo](screenshots/setup-gui.png)

Si ves **Check Tools**, tienes una [versión anterior](https://github.com/CodaLilitari/OpenMKGold/blob/v1.1.8/docs/README.es.md) que aún compila el juego en tu equipo.

## ¿Qué cambia respecto al juego de Dreamcast?

[Compara Classic y Enhanced en seis pares de capturas](screenshots/comparison/README.md). A la izquierda verás Classic y a la derecha Enhanced. Las dos versiones usan el mismo disco y los mismos ajustes de vídeo.

Elige **Play Native Enhanced Port** o **Play Enhanced Recomp** para jugar en línea y ampliar la selección de personajes. Los 20 retratos originales siguen en su sitio. La quinta fila reúne a **Smoke, Goro, Noob Saibot, Sektor y Cyber Sub-Zero**. También puedes elegir a [Human Smoke](local-robots.md#human-smoke) y usar el aspecto de Meat en cualquier casilla. Desactiva la opción para volver al modo clásico, con el menú, la selección y las animaciones originales.

## Efectos del arcade

La versión arcade de Mortal Kombat 4 tenía efectos que Gold perdió al llegar a Dreamcast. Siete de ellos han vuelto: el destello de las explosiones, los órganos, el ganador que sale despedido, la sangre en la cámara, el rayo de Raiden, el vapor de The Prison y el brillo del clon de hielo de Sub-Zero. Casi todo seguía en el disco, sin usarse.

**Vienen activados** en ambos modos con mejoras. Para quitarlos, abre **Options → Arcade Effects**. [Más detalles, en inglés](arcade-effects.md)

> [!WARNING]
> Este video contiene luces intermitentes. El juego también, mientras los efectos están activados.

https://github.com/user-attachments/assets/9621a128-35a0-4ddc-ba06-ee6400353bcc

De arriba abajo: el arcade, Gold sin los efectos y Gold con ellos.

## ¿Qué novedades trae la v1.4.1?

**El techo de [Drowned Line](arenas.md#from-drowned-line-to-cinder-row) se rompe con un estruendo.** La música de la estación se apaga al conectar el gancho. Se oye el impacto contra el techo y luego los escombros caen sobre la azotea antes que el rival. La música de Cinder Row empieza a sonar mientras tu luchador salta por la trampilla. Funciona en ambos modos Enhanced con el sonido original o en HD. Solo necesitas tu disco de Gold.

**Para jugar en línea**, ambos necesitan la v1.4.1 y el mismo modo Enhanced. Pueden elegir ajustes de imagen y sonido distintos.

### También se incluyen las novedades de la v1.4.0

- **[Dos escenarios conectados](arenas.md#from-drowned-line-to-cinder-row).** En Versus o Practice, elige Drowned Line. Acércate a tu rival y pulsa Abajo + High Punch. Si el golpe conecta y tu rival sigue con vida, atravesará el techo y el combate continuará en Cinder Row.
- **[30 trajes nuevos](prototype-costumes.md#flip-counts).** Con tu disco de Gold basta. Mantén pulsado Start, toca Low Punch y suelta ambos botones. Repite una vez para elegir a Cyrax verde lima o a Kitana sin máscara. Confirma solo con Low Punch.
- **Aceite de los cíborgs.** Al activar Cyborg Oil, la mancha que queda en el suelo tras una caída también es negra. Los humanos siguen sangrando en rojo.

### Corrección de la v1.3.1

- **El modo 2 on 2 ya funciona** en **Play Native Enhanced Port** y **Play Native Classic Port**. Desde que existen estos modos (v1.2.0), el juego se detenía con un error en cuanto entraba el primer compañero. Los dos modos Recomp nunca tuvieron este problema.

### Novedades de la v1.3.0

- **[HD Cinematics](cinematics.md)** permite mejorar los 46 vídeos de tu disco a 960×720. Se conservan el formato 4:3, los 30 fotogramas por segundo y el sonido original. Puedes detener el proceso y reanudarlo con **Resume Build**.
- **Portable** usa el procesador y FFmpeg. **RTX Hybrid** requiere herramientas de NVIDIA y modelos que se instalan por separado. Ambos paquetes de Windows incluyen Python. En Linux y macOS necesitas Python 3.10 o posterior para crear los vídeos.
- **Recipe** elige cómo se crean los vídeos. Para usarlos en el juego, elige la misma opción en **Playback**, vuelve a la pantalla principal y pulsa **Play**. Los vídeos que falten se reproducirán desde el disco.
- Los cuatro modos comparten los mismos vídeos. [Compara el original y las dos mejoras](screenshots/comparison/README.md#hd-cinematics).
- **Al actualizar**, haz una copia de `game/saves`. Instala la nueva versión en otra carpeta. Las partidas de la VMU se conservan al usar el actualizador. Los estados rápidos requieren la versión y el modo originales.

[![Configuración con los dos paquetes HD activos](screenshots/setup-ready-v2.png)](hd-packs.md)

### Novedades de la v1.1.8

- El iniciador de Linux volvió a funcionar en Ubuntu 22.04 y versiones posteriores.

### Novedades de la v1.1.7

- **[Efectos del arcade](#efectos-del-arcade)** — Han vuelto siete y vienen activados. Para ver una explosión en un combate de dos jugadores, ambos pulsan **Block** cinco veces en la pantalla de versus (Kombat Kode `050-050`). Luego basta con ganar un asalto.
- **Cómo quitarlos** — Abre **Options → Arcade Effects** y usa las flechas izquierda y derecha. Hazlo si las luces intermitentes pueden afectarte a ti o a quien esté mirando.

### Novedades de la v1.1.6

- **En línea** ya están disponibles los 25 retratos, con la opción de elegir el traje morado de Smoke o a Human Smoke.
- **[Escenarios](arenas.md)** — Elige dónde luchar en los duelos locales y en línea o en **Practice**. El juego comprueba si ambos tienen **The Skull** antes de ofrecerlo en línea.
- **[Movimientos especiales](local-robots.md#special-moves)** — Ambas versiones de Smoke pueden volverse invisibles. Cyber Sub-Zero lanza una bomba congelante y comparte con Smoke cíborg un gancho con teletransporte. Los cuatro cíborgs comparten el agarre aéreo de Cyrax. Pulsa abajo, luego adelante + bloqueo y da un puñetazo bajo al alcanzar al rival en el aire.
- **[Animaciones](local-robots.md#chest-launchers)** — La coraza de Smoke se abre para disparar un arpón de tres puntas. Human Smoke lanza su arma con la mano. También se abren las corazas de Cyber Sub-Zero, Cyrax y Sektor, incluso durante la lluvia de bombas de Cyrax y el remate con la prensa de Sektor.

## Cómo jugar en línea entre dos personas

**Usen la misma versión y el mismo modo en ambos equipos**. Recomendamos **Play Native Enhanced Port**. Dejen **Rollback** en `8`. Elijan **Online** debajo de **Tournament**. Usen las flechas verticales para moverse y las horizontales para cambiar un valor. **Delete** (Supr) borra todo el campo. **Enter** confirma.

### Conexión directa

1. **El anfitrión (P1)** comparte su dirección por privado. En la misma red, usen la IPv4 local de P1. En Windows, la encontrarán con `ipconfig` bajo el adaptador activo. Por Internet, usen su IPv4 pública. Si el puerto UDP `7845` de P1 es inaccesible, prueben con un servidor compartido.
2. **P1** abre **Create Lobby** y elige **Direct** en **Connection**. Deja **Port** en `7845` e **Input Delay** en `2`. Ajusta **Rollback** a `8`, pulsa **Host Match** y espera.
3. **P2** abre **Direct Join** y elige **Direct** en **Connection**. En **Host**, borra el texto y escribe la dirección de P1 seguida de `:7845`. Por ejemplo, `192.168.1.23:7845`. Ajusta **Rollback** a `8` y pulsa **Join Match**.

| P1 crea la partida | P2 se une |
| --- | --- |
| ![Anfitrión con puerto 7845](screenshots/enhanced/host.png) | ![Ejemplo de dirección local](screenshots/enhanced/join.png) |

**Al conectarse, el juego se reinicia.** Si quieren cambiar la sangre, háganlo después de la conexión y antes de entrar en **Arcade**. Cuando ambos estén en el menú principal, P1 abre **Options → Blood** y usa las flechas izquierda y derecha para elegir **Cyborg Oil** (aceite, opción predeterminada), **Cyborg Red** (sangre roja) o **Blood Disabled** (sin sangre). La elección se aplica a ambos durante esa sesión.

P1 vuelve al menú principal y elige **Arcade → 1 on 1 Kombat** con `J` o el botón inferior del control. En [la selección de personajes](screenshots/enhanced/zones-select.png), **P2 pulsa Start** (`Enter`). Cuando aparezcan los dos cursores, cada uno elige su personaje.

### Buscar una sala o usar un servidor

- **Find Lobby**. Si están en la misma red, P2 abre la lista antes de que P1 pulse **Host Match**. Si aparece la sala, selecciónala y pulsa **Enter**. Si no aparece, usa **Direct Join**.
- **Relay**. Ambos escriben en **Server** la IPv4 del [servidor compartido](online.md#run-a-lobby-server) seguida de `:7847`. El valor inicial `127.0.0.1` apunta a la propia computadora. P1 abre **Create Lobby** y P2 abre **Direct Join**. Ambos cambian **Connection** a **Relay**, usan el mismo **Room Code** de cuatro dígitos (por ejemplo, `5632`) y fijan **Rollback** en `8`. P1 pulsa **Host Match** y luego P2 pulsa **Join Match**.
- **Lobby Chat**. Todos los visitantes del servidor pueden leer los mensajes. Evita compartir datos personales.

**Para ofrecer un servidor**, abre una terminal en la carpeta del paquete que contiene `tools`. Ejecuta `python -B tools/lobby_server.py --bind 0.0.0.0 --port 7847` (usa `python3` en Linux o macOS). Si Windows no reconoce `python`, sustituye ese comando por la ruta al `python.exe` incluido. Déjalo abierto. Ambos jugadores necesitan acceso al puerto UDP `7847` y deben escribir en **Server** la IPv4 real del servidor seguida de `:7847`.

## Elegir escenario

En **Arcade → 1 on 1 Kombat**, cuando aparezcan ambos cursores, cualquiera de los dos jugadores puede mantener **Start** y pulsar **Izquierda** o **Derecha**. Desde **Auto**, pulsa una vez a la izquierda para elegir **The Ladder**. A la derecha, una pulsación elige **Wind World**, dos activan la lluvia roja y tres la quitan. Suelta **Start** antes de confirmar tu personaje. En **Practice**, usa las flechas en **Kombat Zone** sin pulsar **Start**.

Para jugar en línea en [The Skull](arenas.md#import-the-skull-from-mk4-pc), cada jugador debe importar el escenario desde su propia copia de MK4 para PC y reiniciar el juego. Si aparece **Skull Ready**, mantén **Start** y pulsa dos veces a la izquierda desde **Auto**. Con **Skull Off**, los demás escenarios siguen disponibles.

## Cómo elegir a Human Smoke y a Meat

Para elegir a **Human Smoke**, selecciona **Hidden**, suelta el botón y pulsa Arriba, Derecha, Derecha. Sobre Smoke, pulsa **Block + Run** a la vez (`Q + E`).

En los dos modos con mejoras, puedes elegir a **Meat** en cualquiera de los 25 retratos, en línea o sin conexión, sin ganar 20 combates en **Group**.

1. Coloca el cursor sobre el retrato del luchador que quieras usar.
2. Mantén pulsado **Start** y toca **Low Punch** (`Enter` + `J` en el teclado o **Start/Menu** + el botón inferior del control). Suelta ambos y espera a que el retrato termine de girar.
3. Repite hasta ver **Meat** y confirma con **Low Punch**. Los tonos de Smoke son gris carbón, morado oscuro, plata y violeta. Si los dos eligen el mismo tono, el segundo jugador recibe la variante correspondiente.

**Desde la v1.2.0**, los dos jugadores pueden girar el mismo retrato a la vez y elegir cualquiera de los [57 trajes originales](costumes.md#retail-fighters). Smoke pasa de gris oscuro a morado oscuro, plateado, violeta y, al cuarto giro, Meat. Si ambos eligen el mismo color, el jugador 2 recibe el otro tono de gris o de morado. Si eligen colores distintos, cada uno conserva el suyo. Para jugar en línea, usen la misma versión y el mismo modo Enhanced en ambos equipos.

Los dos modos mejorados incluyen [30 trajes inspirados en los prototipos](prototype-costumes.md#flip-counts). Solo necesitas tu disco de Gold. Gira el retrato dos veces para elegir a Cyrax verde lima o a Kitana al estilo de MK4 y confirma con **Low Punch**. El tercer giro muestra a Meat en ambos casos.

El retrato de selección, la torre arcade y la [pantalla de enfrentamiento](prototype-costumes.md#how-the-portraits-work) muestran el traje elegido. Si solo cambia el color, se conserva la pose original de Gold. [Ver a Quan Chi en rojo](screenshots/enhanced/retail-quan.png).

Gira una vez el retrato de Cyber Sub-Zero para elegir azul hielo. Para jugar con Human Smoke con guantes y perneras plateados, sigue la ruta de **Hidden** y gira el retrato de Smoke una vez antes de pulsar **Block + Run**.

Conservas los movimientos del luchador elegido y su nombre en pantalla durante el combate. En el modo clásico, Meat se desbloquea como siempre en **Group**.

Si la sangre está activada, la de Meat siempre es roja, incluso con **Cyborg Oil**.

## Controles, partidas guardadas y actualizaciones

Muévete con las flechas o `WASD`. Confirma con `J` o la barra espaciadora y vuelve con `K`. La tarjeta de memoria virtual está en `game/saves/A1.bin`. Antes de repetir la instalación, respalda `game/options.txt` y los tres archivos de controles, porque se reemplazan.

Abre **OpenMKGold-Setup** y pulsa **Check for Updates** para buscar una actualización. **Updates** viene desactivado. Si lo activas, el juego comprueba si hay una versión nueva al iniciarse, como máximo una vez al día. **Later** aplaza la actualización. **Install and play** instala la nueva versión en una carpeta aparte y copia tus opciones, controles y tarjetas VMU. A partir de entonces abre el juego desde la nueva carpeta.

Los dos paquetes de Windows incluyen Python para el actualizador. En Linux y macOS, las comprobaciones opcionales requieren Python 3.10 o posterior. Antes de actualizar, guarda una copia de `game/saves`. Usa los estados rápidos solo con la versión que los creó. [Guía de actualizaciones](updates.md).
