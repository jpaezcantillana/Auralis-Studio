# AURALIS STUDIO — Sound Pack 01

Paquete inicial de bibliotecas de sonido para la versión de Auralis Studio que utiliza FluidSynth y carga archivos SoundFont `.sf2` / `.sf3`.

> **Importante:** por las restricciones de red del entorno donde se preparó este ZIP, los archivos binarios de audio no se pudieron descargar aquí. El paquete incluye un instalador PowerShell que los descarga desde sus fuentes públicas y oficiales directamente en tu PC. No contiene sonidos sintéticos de demostración ni archivos de audio falsos.

## Qué instala

| Biblioteca | Formato | Contenido | Licencia |
|---|---|---|---|
| YDP Grand Piano (2016) | SF2 | Piano de cola acústico, muestreo estéreo, 121 muestras y 5 capas de velocidad según la ficha de FreePats/MuseScore | Creative Commons Attribution 3.0 (CC BY 3.0) |
| MuseScore General | SF3 | Banco General MIDI amplio: pianos, teclados eléctricos, órganos, guitarras, bajos, cuerdas, vientos y percusión | MIT |

El YDP Grand Piano es la opción recomendada para probar primero el piano principal. El banco MuseScore General sirve como biblioteca complementaria multipropósito. La calidad final depende también del dispositivo de audio, búfer, frecuencia de muestreo y versión/configuración de FluidSynth.

## Instalación en Windows 10/11

1. Descomprime el ZIP en una carpeta local.
2. Abre PowerShell dentro de esa carpeta.
3. Ejecuta:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Install-SoundPack.ps1
```

4. Por defecto, las bibliotecas se guardan en la carpeta de datos de Auralis Studio:

```text
%APPDATA%\Auralis Studio\SoundFonts
```

5. En Auralis Studio, abre **Biblioteca** o **Configuración de sonidos**, busca la opción para añadir/escoger un SoundFont y selecciona los archivos `.sf2` o `.sf3` de esa carpeta. Si la aplicación no escanea automáticamente la carpeta, selecciónalos manualmente.
6. Selecciona el preset **YDP Grand Piano** para tocar el piano acústico. Para otros sonidos, carga **MuseScore_General.sf3** y selecciona un programa General MIDI desde el selector de instrumentos.

### Elegir otra carpeta

```powershell
.\Install-SoundPack.ps1 -Destination "D:\Auralis\SoundFonts"
```

### Qué hacer si falla una descarga

- Comprueba que Windows tenga conexión a Internet.
- Vuelve a ejecutar el instalador; los archivos ya descargados se conservan y se omiten cuando son válidos.
- Si el servidor de FreePats no responde, revisa el enlace de descarga manual indicado en `licenses/ATTRIBUTION_AND_SOURCES.md`.

## Límites de compatibilidad

- Este paquete está destinado al motor **FluidSynth** y a la carga de SoundFonts SF2/SF3.
- No contiene bibliotecas SFZ; la integración del motor sfizz todavía debe añadirse a Auralis Studio.
- No incluye VST3 ni instrumentos comerciales.
- La biblioteca SF3 necesita que la compilación de FluidSynth utilizada por Auralis tenga soporte de audio comprimido Ogg/Vorbis habilitado. Si ese archivo no se puede cargar, usa el SF2 YDP mientras se habilita dicho soporte o usa una versión SF2 del banco General MIDI.

## Licencias y atribución

Lee `licenses/ATTRIBUTION_AND_SOURCES.md` antes de redistribuir este paquete junto con Auralis o publicarlo en GitHub. Las licencias de las bibliotecas de sonido son independientes de la licencia del código fuente de Auralis Studio.
