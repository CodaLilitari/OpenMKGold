# OpenMKGold en español

**[Juego en línea](#cómo-jugar-en-línea-entre-dos-personas)** · [English](../README.md) · [Última versión](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Instalación](play.md) · [Controles](controls.md) · [Actualizaciones](updates.md)

> [!IMPORTANT]
> **Descarga OpenMKGold solo desde la sección «Assets» de las [versiones oficiales](https://github.com/CodaLilitari/OpenMKGold/releases).** Nunca desactives el antivirus ni ejecutes comandos o scripts que te envíen sin que los hayas pedido. Si un comentario es engañoso, usa su menú **…** para denunciarlo en GitHub.
>
> [¿Problemas con la instalación?](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) Cuéntanos qué ocurrió y en qué paso. Indica tu sistema operativo, la versión de OpenMKGold, el nombre del archivo descargado y, si las conoces, las versiones de Python y del compilador. Si el antivirus mostró una alerta, incluye el nombre de la detección. Copia solo la primera línea del error y borra los datos personales. Nunca subas la imagen del disco, los archivos del juego ni el registro completo.

Para jugar **Mortal Kombat Gold** necesitas tu propia imagen CHD o GDI del disco de Dreamcast **US V1.006** (Redump Rev 1, `T-9701N`). No necesitas la BIOS de Dreamcast.

## Descarga e instalación

**¿Es tu primera instalación en Windows? Elige el ZIP completo.** Incluye Python y Clang de LLVM-MinGW. No necesitas instalar Python ni un compilador por separado. El ZIP pequeño también incluye Python y está pensado para quienes ya tienen GCC de MinGW-w64 de 64 bits.

Todos los paquetes incluyen el iniciador gráfico, SDL3 y Katana y requieren **OpenGL 3.3**. En Linux y macOS, instala **Python 3.10 o posterior**.

| Descarga de v1.1.5 | Requisitos adicionales |
| --- | --- |
| **[Windows x64 · ZIP completo (recomendado)](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.5/openmkgold-v1.1.5-windows-x64-full.zip)** | Python y Clang incluidos |
| [Windows x64 · ZIP pequeño](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.5/openmkgold-v1.1.5-windows-x64.zip) | GCC de MinGW-w64 de 64 bits, con `gcc` en `PATH` |
| [Linux x64](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.5/openmkgold-v1.1.5-linux-x64.tar.gz) | `python3` y GCC o Clang disponible como `cc` |
| [Mac con Apple silicon](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.5/openmkgold-v1.1.5-macos-arm64.tar.gz) | `python3` y Clang de Xcode Command Line Tools |

1. Extrae todo el paquete en una carpeta nueva donde puedas guardar archivos, fuera de cualquier repositorio de Git. Deja las carpetas incluidas junto al iniciador, entre ellas `sdl3` y, en Windows, `python`.
2. Abre `OpenMKGold.exe` en Windows o ejecuta `./OpenMKGold` en Linux o macOS. El iniciador busca Python automáticamente. En Windows utiliza primero la copia incluida. Si no está disponible, prueba `py -3` y las instalaciones registradas. Si hace falta, usa **Browse for Python** para elegir `python.exe`. Los accesos directos `.lnk` no sirven.
3. **Check Tools** comprueba Python y el compilador sin necesidad del disco. Luego pulsa **Browse Disc Image** y elige el archivo `.chd` o `.gdi`. Si usas GDI, conserva todas las pistas en su ubicación original.
4. Ajusta la resolución y deja activada la opción **Online & Extra Fighters** para acceder al menú en línea y a los luchadores adicionales.
5. Pulsa **Extract Assets & Complete One-Time Setup**. Espera unos minutos mientras el iniciador verifica el archivo de arranque y compila el juego. En adelante, abre el mismo iniciador y conserva la imagen en su lugar.

Si algo falla, **Open Setup Log** abre el registro local `game/setup.log`. Comparte solo la primera línea de error tras borrar los datos personales.

[![Configuración inicial de OpenMKGold](screenshots/setup-gui.png)](play.md#one-time-setup)

## Cómo jugar en línea entre dos personas

**Usen la v1.1.5 en ambos equipos** y dejen **Rollback** en `8`. Elijan **Online** debajo de **Tournament**. Usen las flechas verticales para moverse y las horizontales para cambiar un valor. **Delete** (Supr) borra todo el campo. **Enter** confirma.

### Conexión directa

1. **El anfitrión (P1)** comparte su dirección por privado. En la misma red, usen la IPv4 local de P1. En Windows, la encontrarán con `ipconfig` bajo el adaptador activo. Por Internet, usen su IPv4 pública. Si el puerto UDP `7845` de P1 es inaccesible, prueben con un servidor compartido.
2. **P1** abre **Create Lobby** y elige **Direct** en **Connection**. Deja **Port** en `7845` e **Input Delay** en `2`. Ajusta **Rollback** a `8`, pulsa **Host Match** y espera.
3. **P2** abre **Direct Join** y elige **Direct** en **Connection**. En **Host**, borra el texto y escribe la dirección de P1 seguida de `:7845`. Por ejemplo, `192.168.1.23:7845`. Ajusta **Rollback** a `8` y pulsa **Join Match**.

| P1 crea la partida | P2 se une |
| --- | --- |
| ![Anfitrión con puerto 7845](screenshots/enhanced/host.png) | ![Ejemplo de dirección local](screenshots/enhanced/join.png) |

**Al conectarse, el juego se reinicia.** Si quieren cambiar la sangre, háganlo después de la conexión y antes de entrar en **Arcade**. Cuando ambos estén en el menú principal, P1 abre **Options → Blood** y usa las flechas izquierda y derecha para elegir **Cyborg Oil** (aceite, opción predeterminada), **Cyborg Red** (sangre roja) o **Blood Disabled** (sin sangre). La elección se aplica a ambos durante esa sesión.

P1 vuelve al menú principal y elige **Arcade → 1 on 1 Kombat** con `J` o el botón inferior del control. En [la selección de personajes](screenshots/enhanced/online-select.png), **P2 pulsa Start** (`Enter`). Cuando aparezcan los dos cursores, cada uno elige su personaje.

### Buscar una sala o usar un servidor

- **Find Lobby**. Si están en la misma red, P2 abre la lista antes de que P1 pulse **Host Match**. Si aparece la sala, selecciónala y pulsa **Enter**. Si no aparece, usa **Direct Join**.
- **Relay**. Ambos escriben en **Server** la IPv4 del [servidor compartido](online.md#run-a-lobby-server) seguida de `:7847`. El valor inicial `127.0.0.1` apunta a la propia computadora. P1 abre **Create Lobby** y P2 abre **Direct Join**. Ambos cambian **Connection** a **Relay**, usan el mismo **Room Code** de cuatro dígitos (por ejemplo, `5632`) y fijan **Rollback** en `8`. P1 pulsa **Host Match** y luego P2 pulsa **Join Match**.
- **Lobby Chat**. Todos los visitantes del servidor pueden leer los mensajes. Evita compartir datos personales.

**Para ofrecer un servidor**, abre una terminal en la carpeta del paquete que contiene `tools`. Ejecuta `python -B tools/lobby_server.py --bind 0.0.0.0 --port 7847` (usa `python3` en Linux o macOS). Si Windows no reconoce `python`, sustituye ese comando por la ruta al `python.exe` incluido. Déjalo abierto. Ambos jugadores necesitan acceso al puerto UDP `7847` y deben escribir en **Server** la IPv4 real del servidor seguida de `:7847`.

## Cómo elegir a Meat en línea y sin conexión

Con **Online & Extra Fighters** activado, puedes usar el aspecto de **Meat** en cualquier casilla de luchador disponible, sin ganar 20 combates en **Group**. En línea, el atajo funciona con los 23 luchadores. Los robots adicionales solo están disponibles sin conexión.

1. Coloca el cursor sobre el retrato del luchador que quieras usar.
2. Mantén pulsado **Start** y toca **Low Punch** (`Enter` + `J` en el teclado o **Start/Menu** + el botón inferior del control). Suelta ambos y espera a que el retrato termine de girar.
3. Repite hasta que aparezca **Meat**, después de los trajes habituales. Confirma con **Low Punch**. Si giras el retrato una vez más, volverás al traje inicial.

Conservas los movimientos del luchador elegido y su nombre en pantalla durante el combate. En el modo clásico, Meat se desbloquea como siempre en **Group**.

Si la sangre está activada, la de Meat siempre es roja, incluso con **Cyborg Oil**.

## Controles, partidas guardadas y actualizaciones

Muévete con las flechas o `WASD`. Confirma con `J` o la barra espaciadora y vuelve con `K`. La tarjeta de memoria virtual está en `game/saves/A1.bin`. Antes de repetir la instalación, respalda `game/options.txt` y los tres archivos de controles, porque se reemplazan.

**¿Quieres pasar de la v1.1.3 al ZIP completo de Windows?** El actualizador de la v1.1.3 descarga el ZIP pequeño. Guarda la partida desde el juego y ciérralo. Descarga el ZIP completo, extráelo en una carpeta nueva y completa la instalación. Con el juego cerrado, copia las partidas de la VMU de `game/saves/` a la misma carpeta de la nueva instalación. Conserva la copia anterior y sus estados rápidos.

A partir de la v1.1.4, el actualizador conserva la variante instalada. **Auto Update Checks** viene desactivado. Para buscar [actualizaciones](updates.md), ejecuta `.\OpenMKGold.exe --check-updates` en PowerShell o `./OpenMKGold --check-updates` en Linux o macOS. **Install and play** crea otra instalación junto a la anterior y copia tus controles, opciones y partidas de la VMU.
