# Registro de validación — Auralis Studio 0.1.0

## Resultado de esta generación

**Estado: código fuente generado; compilación y pruebas de ejecución pendientes.**

Se intentó configurar CMake para descargar JUCE 8.0.18-security desde GitHub. La operación falló antes de compilar los archivos de Auralis porque el entorno no pudo resolver `github.com` (`Could not resolve host: github.com`). Por esa razón no existe una compilación verificable en esta entrega.

No se declara como superada ninguna prueba de hardware, audio o rendimiento. Las siguientes comprobaciones deben ejecutarse en un PC Windows antes de utilizar el programa en una sesión musical importante.

## Matriz de pruebas pendiente

| Prueba | Estado | Evidencia necesaria |
|---|---|---|
| Configuración CMake con JUCE 8.0.18-security | Pendiente | Salida completa de CMake sin errores |
| Compilación Release en Visual Studio 2022 x64 | Pendiente | Log de build y ejecutable generado |
| Inicio y cierre de la aplicación | Pendiente | Ejecución sin errores ni bloqueos |
| Detección del MK-908 | Pendiente | Dispositivo visible en MIDI Input |
| Note On / Note Off y velocity | Pendiente | Notas y velocidades recibidas correctamente |
| Sustain CC64 | Pendiente | Notas sostenidas y liberadas correctamente |
| Program Change y Pitch Bend | Pendiente | Verificación con monitor o banco compatible |
| Salida WASAPI | Pendiente | Audio reproducido sin cortes |
| ASIO | Pendiente; opcional | Driver probado y revisión de licencias |
| Carga y reproducción SF2 | Pendiente | Instrumento muestreado audible |
| Carga y reproducción SF3 | Pendiente | Banco SF3 compatible reproducido |
| Cambio Direct2D / software | Pendiente | Ambos modos visibles y estables |
| Reconexión del dispositivo MIDI | Pendiente | Recuperación después de desconectar/conectar |
| Sesión de uso prolongada | Pendiente | Sin notas atascadas ni crecimiento anormal de memoria |
| Medición CPU/RAM y latencia | Pendiente | Mediciones registradas en hardware identificado |

## Equipos requeridos para la aceptación

**Equipo básico:** Windows 10/11 x64, 8 GB RAM, procesador de cuatro núcleos y gráficos integrados.

**Equipo recomendado:** Windows 10/11 x64, 16 GB RAM o más, SSD y procesador moderno.

## Límites conocidos

- No se han medido los objetivos de inicio inferior a 2,5 segundos, memoria base inferior a 150 MB o CPU en reposo inferior al 1 %.
- La calidad acústica depende de los SoundFonts que se instalen; no hay muestras Yamaha incluidas.
- La carga de un SoundFont detiene y vuelve a registrar el callback de audio, por lo que puede producir una pausa corta.
- El sintetizador se crea usando la frecuencia de muestreo activa al cargar el SoundFont; tras cambiar la frecuencia del dispositivo se debe volver a cargar el banco.
- No está integrado todavía el motor sfizz, el alojamiento VST3, el sistema de capas/split ni la grabación.
