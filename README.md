# Auralis Studio

**Estudio nativo de instrumentos virtuales para teclados USB MIDI**  
Versión inicial: `0.1.0` · Windows 10/11 x64 · C++20 · JUCE 8

Auralis Studio es una aplicación de escritorio nativa pensada para usar un teclado USB MIDI, como el MK-908, como controlador de instrumentos virtuales. JUCE administra los dispositivos de audio y MIDI. Cuando FluidSynth está disponible en la compilación, la aplicación carga bibliotecas de usuario SF2/SF3 y reproduce sus muestras.

> **Estado real de esta entrega:** se entrega una base funcional de producto (MVP), no el estudio profesional completo descrito en el prompt maestro. El proyecto contiene código fuente y configuración CMake, pero no se pudo compilar ni ejecutar en este entorno porque no se pudo descargar JUCE desde GitHub. Por ello no se incluye un ejecutable ni un instalador y todavía es necesario validar el proyecto en Windows. No se incluyen muestras Yamaha ni se afirma que el sonido alcance la calidad de un Yamaha DGX-670. El resultado depende de la biblioteca de instrumentos utilizada.

## Funciones implementadas en el código

- Aplicación de escritorio nativa JUCE; no utiliza Electron, navegador, Unity ni un motor 3D.
- Proyecto C++20 y CMake, con JUCE fijado en `8.0.18-security`.
- Renderizado de JUCE 8 en Windows: Direct2D como opción predeterminada y selector para cambiar al renderizador por software.
- Salida de audio mediante `AudioDeviceManager`; permite seleccionar dispositivo, frecuencia y búfer desde Configuración.
- Enumeración y selección de entradas MIDI USB.
- Recepción de Note On/Off, velocidad, sustain/CC, Program Change y Pitch Bend.
- Teclado virtual de 61 notas, reproducible con el ratón e indicador de las notas entrantes del controlador MIDI.
- Catálogo de archivos SF2/SF3 y carga manual mediante FluidSynth, cuando FluidSynth está instalado al compilar.
- Selección de una lista inicial de programas General MIDI.
- Volumen maestro; reverb y chorus de FluidSynth al usar el motor de muestras.
- Índice persistente de SoundFonts en la carpeta de datos del usuario. Los bancos no se copian ni se distribuyen con el programa.
- Interfaz oscura en grafito, carbón y dorado champán.
- Carga de SoundFont en un hilo de trabajo, fuera del hilo gráfico.

## Lo que todavía no está implementado

| Función del prompt maestro | Estado de esta entrega |
|---|---|
| Motor FluidSynth SF2/SF3 | Integración opcional en CMake; requiere instalar FluidSynth y aportar un banco propio |
| Motor SFZ / sfizz | Pendiente |
| Alojamiento de plugins VST3 | Pendiente |
| Modos Layer / Split / Multi | Pendiente |
| Editor completo de instrumentos, EQ y dinámica | Pendiente; por ahora volumen, reverb y chorus |
| Presets editables persistentes | Pendiente; existe una lista inicial de programas GM |
| Grabación y reproducción de audio/MIDI | Pendiente |
| Diagnóstico detallado de CPU, RAM y latencia | Pendiente |
| Escaneo aislado de plugins y recuperación ante fallos | Pendiente |
| Instalador de Windows | Pendiente |
| Pruebas de rendimiento y validación con MK-908 | Pendiente |

Sin FluidSynth la aplicación utiliza un oscilador interno básico exclusivamente para comprobar la ruta MIDI/audio. Ese oscilador **no es un piano realista** ni sustituye a un banco de muestras.

## Requisitos para compilar en Windows

- Windows 10 o Windows 11 de 64 bits.
- Visual Studio 2022 con la carga **Desarrollo para el escritorio con C++**.
- CMake 3.22 o superior.
- Git.
- Conexión a Internet en la primera configuración, para que CMake descargue JUCE, salvo que se indique una copia local.
- Opcional: vcpkg para integrar FluidSynth.

JUCE se descarga automáticamente desde el tag `8.0.18-security`. JUCE 8 requiere Windows 10 o posterior. Revisa las condiciones de licencia de JUCE antes de distribuir el programa o comercializar una versión cerrada.

### Preparar FluidSynth (recomendado)

Instala vcpkg y ejecuta:

```powershell
vcpkg install fluidsynth:x64-windows
```

