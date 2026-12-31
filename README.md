# CaféTune VST3 (Windows x64 — Bajos Recursos)

Plugin de afinación automática vocal estilo Auto-Tune en **tono café mate calmado**, diseñado específicamente para **Windows (solo VST3 + instalador `.exe`)** y optimizado para PCs de bajos recursos.

## Características
- **Solo VST3 para Windows x64** (sin AU, AAX ni WebView2).
- **Motor DSP ultraligero (< 1% CPU)**: autocorrelación normalizada + pitch shifter dual-tap con ventana Hann (sin FFT, cero asignaciones en tiempo real).
- **12 escalas** desde Cromática y Menor hasta Mayor: Cromática, Menor Natural, Menor Armónica, Menor Melódica, Pentatónica Menor, Blues, Frigia, Dórica, Mixolidia, Lidia, Pentatónica Mayor y Mayor (Jónica).
- **6 perfiles vocales**: Soprano, Alto / Tenor, Tenor, Barítono, Low Male y Rango Completo.
- **Paridad visual 1:1** entre la preview web y el plugin JUCE 8 (`760 x 460 px`, 30 FPS).

## Cómo compilar en GitHub (Gratis, sin instalar Visual Studio)
1. Crea un repositorio nuevo en GitHub (por ejemplo `CafeTune-VST3`).
2. Sube todo el contenido de este archivo ZIP (incluyendo la carpeta `.github/workflows/build-windows-vst3.yml`).
3. Ve a la pestaña **Actions** en GitHub y ejecuta **Build CafeTune VST3 Windows**.
4. Cuando termine, descarga los **Artifacts**:
   - `CafeTune-Windows-VST3-Setup.exe` (instalador automático para Windows)
   - `CafeTune.vst3` (plugin suelto si prefieres copiarlo manualmente a `C:\Program Files\Common Files\VST3\`)

## Compilar localmente en Windows (opcional)
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target CafeTune_VST3 --parallel
```
