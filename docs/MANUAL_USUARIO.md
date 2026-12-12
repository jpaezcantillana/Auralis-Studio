# Manual de usuario — Auralis Studio 0.1.0

## 1. Qué hace Auralis Studio

Auralis convierte las señales MIDI de un teclado USB en audio generado por el PC. El MK-908 no transmite el sonido de un piano al ordenador: transmite eventos como nota, velocidad y sustain. El instrumento virtual y la biblioteca de muestras instalados en el PC producen el sonido.

La versión 0.1.0 ofrece entrada MIDI, salida de audio, teclado virtual y carga de SoundFonts SF2/SF3 mediante FluidSynth opcional.

## 2. Instalación y compilación

Auralis todavía se entrega como código fuente. Para generar el ejecutable necesitas Windows 10/11 x64, Visual Studio 2022 con desarrollo C++, CMake 3.22 o superior y Git.

1. Descomprime el proyecto en una carpeta local.
2. Abre una consola de herramientas x64 de Visual Studio 2022.
3. Ejecuta:

   ```powershell
   cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release --parallel
   ```

4. Busca `Auralis Studio.exe` dentro de `build\AuralisStudio_artefacts\Release`.

CMake descarga JUCE 8.0.18-security durante la primera configuración. Para habilitar el motor de muestras, instala FluidSynth con vcpkg (`vcpkg install fluidsynth:x64-windows`) y configura el proyecto utilizando el archivo toolchain de vcpkg. Consulta el README para ver los comandos completos.

## 3. Conectar el MK-908

1. Apaga o cierra temporalmente otras aplicaciones que estén utilizando el teclado, si el dispositivo no aparece.
2. Conecta el MK-908 por USB y enciéndelo.
3. Abre Auralis Studio y entra en **Settings**.
4. En **MIDI Input**, selecciona el endpoint que corresponda al MK-908. Algunos teclados pueden mostrar más de una entrada; prueba cada una si no recibes notas.
5. Regresa a **Overview** y toca algunas teclas. El panel MIDI debe indicar la nota y su velocidad; el teclado virtual resaltará las notas recibidas.

Si no aparece el dispositivo, desconecta y vuelve a conectar el USB, prueba otro puerto y vuelve a abrir Settings. Asegúrate de que Windows lo detecte antes de iniciar Auralis.

## 4. Configurar el audio

1. Abre **Settings**.
2. En el selector de dispositivos, elige la salida donde están conectados los auriculares o altavoces.
3. Empieza con 48 kHz y 128 o 256 muestras si el dispositivo admite esos valores.
4. Si escuchas chasquidos o interrupciones, aumenta el búfer a 512 muestras.
5. Si necesitas menor latencia, prueba 128 o 64 muestras, siempre que el PC pueda procesar el audio sin cortes.

Una latencia menor exige más rendimiento. El resultado depende del controlador y de la interfaz de audio. No existe latencia cero.

## 5. Cargar un piano o instrumento SF2/SF3

La aplicación no incluye bancos de muestras. Debes obtener un archivo `.sf2` o `.sf3` cuya licencia permita el uso que deseas darle.

1. Abre **Sound Library**.
2. Pulsa **Add SoundFont** y selecciona el archivo.
3. El banco aparecerá en la lista.
4. Selecciónalo y pulsa **Load selected**.
5. Espera a que la interfaz indique que el banco está cargado.
6. Regresa a **Overview** y selecciona uno de los programas disponibles.

La primera carga puede tardar según el tamaño del SoundFont y el almacenamiento. La aplicación guarda la ruta al banco en `%APPDATA%\Auralis Studio\soundfonts.json`; no duplica el archivo.

**Importante:** si FluidSynth no estaba instalado al compilar, la opción de cargar SF2/SF3 mostrará un error. En ese caso, instala FluidSynth y vuelve a compilar. El oscilador interno solo permite verificar el funcionamiento de MIDI y audio; no es un piano realista.

## 6. Controles disponibles

- **Overview:** estado MIDI/audio, instrumento seleccionado, control de volumen maestro y teclado de 61 notas.
- **Sound Library:** añadir e indexar archivos SF2/SF3 y cargar uno.
- **Mixer:** volumen maestro, reverb y chorus de FluidSynth. Los controles de efectos solo se habilitan cuando hay un SoundFont cargado.
- **Settings:** selección MIDI, selección de renderizador gráfico y configuración del dispositivo de audio.
- **PANIC / STOP:** envía All Notes Off a los canales MIDI para detener notas que hayan quedado activas.

La lista de instrumentos representa programas General MIDI. El timbre real depende del banco cargado.

## 7. Renderizador gráfico

En Windows, JUCE 8 utiliza Direct2D como renderizador predeterminado. En **Settings → Graphics Renderer** puedes seleccionar el renderizador por software si Direct2D causa problemas gráficos en tu equipo. El cambio se aplica a la ventana principal.

## 8. Solución de problemas

### No aparece el teclado MIDI

Comprueba que Windows lo reconoce, vuelve a conectarlo, cierra otras aplicaciones MIDI y revisa todos los endpoints mostrados en Auralis.

### Se detectan notas, pero no se escucha sonido

Comprueba la salida de audio, el volumen de Windows, el volumen maestro y que el dispositivo seleccionado no esté silenciado. Para sonido de piano muestreado debes tener FluidSynth integrado en la compilación y un SF2/SF3 cargado.

### El sonido presenta chasquidos

Aumenta el búfer a 256 o 512 muestras, cierra aplicaciones exigentes y revisa que la frecuencia de muestreo sea compatible con el dispositivo. Después de cambiar la frecuencia de muestreo, vuelve a cargar el SoundFont.

### No se puede cargar un archivo SF2/SF3

Verifica que sea un archivo válido y no esté dañado. Comprueba que FluidSynth esté instalado y enlazado durante la compilación. Usa una ruta local accesible.

### Direct2D presenta problemas

En Settings selecciona **Software** en Graphics Renderer. Si persiste el problema, revisa los controladores gráficos de Windows.

## 9. Funciones aún pendientes

Esta versión no incluye alojamiento VST3, instrumentos SFZ, layers, split, multi, grabación, editor avanzado, guardado de presets personales ni instalador. No se deben considerar disponibles hasta que se implementen y prueben en una versión posterior.
