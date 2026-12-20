# OpenMKGold en español

**[Juego en línea](#cómo-jugar-en-línea-entre-dos-personas)** · [English](../README.md) · [Última versión](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Instalación](play.md) · [Controles](controls.md) · [Actualizaciones](updates.md)

Para jugar **Mortal Kombat Gold** necesitas tu propia imagen CHD o GDI del disco de Dreamcast **US V1.006** (Redump Rev 1, `T-9701N`). No necesitas la BIOS de Dreamcast.

## Descarga e instalación

Instala **Python 3.10 o posterior** y comprueba que tu equipo sea compatible con **OpenGL 3.3**. Estos paquetes incluyen el iniciador gráfico, SDL3 y Katana.

| Descarga de v1.1.2 | Requisitos adicionales |
| --- | --- |
| [Windows x64](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.2/openmkgold-v1.1.2-windows-x64.zip) | GCC de MinGW-w64 de 64 bits, con `python` y `gcc` en `PATH` |
| [Linux x64](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.2/openmkgold-v1.1.2-linux-x64.tar.gz) | `python3` y GCC o Clang disponible como `cc` |
| [Mac con Apple silicon](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.2/openmkgold-v1.1.2-macos-arm64.tar.gz) | `python3` y Clang de Xcode Command Line Tools |

1. Extrae todo el paquete en una carpeta nueva donde puedas guardar archivos, fuera de cualquier repositorio de Git. Deja la carpeta `sdl3` junto al iniciador.
2. Abre `OpenMKGold.exe` en Windows o ejecuta `./OpenMKGold` en Linux o macOS.
3. Usa **Browse Disc Image (.CHD / .GDI)**, a la izquierda. Si usas GDI, conserva todas las pistas en su ubicación original.
4. Ajusta la resolución y deja activada la opción **Online & Extra Fighters** para acceder al menú en línea y a los luchadores adicionales.
5. Pulsa **Extract Assets & Complete One-Time Setup**. Espera unos minutos mientras el iniciador verifica el archivo de arranque y compila el juego. En adelante, abre el mismo iniciador y conserva la imagen en su lugar.

[![Configuración inicial con el botón para elegir la imagen a la izquierda](screenshots/setup-gui.png)](play.md#one-time-setup)

## Cómo jugar en línea entre dos personas

**Ambos deben usar la v1.1.2.** Dejen **Rollback** en `8`. Esta versión corrige el fallo que podía cerrar el juego al llegar al menú. Para actualizar, usen el lanzador o descompriman el paquete en una carpeta nueva. Conserven los estados rápidos con su versión original.

Ambos deben usar la misma versión. Elijan **Online** debajo de **Tournament**. Usen las flechas verticales para moverse y las horizontales para cambiar un valor. **Delete** (Supr) borra todo el campo. **Enter** confirma.

### Conexión directa

1. **El anfitrión (P1)** comparte su dirección por privado. En la misma red, usen la IPv4 local de P1. En Windows, la encontrarán con `ipconfig` bajo el adaptador activo. Por Internet, usen su IPv4 pública. Si el puerto UDP `7845` de P1 es inaccesible, prueben con un servidor compartido.
2. **P1** abre **Create Lobby** y elige **Direct** en **Connection**. Deja **Port** en `7845` e **Input Delay** en `2`. Ajusta **Rollback** a `8`, pulsa **Host Match** y espera.
3. **P2** abre **Direct Join** y elige **Direct** en **Connection**. En **Host**, borra el texto y escribe la dirección de P1 seguida de `:7845`. Por ejemplo, `192.168.1.23:7845`. Ajusta **Rollback** a `8` y pulsa **Join Match**.

| P1 crea la partida | P2 se une |
| --- | --- |
| ![Anfitrión con puerto 7845](screenshots/enhanced/host.png) | ![Ejemplo de dirección local](screenshots/enhanced/join.png) |

**Al conectarse**, el juego se reinicia. P1 elige **Arcade → 1 on 1 Kombat** con `J` o el botón inferior del control. En [la selección de personajes](screenshots/enhanced/online-select.png), **P2 pulsa Start** (`Enter`). Cuando aparezcan los dos cursores, cada uno elige su personaje.

### Buscar una sala o usar un servidor

- **Find Lobby**. Si están en la misma red, P2 abre la lista antes de que P1 pulse **Host Match**. Si aparece la sala, selecciónala y pulsa **Enter**. Si no aparece, usa **Direct Join**.
- **Relay**. Ambos escriben en **Server** la IPv4 del [servidor compartido](online.md#run-a-lobby-server) seguida de `:7847`. El valor inicial `127.0.0.1` apunta a la propia computadora. P1 abre **Create Lobby** y P2 abre **Direct Join**. Ambos cambian **Connection** a **Relay**, usan el mismo **Room Code** de cuatro dígitos (por ejemplo, `5632`) y fijan **Rollback** en `8`. P1 pulsa **Host Match** y luego P2 pulsa **Join Match**.
- **Lobby Chat**. Todos los visitantes del servidor pueden leer los mensajes. Evita compartir datos personales.

**Para ofrecer un servidor**, abre una terminal en la carpeta del paquete que contiene `tools`. Ejecuta `python -B tools/lobby_server.py --bind 0.0.0.0 --port 7847` (usa `python3` en Linux o macOS). Déjalo abierto. Ambos jugadores necesitan acceso al puerto UDP `7847` y deben escribir en **Server** la IPv4 real del servidor seguida de `:7847`.

## Controles, partidas guardadas y actualizaciones

Muévete con las flechas o `WASD`. Confirma con `J` o la barra espaciadora y vuelve con `K`. La tarjeta de memoria virtual está en `game/saves/A1.bin`. Antes de repetir la instalación, respalda `game/options.txt` y los tres archivos de controles, porque se reemplazan.

**Auto Update Checks** viene desactivado. Para buscar una actualización, ejecuta `.\OpenMKGold.exe --check-updates` en PowerShell o `./OpenMKGold --check-updates` en Linux o macOS. **Install and play** crea otra instalación junto a la anterior y copia tus controles, opciones y partidas de la VMU. En adelante, usa el iniciador de la carpeta nueva.