Si FluidSynth no se detecta, Auralis puede compilarse con el sintetizador interno de prueba, pero no podrá cargar SF2/SF3.

## Compilación en Windows (PowerShell)

Abre **x64 Native Tools Command Prompt for VS 2022** o PowerShell con las herramientas C++ de Visual Studio disponibles.

```powershell
cd ruta\a\AuralisStudio
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Con vcpkg, configura el toolchain:

```powershell
cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="C:\vcpkg\scripts\buildsystems\vcpkg.cmake" `
  -DAURALIS_ENABLE_FLUIDSYNTH=ON
cmake --build build --config Release --parallel
```

También puedes ejecutar `scripts\build_windows.ps1` desde PowerShell.

El ejecutable suele quedar en:

```text
build\AuralisStudio_artefacts\Release\Auralis Studio.exe
```

La ruta exacta depende del generador de CMake.

Para usar una copia local de JUCE:

```powershell
cmake -S . -B build -A x64 -DJUCE_PATH="C:\SDKs\JUCE" -DAURALIS_FETCH_JUCE=OFF
cmake --build build --config Release --parallel
```

La opción `AURALIS_ENABLE_ASIO` está desactivada de forma predeterminada. Antes de activarla, revisa las condiciones GPLv3 aplicables a las fuentes ASIO distribuidas con JUCE. Si las aceptas:

```powershell
cmake -S . -B build -A x64 -DAURALIS_ENABLE_ASIO=ON
```

## Primer uso

1. Conecta el MK-908 al PC por USB y enciéndelo.
2. Conecta auriculares o altavoces a la salida de audio del PC o interfaz.
3. Inicia Auralis Studio.
4. Entra en **Settings** y selecciona el dispositivo MIDI correspondiente al MK-908.
5. Selecciona la salida de audio. Comienza probando 48 kHz y un búfer de 128 o 256 muestras; si hay cortes, prueba 512.
6. En **Sound Library**, pulsa **Add SoundFont** y selecciona un archivo SF2/SF3 cuya licencia te permita utilizarlo.
7. Pulsa **Load selected**. La carga se realiza en segundo plano y puede interrumpir brevemente el audio al sustituir el sintetizador.
8. Regresa a **Overview**, selecciona un programa y toca el teclado. También puedes probar con las teclas virtuales.

La aplicación guarda el índice de bancos en:

```text
%APPDATA%\Auralis Studio\soundfonts.json
```

Los SoundFonts permanecen en su ubicación original; Auralis solo registra la ruta.

## Bibliotecas y licencias

Auralis no incorpora bancos comerciales. Utiliza exclusivamente SoundFonts y bibliotecas cuya licencia permita tu uso personal o comercial. No copies ni redistribuyas muestras de Yamaha, bibliotecas comerciales de piano u otros contenidos protegidos sin autorización. La naturalidad del piano depende de la calidad del banco, sus capas de velocidad, muestras estéreo, muestras de liberación y diseño de loops.

## Documentación

- [Manual de instalación, conexión y uso](docs/MANUAL_USUARIO.md)
- [Arquitectura y límites del motor de audio](docs/ARCHITECTURE.md)
- [Estado y plan de validación](docs/RESULTADOS_PRUEBAS.md)

## Limitaciones conocidas de la versión 0.1.0

- No se ha podido compilar ni ejecutar este proyecto en el entorno de generación: la descarga de JUCE desde GitHub no pudo completarse. La compilación en Windows es el siguiente paso obligatorio.
- No está validado físicamente el MK-908 ni se han medido latencia, CPU, RAM o tiempos de inicio.
- El motor FluidSynth se configura con la frecuencia de muestreo activa al cargar el SoundFont. Si después cambias la frecuencia del dispositivo, vuelve a cargar el banco para evitar discrepancias de frecuencia.
- La sustitución de un SoundFont pausa brevemente el callback de audio. Una versión de producción debería reemplazarlo por una transición segura entre instancias.
- El renderizador Direct2D lo selecciona JUCE 8 en Windows; Auralis permite escoger el renderizador por software como alternativa. No se garantiza que el sistema operativo utilice una GPU dedicada.

## Desarrollo

Esta es la primera entrega de software basada en el prompt maestro Auralis Studio. Las funciones pendientes aparecen documentadas como pendientes y no se presentan como terminadas. Consulta `docs/RESULTADOS_PRUEBAS.md` antes de distribuir o utilizar el programa en sesiones importantes.
