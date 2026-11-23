# Stream Deck Virtual — Plan de Mejoras

---

## 📖 Instrucciones de Uso de Este Archivo

> [!IMPORTANT]
> **Este documento es el registro central de mejoras del proyecto.** Todo agente o desarrollador que trabaje en Stream Deck Virtual **DEBE** leer esta sección antes de empezar cualquier tarea.

### Reglas para Agentes / Desarrolladores

1. **Antes de empezar una mejora:**
   - Lee la sección `Estado Actual del Proyecto` para conocer la arquitectura existente, archivos clave y convenciones.
   - Busca la mejora en la tabla de seguimiento (`Tabla de Seguimiento`). Si ya tiene estado `✅ COMPLETADA`, **no la reimplementes**. Lee su sección de detalle para entender qué se hizo y dónde.
   - Si la mejora tiene estado `🔲 PENDIENTE`, léela completa antes de codificar: contiene la especificación, los archivos a crear/modificar, las API y las restricciones.

2. **Al completar una mejora:**
   - Cambia su estado de `🔲 PENDIENTE` a `✅ COMPLETADA` en la tabla de seguimiento.
   - Rellena la sub-sección `### Registro de Implementación` que aparece al final de cada mejora con:
     - Fecha de finalización.
     - Lista exacta de archivos creados o modificados (con rutas relativas).
     - Notas o decisiones técnicas relevantes que tomaste.
   - Verifica que el proyecto **compila sin errores** después de tus cambios ejecutando `build.cmd` o `build.ps1`.
   - **Realiza un commit en Git** con un mensaje descriptivo y estructurado (ejemplo: `feat(ui): implement M-XX ...`) que documente las funciones añadidas, componentes modificados y la actualización de este archivo `mejoras.md`.

3. **Para agregar una mejora nueva:**
   - Asígnale el siguiente número correlativo (ej. `M-08`).
   - Añade la fila en la tabla de seguimiento con estado `🔲 PENDIENTE`.
   - Escribe su sección completa siguiendo la misma estructura que las existentes: Objetivo, Diseño de Interfaz, Especificación Técnica, Archivos, Restricciones y Registro de Implementación vacío.

4. **Convenciones del proyecto:**
   - Lenguaje: **C++20** con API **Win32 pura** y **GDI+** para gráficos. Sin frameworks UI de terceros (no Qt, no wxWidgets, no IMGUI).
   - Formato de configuración: **JSON** vía `nlohmann/json`.
   - Compilación: **CMake 3.20+** con **MinGW-w64 (MSYS2 UCRT64)** o **MSVC 2022**.
   - Cadenas: `std::wstring` (UTF-16) internamente; archivos JSON en UTF-8. Usar `sd::utils::Utf8ToWide` / `WideToUtf8` para conversiones.
   - Namespaces: todo dentro de `sd::`. Headers con `#pragma once`.
   - Nuevos archivos `.cpp` deben añadirse a la lista `SOURCES` en `CMakeLists.txt`.

---

## 🏗️ Estado Actual del Proyecto (v2.0)

### Arquitectura de Módulos

```text
src/
├── main.cpp                    → Punto de entrada (wWinMain), DPI awareness
├── core/
│   ├── Types.h                 → Structs: ButtonItem, Profile, AppConfig, WindowSettings, etc.
│   ├── Logger.h / .cpp         → Singleton de logging a streamdeck.log (thread-safe con mutex)
│   ├── ConfigLoader.h / .cpp   → Parser JSON con soporte para profiles[] y retrocompatibilidad buttons[]
│   ├── ConfigWriter.h / .cpp   → Serialización AppConfig → config.json (M-01)
│   ├── SettingsManager.h / .cpp→ Persistencia de posición, perfil activo y toggleStates en settings.json
│   ├── HotkeyManager.h / .cpp  → Atajos globales RegisterHotKey (M-03) y atajo del panel (M-17)
│   ├── ProfileIO.h / .cpp      → Importar / exportar perfiles .sdprofile con miniz (M-06, M-27)
│   └── ButtonFactory.h / .cpp  → Botones a partir de archivos soltados (M-20)
├── exec/
│   ├── ProcessLauncher.h / .cpp→ Ejecución de procesos (CreateProcessW, ShellExecuteExW)
│   ├── ActionRunner.h / .cpp   → Despacho de acciones e hilo de trabajo para keys / macros (M-15, M-16)
│   ├── KeySender.h / .cpp      → Simulación de teclado con SendInput (M-15)
│   └── AudioController.h / .cpp→ Volumen y silencio con Core Audio (M-21)
├── ui/
│   ├── IconCache.h / .cpp      → Caché de iconos con GDI+, extracción de .exe via SHGetFileInfoW
│   ├── GridEngine.h / .cpp     → Motor de renderizado: header, pestañas, rejilla, badges, shimmer, footer
│   ├── ConfigDialog.h / .cpp   → Editor visual de configuración (M-01)
│   └── MainWindow.h / .cpp     → Ventana Win32 sin bordes, eventos, timers, menú contextual, bandeja, auto-inicio
└── utils/
    ├── StringUtils.h           → UTF-8↔UTF-16, rutas, detección de URLs
    └── SystemStats.h           → Lectura de CPU (GetSystemTimes) y RAM (GlobalMemoryStatusEx)

tests/
└── TestMain.cpp                → Tests unitarios del núcleo (M-25), objetivo StreamDeckTests + CTest

.github/workflows/build.yml     → Integración continua: compilación, tests y artefacto (M-26)
```

`src/core` + `src/exec` forman la biblioteca estática `sdcore`, compartida por la aplicación y los tests (M-25).

### Funcionalidades Ya Implementadas

| Funcionalidad | Archivos Clave | Notas |
|:---|:---|:---|
| Ventana flotante sin bordes con arrastre por header | `MainWindow.cpp` | WS_POPUP + WS_EX_TOOLWINDOW + WS_EX_LAYERED |
| Efectos Fluent Win11 (Mica/Acrylic, Dark Mode, Rounded Corners) | `MainWindow.cpp` → `UpdateBackdropEffect()` | DwmSetWindowAttribute attrs 20, 33, 38 |
| Renderizado GDI+ con double buffering | `GridEngine.cpp`, `MainWindow::OnPaint()` | Anti-alias, gradientes, biseles |
| Perfiles múltiples con pestañas interactivas en header | `Types.h` (Profile), `ConfigLoader.cpp`, `GridEngine.cpp` | Click en pestaña o menú contextual para cambiar |
| Retrocompatibilidad con config.json v1 (buttons[] sin profiles[]) | `ConfigLoader.cpp` | Envuelve en perfil "General" automáticamente |
| Badges, SubLabel, AccentColor por botón | `Types.h` (ButtonItem), `GridEngine.cpp` | 7 colores de acento + auto por tipo de acción |
| Animación shimmer durante ejecución (40 FPS) | `GridEngine.cpp`, `MainWindow.cpp` (kAnimTimerId) | LinearGradientBrush animado con progreso 0.0→1.0 |
| Telemetría CPU/RAM en header y footer | `SystemStats.h`, `GridEngine.cpp` | Timer cada 2s, indicador de color dinámico |
| Extracción de iconos nativos de .exe/.ico/.dll | `IconCache.cpp` | SHGetFileInfoW + SHGFI_ICON, fallback a GDI+ |
| Soporte de emojis como icono (campo icon = "🐳") | `GridEngine.cpp` | Renderiza con Segoe UI Emoji si longitud ≤ 4 sin '.' ni '\\' |
| Fallback vectorial por tipo de acción | `GridEngine.cpp` → `DrawFallbackGlyph` | Triángulo (exec), terminal (batch), carpeta (open) |
| Iconos PNG vectorizados incluidos (64×64 px, RGBA) | `assets/icons/` | calc, terminal, notepad, broom, web, folder |
| Temas visuales: obsidian, cyber, titanium (M-08) | `GridEngine.cpp` → `ThemePalette`, campo `theme` en config | Paleta completa por tema: fondo, cabecera, pestañas, botones, textos, pie y radio de esquina |
| Pin (Always on Top) desde botón de header o menú | `MainWindow.cpp` → `ToggleAlwaysOnTop()` | Persiste en settings.json |
| Menú contextual con submenú de perfiles | `MainWindow.cpp` → `OnRButtonUp()` | Incluye recargar, editar config, abrir log, salir |
| Recarga en caliente de config.json | `MainWindow.cpp` → `ReloadConfiguration()` | Desde menú contextual, reconstruye UI completa |
| Protección anti-doble clic con feedback visual 800ms | `MainWindow.cpp` → `TriggerButton()` | Estado Executing bloquea clics adicionales |
| Persistencia de posición y perfil activo | `SettingsManager.cpp` | Guarda en settings.json al mover ventana o cambiar perfil |
| Scripts de compilación automática | `build.cmd`, `build.ps1` | Detectan MSYS2/MinGW, soportan clean/run/debug |
| Editor visual de configuración (M-01) | `ConfigDialog.cpp`, `ConfigWriter.cpp` | Ventana Win32 con pestañas Apariencia / Perfiles / Botones |
| Drag & Drop para reordenar botones (M-02) | `MainWindow.cpp`, `GridEngine.cpp` | Persiste el nuevo orden en config.json |
| Hotkeys globales por botón (M-03) | `HotkeyManager.cpp` | Campo `hotkey`, solo perfil activo, badge `⚠ HK` si falla |
| Icono en bandeja e instancia única (M-04) | `MainWindow.cpp`, `main.cpp`, `resources/app.ico` | `window.minimizeToTray`, mutex `StreamDeckVirtualMutex` |
| Botones conmutadores On/Off (M-05) | `Types.h`, `GridEngine.cpp`, `SettingsManager.cpp` | Tipo `toggle`, estado en `settings.json` → `toggleStates` |
| Importar / Exportar perfiles .sdprofile (M-06) | `ProfileIO.cpp` | ZIP con miniz desde M-27 (antes PowerShell) |
| Auto-inicio con Windows (M-07) | `MainWindow.cpp` | `HKCU\...\Run`, arranca oculto con `--tray` |
| Pestañas con emoji y ancho adaptativo (M-09) | `GridEngine.cpp` → `ComputeTabLayout()` | Marca compacta "SD" y recorte "…" si no caben |
| Variables de entorno en rutas y argumentos (M-10) | `StringUtils.h` → `ExpandEnvVars()` | `%USERPROFILE%`, `%APPDATA%`… |
| `hidden` por defecto según el tipo (M-11) | `ConfigLoader.cpp`, `ConfigWriter.cpp` | exec visible, batch oculto; siempre explícito al guardar |
| Rotación de streamdeck.log (M-12) | `Logger.cpp` | 1 MB → `streamdeck.log.1` |
| Posición válida en multi-monitor (M-13) | `MainWindow.cpp` → `FitToWorkArea()` | Al iniciar, al cambiar el tamaño y en `WM_DISPLAYCHANGE` |
| Escalado DPI y zoom de interfaz (M-14) | `GridEngine.cpp`, `MainWindow.cpp` | Coordenadas lógicas a 96 DPI, `window.uiScale` |
| Acción "keys" (M-15) | `KeySender.cpp`, `ActionRunner.cpp` | Restaura el foco de la app anterior antes de enviar |
| Multi-acción / macros (M-16) | `ActionRunner.cpp`, `MainWindow.cpp` | `steps[]`, `delayMs`, `stopOnError` |
| Atajo global del panel (M-17) | `HotkeyManager.cpp`, `MainWindow.cpp` | `window.toggleHotkey`, id `0x00FF` |
| Recarga automática de config.json (M-18) | `MainWindow.cpp` → `CheckConfigFileChanged()` | Sin diálogos; errores en el pie |
| Editar / añadir botón desde el menú contextual (M-19) | `MainWindow.cpp`, `ConfigDialog.cpp` | `ConfigDialogOptions` |
| Crear botones soltando archivos (M-20) | `ButtonFactory.cpp`, `MainWindow.cpp` | `WM_DROPFILES` |
| Control de audio (M-21) | `AudioController.cpp` | `mute`, `micMute`, `volumeUp/Down/Set` con estado en vivo |
| Cambio automático de perfil (M-22) | `MainWindow.cpp` → `AutoSwitchProfileFor()` | `autoSwitch: ["Code.exe"]` |
| Confirmación antes de ejecutar (M-23) | `MainWindow.cpp` → `TriggerButton()` | Campo `confirm` |
| Páginas dentro de un perfil (M-24) | `GridEngine.cpp`, `MainWindow.cpp` | "◀ 1/3 ▶" en el pie y rueda del ratón |
| Tests unitarios (M-25) | `tests/TestMain.cpp`, `CMakeLists.txt` | `ctest --test-dir build --output-on-failure` |
| Integración continua (M-26) | `.github/workflows/build.yml` | MSYS2 UCRT64 + Ninja, artefacto con la app |
| Modo vertical / compacto (M-28) | `GridEngine.cpp`, `MainWindow.cpp` | Selector "‹ perfil ›" en lugar de pestañas; "Girar panel" en el menú contextual |

### Dependencias Externas

| Librería | Versión | Integración |
|:---|:---|:---|
| nlohmann/json | 3.11.3 | FetchContent en CMakeLists.txt (descarga automática) |
| miniz (M-27) | 3.0.2 | FetchContent con `URL_HASH SHA256` (MIT); biblioteca estática `miniz` |
| Core Audio (M-21) | Windows 10+ | `mmdeviceapi.h` / `endpointvolume.h` vía COM (`ole32`) |
| GDI+ (Windows) | Sistema | Linked: gdiplus.lib |
| DWM API | Windows 10+ | Linked: dwmapi.lib |

---

## 📋 Tabla de Seguimiento de Mejoras

| ID | Nombre | Prioridad | Estado | Dependencias |
|:---|:---|:---|:---|:---|
| M-01 | Editor Visual de Configuración (config.json GUI) | 🔴 Alta | ✅ COMPLETADA | — |
| M-02 | Drag & Drop para Reordenar Botones | 🟡 Media | ✅ COMPLETADA | — |
| M-03 | Hotkeys / Atajos de Teclado Globales | 🟡 Media | ✅ COMPLETADA | — |
| M-04 | Icono en System Tray con Minimización | 🟡 Media | ✅ COMPLETADA | — |
| M-05 | Botones Conmutadores (Toggle On/Off) | 🟢 Baja | ✅ COMPLETADA | — |
| M-06 | Importar / Exportar Perfiles | 🟢 Baja | ✅ COMPLETADA | M-01 |
| M-07 | Auto-Inicio con Windows (Registro del Sistema) | 🟢 Baja | ✅ COMPLETADA | M-04 |
| M-08 | Temas Visuales Completos (paleta por tema) | 🔴 Alta | ✅ COMPLETADA | — |
| M-09 | Pestañas de Perfil: Emojis y Ancho Adaptativo | 🔴 Alta | ✅ COMPLETADA | — |
| M-10 | Variables de Entorno en Rutas y Argumentos | 🔴 Alta | ✅ COMPLETADA | — |
| M-11 | `hidden` por Defecto Según el Tipo de Acción | 🟡 Media | ✅ COMPLETADA | — |
| M-12 | Rotación de streamdeck.log | 🟡 Media | ✅ COMPLETADA | — |
| M-13 | Posición de Ventana Válida en Multi-Monitor | 🟡 Media | ✅ COMPLETADA | — |
| M-14 | Escalado DPI Completo (Per-Monitor V2) | 🟡 Media | ✅ COMPLETADA | — |
| M-15 | Acción "Enviar Teclas" (keys) | 🔴 Alta | ✅ COMPLETADA | M-03 |
| M-16 | Multi-Acción / Macros (multi) | 🟡 Media | ✅ COMPLETADA | M-15 |
| M-17 | Atajo Global para Mostrar/Ocultar el Panel | 🟡 Media | ✅ COMPLETADA | M-03, M-04 |
| M-18 | Recarga Automática de config.json | 🟡 Media | ✅ COMPLETADA | — |
| M-19 | Editar un Botón desde su Menú Contextual | 🟡 Media | ✅ COMPLETADA | M-01 |
| M-20 | Crear Botones Arrastrando Archivos desde el Explorador | 🟢 Baja | ✅ COMPLETADA | — |
| M-21 | Control de Audio (volumen y silencio) | 🟢 Baja | ✅ COMPLETADA | — |
| M-22 | Cambio Automático de Perfil por Aplicación Activa | 🟢 Baja | ✅ COMPLETADA | M-15 |
| M-23 | Confirmación Opcional antes de Ejecutar | 🟢 Baja | ✅ COMPLETADA | — |
| M-24 | Páginas dentro de un Perfil | 🟢 Baja | ✅ COMPLETADA | — |
| M-25 | Tests Unitarios del Núcleo | 🟡 Media | ✅ COMPLETADA | — |
| M-26 | Integración Continua (GitHub Actions) | 🟢 Baja | ✅ COMPLETADA | M-25 |
| M-27 | ZIP Integrado (miniz) para .sdprofile | 🟢 Baja | ✅ COMPLETADA | M-06 |
| M-28 | Modo Vertical / Compacto (una columna) | 🟢 Baja | ✅ COMPLETADA | M-09, M-24 |

---

## M-01: Editor Visual de Configuración (config.json GUI)

### Objetivo

Crear una **ventana de configuración nativa Win32** accesible desde el menú contextual del panel principal que permita al usuario editar visualmente toda la estructura de `config.json` sin necesidad de abrir un editor de texto, escribir JSON a mano ni conocer los nombres de las claves. Cada campo tendrá etiquetas descriptivas, controles apropiados (sliders, dropdowns, file pickers), validación en tiempo real y tooltips de ayuda.

### Diseño de Interfaz

La ventana será un diálogo Win32 de tipo modal (`DialogBoxParamW`) con pestañas internas (`Tab Control`) organizadas en tres secciones:

#### Pestaña 1: "Apariencia de Ventana"

Controla los campos de `window{}` en config.json.

| Campo | Control Win32 | Valores | Tooltip / Hint |
|:---|:---|:---|:---|
| Columnas | Slider + Label numérico | 1 – 16 | "Número de columnas de la rejilla de botones" |
| Filas | Slider + Label numérico | 1 – 12 | "Número de filas de botones visibles" |
| Tamaño de Botón (px) | Slider + Label numérico | 48 – 256 | "Tamaño en píxeles de cada tecla cuadrada" |
| Espaciado (px) | Slider + Label numérico | 0 – 48 | "Espacio entre botones en píxeles" |
| Opacidad | Slider + Label porcentaje | 20% – 100% | "Transparencia de la ventana flotante" |
| Tema Visual | ComboBox (dropdown) | Obsidian Mica / Cyber Neon / Titanium Dark | "Esquema de colores y bordes del panel" |
| Siempre al Frente | Checkbox | On/Off | "Mantener el panel flotando sobre todas las ventanas" |
| Telemetría del Sistema | Checkbox | On/Off | "Mostrar indicadores de CPU y RAM en tiempo real" |
| Feedback de Ejecución (ms) | Slider + Label | 100 – 5000 | "Duración de la animación verde al presionar un botón" |

#### Pestaña 2: "Perfiles"

Gestiona la lista de `profiles[]`. Contiene un **ListBox** a la izquierda con los nombres de los perfiles y un panel de edición a la derecha:

- **Botones de acción:** `[+ Nuevo Perfil]` `[Duplicar]` `[Eliminar]` `[↑ Subir]` `[↓ Bajar]`
- **Campos por perfil seleccionado:**
  - Nombre del perfil: EditBox con placeholder "Ej: Dev & Code"
  - Icono / Emoji: EditBox corto con hint "Ej: 💻 🎧 ⚡"
  - ID interno: EditBox (autogenerado si se deja vacío, basado en el nombre)

#### Pestaña 3: "Botones"

Editor detallado de los botones del perfil seleccionado actualmente en la Pestaña 2:

- **ListView** superior mostrando todos los botones del perfil activo (columnas: `#`, `Label`, `Tipo`, `Path/Target`).
- **Botones de acción:** `[+ Añadir]` `[Duplicar]` `[Eliminar]` `[↑]` `[↓]`
- **Panel de edición inferior (GroupBox "Detalle del Botón"):**

| Campo | Control Win32 | Hint / Comportamiento |
|:---|:---|:---|
| Etiqueta (Label) | EditBox | "Título visible en la tecla" |
| Sub-etiqueta | EditBox | "Texto secundario debajo del título (opcional)" |
| Icono | EditBox + Botón `[Examinar...]` | Abre `GetOpenFileNameW` filtro *.png;*.jpg;*.ico;*.exe. Hint: "Ruta a imagen, .exe para extraer icono, o escribe un emoji" |
| Insignia (Badge) | EditBox corto | "Texto breve en la esquina del botón (ej: CLI, .bat, v2)" |
| Color de Acento | ComboBox | blue / emerald / amber / rose / cyan / purple / orange / (auto) |
| Tipo de Acción | ComboBox | Ejecutar Programa (exec) / Script por Lotes (batch) / Abrir URL/Carpeta (open) |
| Ruta del Programa/Script | EditBox + `[Examinar...]` | Visible si tipo = exec o batch. Filtro: *.exe;*.bat;*.cmd. Hint: "Ruta absoluta o relativa al ejecutable o script" |
| Destino (URL/Carpeta) | EditBox + `[Examinar...]` | Visible si tipo = open. Examinar abre `SHBrowseForFolder` o permite escribir URL. Hint: "URL, ruta a carpeta, o protocolo (ms-settings:)" |
| Argumentos | EditBox | "Parámetros de línea de comandos (opcional)" |
| Directorio de Trabajo | EditBox + `[Examinar...]` | `SHBrowseForFolder`. Hint: "Carpeta donde se ejecutará el proceso" |
| Ocultar Ventana | Checkbox | "Ejecutar sin mostrar ventana de consola" |

#### Barra Inferior del Diálogo

- Botón `[Vista Previa]`: Aplica los cambios temporalmente en la ventana principal sin guardar (solo recarga en memoria).
- Botón `[Guardar]`: Serializa el `AppConfig` completo a JSON y lo escribe en `config.json`, luego ejecuta `ReloadConfiguration()`.
- Botón `[Cancelar]`: Cierra el diálogo sin guardar.
- Label de estado: "✓ Configuración válida" o "⚠ Error: [descripción]" con validación en tiempo real.

### Especificación Técnica

#### Nuevos Archivos a Crear

| Archivo | Responsabilidad |
|:---|:---|
| `src/ui/ConfigDialog.h` | Declaración de la clase `ConfigDialog` |
| `src/ui/ConfigDialog.cpp` | Implementación completa del diálogo de configuración |
| `src/core/ConfigWriter.h` | Declaración de `ConfigWriter` (serialización de AppConfig → JSON) |
| `src/core/ConfigWriter.cpp` | Implementación de la serialización |

#### Archivos a Modificar

| Archivo | Cambio |
|:---|:---|
| `CMakeLists.txt` | Añadir `src/ui/ConfigDialog.cpp` y `src/core/ConfigWriter.cpp` a SOURCES |
| `src/ui/MainWindow.h` | Añadir `CmdOpenConfigEditor = 2006` al enum `MenuCommand`, añadir `#include "ui/ConfigDialog.h"` |
| `src/ui/MainWindow.cpp` | En `OnRButtonUp()`: añadir opción de menú "Configuración visual...". En `OnCommand()`: manejar `CmdOpenConfigEditor` creando y mostrando `ConfigDialog` |
| `CMakeLists.txt` → `target_link_libraries` | Añadir `comdlg32` y `ole32` para los diálogos de archivo/carpeta |

#### Clase `ConfigDialog`

```cpp
// src/ui/ConfigDialog.h
namespace sd {
class ConfigDialog {
public:
    // Construye el diálogo con una copia del config actual.
    // Si el usuario da "Guardar", modifica outConfig y retorna true.
    static bool Show(HWND parentHwnd, const std::wstring& configFilePath,
                     const std::wstring& baseDir, AppConfig& outConfig);

private:
    // Callback del diálogo principal
    static INT_PTR CALLBACK DlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    // Helpers para poblar y leer controles de cada pestaña
    void PopulateWindowTab(HWND hwnd);
    void PopulateProfilesTab(HWND hwnd);
    void PopulateButtonsTab(HWND hwnd, int profileIndex);
    void ReadWindowTab(HWND hwnd);
    void ReadProfilesTab(HWND hwnd);
    void ReadButtonsTab(HWND hwnd);

    // Diálogos de selección de archivo y carpeta
    static std::wstring BrowseForFile(HWND parent, const wchar_t* filter, const wchar_t* title);
    static std::wstring BrowseForFolder(HWND parent, const wchar_t* title);

    // Validación
    bool Validate(std::wstring& outError);

    AppConfig m_editConfig;        // Copia de trabajo
    std::wstring m_configFilePath;
    std::wstring m_baseDir;
    int m_selectedProfileIndex = 0;
    int m_selectedButtonIndex = -1;
};
} // namespace sd
```

#### Clase `ConfigWriter`

```cpp
// src/core/ConfigWriter.h
namespace sd {
class ConfigWriter {
public:
    // Serializa el AppConfig completo a un archivo JSON formateado con indentación
    static bool WriteToFile(const std::wstring& filePath, const AppConfig& config);

    // Serializa a string JSON (para vista previa o debug)
    static std::string ToJsonString(const AppConfig& config);
};
} // namespace sd
```

La serialización debe reconstruir la misma estructura JSON que `ConfigLoader` espera:
- Si hay un solo perfil con id "default", exportar como `"buttons": [...]` (formato v1 retrocompatible).
- Si hay múltiples perfiles, exportar como `"profiles": [...]` (formato v2).
- Los campos vacíos opcionales (`subLabel`, `badge`, `accent`, `args`, `workDir`) se omiten del JSON para mantenerlo limpio.

#### Creación del Diálogo sin Archivo .rc

Dado que el proyecto usa `app.rc` solo para el manifiesto, el diálogo se construirá **programáticamente** usando `CreateWindowExW` para cada control dentro de una ventana con clase `WC_DIALOG` registrada dinámicamente, o usando la API `DialogBoxIndirectParamW` con un `DLGTEMPLATE` construido en memoria. Esto evita dependencias de un editor de recursos visual.

**Alternativa recomendada:** Crear la ventana como un `WS_OVERLAPPEDWINDOW` normal (no diálogo) con `CreateWindowExW`, registrando una nueva clase de ventana `StreamDeckConfigClass`, y crear todos los controles hijos manualmente en su `WM_CREATE`. Esto es más limpio y flexible para el layout de pestañas (`WC_TABCONTROL`).

#### Flujo de Interacción

```
Usuario hace clic derecho → "Configuración visual..."
  → Se crea ConfigDialog::Show(m_hwnd, m_configPath, m_baseDir, m_config)
    → Se clona m_config en m_editConfig (copia de trabajo)
    → Se crea la ventana del diálogo con Tab Control
    → Usuario edita campos
    → [Vista Previa]: aplica m_editConfig temporalmente via callback al padre
    → [Guardar]:
        1. ConfigWriter::WriteToFile(m_configPath, m_editConfig) → escribe JSON
        2. Retorna true; el caller llama ReloadConfiguration()
    → [Cancelar]: retorna false; no modifica nada
```

### Restricciones

- El diálogo debe ser **modal** (bloquea la ventana principal mientras está abierto) para evitar conflictos de estado.
- La ventana de configuración no debe tener requisitos de DPI awareness propios; hereda del proceso padre.
- Toda cadena visible al usuario debe estar en español.
- Los controles de slider deben usar `TBS_TOOLTIPS` para mostrar el valor numérico al arrastrar.
- Los cambios de tipo de acción (exec/batch/open) deben mostrar/ocultar dinámicamente los campos relevantes (`path` vs `target`).

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-20  
> **Archivos creados:**  
> - `src/core/ConfigWriter.h`  
> - `src/core/ConfigWriter.cpp`  
> - `src/ui/ConfigDialog.h`  
> - `src/ui/ConfigDialog.cpp`  
> 
> **Archivos modificados:**  
> - `CMakeLists.txt` (agregados `ConfigWriter.cpp`, `ConfigDialog.cpp` y librerías `comctl32`, `comdlg32`, `ole32`)  
> - `src/ui/MainWindow.h` (agregado comando `CmdOpenConfigEditor = 2006`)  
> - `src/ui/MainWindow.cpp` (añadido item en menú contextual y manejo en `OnCommand` para abrir el diálogo y recargar)  
> 
> **Notas:**  
> - El diálogo se implementó programáticamente usando la API nativa Win32 y controles comunes (`WC_TABCONTROL`, `TRACKBAR_CLASS`, ListBoxes, Edits, ComboBoxes, etc.) sin requerir recursos `.rc` visuales.
> - Comportamiento modal completo con bucle de mensajes anidado y deshabilitación segura de la ventana padre (`EnableWindow`).
> - Permite examinar archivos ejecutables, scripts o carpetas con `GetOpenFileNameW` y `SHBrowseForFolderW`.
> - Soporte completo de sliders con actualización de valores numéricos en vivo, administración de perfiles (crear, duplicar, eliminar, subir, bajar) y edición completa de cada botón con sus colores de acento, tipos de acción, argumentos y opciones de ejecución.

---

## M-02: Drag & Drop para Reordenar Botones

### Objetivo

Permitir al usuario **reordenar los botones** dentro de la rejilla del panel principal arrastrándolos con el ratón (drag & drop). Al soltar un botón sobre la posición de otro, los botones se intercambian. El nuevo orden se persiste automáticamente en `config.json`.

### Diseño de Interfaz

1. El usuario mantiene presionado el clic izquierdo sobre un botón durante **300 ms** (umbral para distinguir de un clic normal).
2. El cursor cambia a `IDC_HAND` y el botón "levantado" se dibuja con un **efecto de elevación** (sombra más profunda, opacidad reducida al 60% en su posición original, y una copia fantasma semi-transparente siguiendo al cursor).
3. Al pasar sobre otros botones, estos muestran un **borde punteado de indicador de destino**.
4. Al soltar, los botones se intercambian (`std::swap` en el vector) y el archivo `config.json` se reescribe con el nuevo orden.
5. `ESC` cancela el arrastre y restaura el estado original.

### Especificación Técnica

#### Archivos a Modificar

| Archivo | Cambio |
|:---|:---|
| `src/ui/MainWindow.h` | Añadir miembros: `bool m_dragging`, `int m_dragSourceIndex`, `POINT m_dragStartPt`, `uint64_t m_pressStartTick`. Añadir métodos: `void StartDrag(int index)`, `void EndDrag(int targetIndex)`, `void CancelDrag()` |
| `src/ui/MainWindow.cpp` | En `OnLButtonDown`: registrar `m_pressStartTick = GetTickCount64()`. En `OnMouseMove`: si delta > 5px y tick > 300ms, llamar `StartDrag()`. En `OnLButtonUp`: si `m_dragging`, llamar `EndDrag()`. En `HandleMessage` → `WM_KEYDOWN` → VK_ESCAPE: llamar `CancelDrag()` |
| `src/ui/GridEngine.h` | Añadir a `RenderContext`: `bool isDragging`, `int dragSourceIndex`, `int dragTargetIndex`, `POINT dragCursorPos` |
| `src/ui/GridEngine.cpp` | En `Render()`: si `isDragging`, dibujar el botón fuente con opacidad reducida, dibujar borde punteado en el target, dibujar copia fantasma en la posición del cursor |
| `src/core/ConfigWriter.h/.cpp` | (Mismo de M-01, si no existe aún) Para persistir el nuevo orden |

#### Lógica de Intercambio

```cpp
void MainWindow::EndDrag(int targetIndex) {
    auto& buttons = m_config.CurrentButtons();
    if (targetIndex >= 0 && targetIndex < (int)buttons.size() &&
        m_dragSourceIndex != targetIndex) {
        std::swap(buttons[m_dragSourceIndex], buttons[targetIndex]);
        ConfigWriter::WriteToFile(m_configPath, m_config);
        m_statusMessage = L"Botones reordenados";
    }
    m_dragging = false;
    m_dragSourceIndex = -1;
    ReleaseCapture();
    InvalidateRect(m_hwnd, nullptr, FALSE);
}
```

### Restricciones

- El drag & drop solo opera dentro del perfil activo.
- No se permite arrastrar a slots vacíos (posiciones sin botón asignado).
- Si hay una acción en estado `Executing`, el drag está deshabilitado para ese botón.
- Depende de `ConfigWriter` (M-01) para persistir; si M-01 no está implementada, guardar con `ConfigWriter` provisional.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-21  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/ui/GridEngine.h` (agregados campos de arrastre a `RenderContext`: `isDragging`, `dragSourceIndex`, `dragTargetIndex`, `dragCursorPos`)  
> - `src/ui/GridEngine.cpp` (renderizado de botón de origen atenuado, indicador de celda destino con borde punteado cian y botón fantasma flotante con sombra y bisel siguiendo el cursor)  
> - `src/ui/MainWindow.h` (agregados métodos `StartDrag`, `EndDrag`, `CancelDrag` y miembros de estado de arrastre)  
> - `src/ui/MainWindow.cpp` (detección de arrastre por umbral de distancia >5px o tiempo >300ms, captura de ratón, cursor `IDC_HAND`, tecla ESC para cancelar e intercambio con persistencia automática en `config.json`)  
> 
> **Notas:**  
> - El arrastre se inicia únicamente cuando el usuario mantiene presionado el botón y mueve el ratón más de 5px o sostiene el clic por más de 300ms, distinguiendo clics rápidos normales de intención de arrastre.
> - Al soltar sobre otro botón, se realiza un `std::swap` de las dos posiciones y se persiste de inmediato con `ConfigWriter::WriteToFile()`.
> - Presionar `ESC` en cualquier momento o soltar fuera de botones válidos cancela el arrastre sin alterar el archivo de configuración.

---

## M-03: Hotkeys / Atajos de Teclado Globales

### Objetivo

Permitir al usuario asignar **atajos de teclado globales** (hotkeys que funcionan incluso cuando la ventana no tiene el foco) a los botones del Stream Deck, de modo que puedan disparar acciones desde cualquier aplicación sin necesidad de hacer clic en el panel.

### Diseño de Interfaz

Nuevo campo `"hotkey"` en cada botón del `config.json`:

```json
{
  "id": "terminal",
  "label": "Terminal",
  "hotkey": "Ctrl+Alt+T",
  "action": { "type": "exec", "path": "..." }
}
```

Formato del hotkey: combinación de modificadores (`Ctrl`, `Alt`, `Shift`, `Win`) + tecla (letra, número o tecla especial como `F1`-`F12`). Se puede dejar vacío para no asignar hotkey.

En el Editor Visual (M-01), el campo hotkey se editaría con un control especial que **captura la siguiente combinación de teclas presionada** cuando el usuario hace clic en "Grabar atajo".

### Especificación Técnica

#### Archivos a Crear

| Archivo | Responsabilidad |
|:---|:---|
| `src/core/HotkeyManager.h` | Declaración de clase `HotkeyManager` |
| `src/core/HotkeyManager.cpp` | Registro/desregistro de hotkeys globales con `RegisterHotKey` / `UnregisterHotKey` |

#### Archivos a Modificar

| Archivo | Cambio |
|:---|:---|
| `src/core/Types.h` | Añadir `std::wstring hotkey;` a `ButtonItem` |
| `src/core/ConfigLoader.cpp` | Parsear campo `"hotkey"` de cada botón |
| `src/ui/MainWindow.h` | Añadir miembro `HotkeyManager m_hotkeyManager` y manejo de `WM_HOTKEY` |
| `src/ui/MainWindow.cpp` | En `Initialize()`: registrar hotkeys. En `HandleMessage()`: manejar `WM_HOTKEY` para disparar `TriggerButton()`. En `ReloadConfiguration()`: desregistrar y volver a registrar |
| `CMakeLists.txt` | Añadir `src/core/HotkeyManager.cpp` a SOURCES |

#### API Win32 Relevante

```cpp
// Registrar: RegisterHotKey(hwnd, id, MOD_CONTROL | MOD_ALT, 'T')
// Desregistrar: UnregisterHotKey(hwnd, id)
// Recibir: WM_HOTKEY → wParam = id registrado
```

#### Parsing del String de Hotkey

Implementar una función `ParseHotkey(const std::wstring& str, UINT& outModifiers, UINT& outVk)` que convierta strings como `"Ctrl+Alt+T"` en los flags y virtual key codes correspondientes. Mapear las teclas especiales F1-F12, Insert, Delete, Home, End, PgUp, PgDn, flechas.

### Restricciones

- Los hotkeys globales deben desregistrarse al cerrar la aplicación (`WM_DESTROY`).
- Si un hotkey ya está registrado por otra aplicación, `RegisterHotKey` fallará. Registrar el error en el log y marcar el botón con un warning visual (badge `⚠`).
- Límite de 100 hotkeys globales simultáneos (límite del sistema).
- El hotkey global activa el botón del perfil **activo**, no de todos los perfiles.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:**  
> - `src/core/HotkeyManager.h`  
> - `src/core/HotkeyManager.cpp`  
> 
> **Archivos modificados:**  
> - `CMakeLists.txt` (agregado `src/core/HotkeyManager.cpp` a SOURCES)  
> - `src/core/Types.h` (`ButtonItem::hotkey` y flag de runtime `ButtonItem::hotkeyFailed`)  
> - `src/core/ConfigLoader.cpp` (parseo del campo `"hotkey"`)  
> - `src/core/ConfigWriter.cpp` (serialización de `"hotkey"`, omitido si está vacío)  
> - `src/ui/MainWindow.h/.cpp` (miembro `m_hotkeyManager`, método `RegisterHotkeys()`, manejo de `WM_HOTKEY`, re-registro en `Initialize`, `SelectProfile`, `ReloadConfiguration` y tras un drag & drop; desregistro en `WM_DESTROY`)  
> - `src/ui/GridEngine.cpp` (badge de aviso `⚠ HK` en ámbar cuando el hotkey no pudo registrarse)  
> - `src/ui/ConfigDialog.cpp` (campo "Atajo global" con botones `[Grabar]` / `[Quitar]` que capturan la siguiente combinación pulsada)  
> - `assets/config.json` (ejemplo `"hotkey": "Ctrl+Alt+T"` en el botón Terminal)  
> 
> **Notas:**  
> - `HotkeyManager::ParseHotkey` acepta `Ctrl/Control`, `Alt`, `Shift`, `Win/Windows` + una tecla: `A-Z`, `0-9`, `F1-F24`, `Num0-Num9`, `Insert/Ins`, `Delete/Del`, `Home`, `End`, `PgUp/PageUp`, `PgDn/PageDown`, flechas (`Up/Down/Left/Right`), `Space`, `Tab`, `Enter`, `Esc`, `Backspace`, `PrintScreen`, `Pause`, `ScrollLock`, teclas numéricas (`NumAdd`, ...) y multimedia (`MediaPlayPause`, `VolumeUp`, ...). Sin distinción de mayúsculas. `FormatHotkey`/`Normalize` generan la forma canónica (`Ctrl+Alt+Shift+Win+Tecla`).
> - Se registran solo los hotkeys del perfil activo (ids `0x0100 + índiceBotón`, con `MOD_NOREPEAT`); al cambiar de perfil se desregistran y se registran los del nuevo. Límite de 100.
> - Si `RegisterHotKey` falla (combinación ocupada por otra app o duplicada) se escribe en el log, se marca `hotkeyFailed` y la barra de estado muestra cuántos fallaron.
> - Mientras el Editor Visual está abierto se liberan los hotkeys, para poder grabar combinaciones ya asignadas; se vuelven a registrar al cerrarlo.
> - La grabación usa un EDIT de solo lectura con subclase (`SetWindowSubclass`) que responde `DLGC_WANTALLKEYS` para que `IsDialogMessage` no se coma Tab/Enter/Alt. `Esc` cancela.
> - `ReloadConfiguration()` ahora conserva el perfil activo (antes volvía siempre al primero).

---

## M-04: Icono en System Tray con Minimización

### Objetivo

Añadir un **icono en la bandeja del sistema (System Tray / Notification Area)** que permita al usuario minimizar el panel al tray en lugar de cerrarlo, restaurarlo con doble clic, y acceder al menú contextual rápido desde el tray.

### Diseño de Interfaz

1. Al hacer clic en el botón `✕` del header (o al presionar `Alt+F4`), el panel se **oculta** (`ShowWindow(SW_HIDE)`) en lugar de cerrarse, y aparece un icono en el system tray.
2. **Doble clic en el icono del tray:** Restaura la ventana (`ShowWindow(SW_SHOW)` + `SetForegroundWindow`).
3. **Clic derecho en el icono del tray:** Muestra un menú contextual con:
   - "Mostrar panel"
   - "Recargar config.json"
   - Separador
   - "Salir" (cierra realmente la aplicación)
4. Un **tooltip** sobre el icono muestra "Stream Deck Virtual — [nombre del perfil activo]".

### Especificación Técnica

#### Archivos a Modificar

| Archivo | Cambio |
|:---|:---|
| `src/ui/MainWindow.h` | Añadir: `NOTIFYICONDATAW m_trayIcon{}`, `bool m_minimizedToTray = false`, métodos `void AddTrayIcon()`, `void RemoveTrayIcon()`, `void ShowFromTray()`. Constantes: `WM_TRAYICON = WM_APP + 1`, `kTrayIconId = 1` |
| `src/ui/MainWindow.cpp` | En `Initialize()`: llamar `AddTrayIcon()`. En `WM_DESTROY`: llamar `RemoveTrayIcon()`. Cambiar `WM_CLOSE` para ocultar en vez de destruir. Manejar `WM_TRAYICON` para doble clic y menú. |
| `resources/app.rc` | Añadir un recurso de icono (`IDI_TRAYICON ICON "app.ico"`) para el icono del tray |
| `assets/` | Crear un archivo `app.ico` (16×16 + 32×32 + 48×48) |

#### API Win32

```cpp
// Añadir icono: Shell_NotifyIconW(NIM_ADD, &m_trayIcon)
// Modificar tooltip: Shell_NotifyIconW(NIM_MODIFY, &m_trayIcon)
// Eliminar: Shell_NotifyIconW(NIM_DELETE, &m_trayIcon)
// Mensajes: WM_TRAYICON → lParam = WM_LBUTTONDBLCLK o WM_RBUTTONUP
```

### Restricciones

- Si la opción `"minimizeToTray"` no existe en config.json, el comportamiento por defecto es **cerrar** (mantener retrocompatibilidad). Añadir el campo `bool minimizeToTray = false` a `WindowConfig`.
- El icono debe sobrevivir a un crash de `explorer.exe` manejando `RegisterWindowMessageW("TaskbarCreated")` para volver a añadirlo.
- Si se ejecuta una segunda instancia de la app, debe detectar la ventana existente y restaurarla en vez de crear otra (usar mutex con nombre `"StreamDeckVirtualMutex"`).

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:**  
> - `resources/app.ico` (icono multi-tamaño 16/24/32/48 px, DIB de 32 bits con alfa: rejilla 2×2 de teclas de colores sobre fondo oscuro)  
> 
> **Archivos modificados:**  
> - `resources/app.rc` (recurso `IDI_TRAYICON` = 101 → `app.ico`)  
> - `src/core/Types.h` (`WindowConfig::minimizeToTray = false`)  
> - `src/core/ConfigLoader.cpp` / `src/core/ConfigWriter.cpp` (lectura/escritura de `window.minimizeToTray`)  
> - `src/ui/MainWindow.h` (`NOTIFYICONDATAW m_trayIcon`, `m_minimizedToTray`, `WM_TRAYICON = WM_APP + 1`, `kTrayIconId = 1`, métodos `AddTrayIcon`, `RemoveTrayIcon`, `UpdateTrayTooltip`, `ShowFromTray`, `HideToTray`, `ShowTrayMenu`, `ExitApplication`; comandos `CmdShowFromTray`, `CmdHideToTray`; constantes compartidas de clase/mutex/mensaje)  
> - `src/ui/MainWindow.cpp` (icono de clase de ventana, icono de bandeja en `Initialize()`, `WM_CLOSE` oculta si `minimizeToTray`, `WM_TRAYICON` con doble clic → mostrar y clic derecho → menú, `TaskbarCreated`, tooltip con el perfil activo, opción "Ocultar en la bandeja del sistema" en el menú contextual)  
> - `src/main.cpp` (mutex `StreamDeckVirtualMutex`; la segunda instancia envía `StreamDeckVirtual_ShowInstance` a la ventana existente y termina)  
> - `src/ui/ConfigDialog.cpp` (checkbox "Minimizar a la bandeja del sistema al cerrar")  
> - `assets/config.json` (clave `"minimizeToTray": false` de ejemplo)  
> 
> **Notas:**  
> - El icono se colocó en `resources/app.ico` (junto a `app.rc` y `app.manifest`) en lugar de `assets/` para que `windres`/`rc` lo resuelvan sin rutas relativas extra.
> - El icono de bandeja está siempre presente (da acceso rápido al menú); solo el comportamiento de cierre depende de `minimizeToTray`, así que sin esa clave la app sigue cerrándose como antes.
> - "Salir" (menú contextual o de bandeja) cierra de verdad la app mediante `ExitApplication()` (`m_exiting = true` + `DestroyWindow`).
> - La primera vez por sesión que se oculta el panel se muestra un globo informativo (`NIF_INFO`).
> - Los hotkeys globales (M-03) siguen funcionando con el panel oculto en la bandeja.
> - La segunda instancia llama a `AllowSetForegroundWindow` con el PID de la primera para que esta pueda pasar a primer plano.

---

## M-05: Botones Conmutadores (Toggle On/Off)

### Objetivo

Añadir un **nuevo tipo de acción `toggle`** que permite a un botón alternar entre dos estados visuales (encendido/apagado) y ejecutar acciones diferentes según el estado, útil para control de micrófono, activar/desactivar servicios, etc.

### Diseño de Interfaz

Configuración JSON:

```json
{
  "id": "mic-toggle",
  "label": "Micrófono",
  "icon": "🎙️",
  "accent": "emerald",
  "action": {
    "type": "toggle",
    "onAction": {
      "type": "exec",
      "path": "scripts/mic_on.bat",
      "hidden": true
    },
    "offAction": {
      "type": "exec",
      "path": "scripts/mic_off.bat",
      "hidden": true
    },
    "defaultState": "off"
  }
}
```

**Apariencia visual:**
- **Estado ON:** El botón muestra un indicador LED verde brillante en la esquina inferior izquierda y el badge automático `ON`. El borde usa el color de acento con un resplandor sutil.
- **Estado OFF:** El botón muestra un indicador LED rojo apagado y el badge `OFF`. Los colores son más oscuros/apagados.
- Al hacer clic, se alterna el estado y se ejecuta la acción correspondiente.

### Especificación Técnica

#### Archivos a Modificar

| Archivo | Cambio |
|:---|:---|
| `src/core/Types.h` | Añadir `Toggle` a `ActionType`. Crear struct `ToggleAction { ButtonAction onAction; ButtonAction offAction; bool defaultOn = false; }`. Añadir a `ButtonItem`: `ToggleAction toggleAction;`, `bool toggleState = false;` |
| `src/core/ConfigLoader.cpp` | Parsear tipo `"toggle"` con sub-objetos `"onAction"` y `"offAction"` |
| `src/ui/MainWindow.cpp` | En `TriggerButton()`: si tipo es Toggle, alternar `toggleState`, ejecutar la acción correspondiente y persistir el estado |
| `src/ui/GridEngine.cpp` | En `Render()`: si tipo es Toggle, dibujar indicador LED y adaptar colores según `toggleState` |
| `src/core/ConfigWriter.h/.cpp` | Serializar el tipo toggle con sus sub-acciones |

### Restricciones

- El estado toggle (on/off) se persiste en `settings.json` bajo la clave `"toggleStates": {"btn-id": true/false}` para sobrevivir reinicios.
- Si la `onAction` o `offAction` fallan, el botón entra en estado `Error` sin cambiar el toggle state.
- `ConfigLoader::ValidateButtons` debe validar ambas sub-acciones.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/Types.h` (`ActionType::Toggle`, struct `ToggleAction { onAction, offAction, defaultOn }`, `ButtonItem::toggleAction` y `ButtonItem::toggleState`, `WindowSettings::toggleStates`)  
> - `src/core/ConfigLoader.cpp` (helpers `ParseActionType`, `ParseSimpleAction` y `ValidateSimpleAction`; parseo de `"toggle"` con `onAction`/`offAction`/`defaultState`; validación de ambas sub-acciones con prefijo `onAction:`/`offAction:` en el error)  
> - `src/core/ConfigWriter.cpp` (helper `SerializeSimpleAction`; serialización del toggle con sus sub-acciones y `defaultState`)  
> - `src/core/SettingsManager.cpp` (lectura/escritura de `"toggleStates": {"btn-id": bool}` en `settings.json`)  
> - `src/ui/MainWindow.h/.cpp` (`ApplyToggleStates()` en `Initialize` y `ReloadConfiguration`; `TriggerButton()` alterna, ejecuta `onAction`/`offAction` y persiste el estado solo si la acción tuvo éxito)  
> - `src/ui/GridEngine.cpp` (LED inferior izquierdo verde brillante / rojo apagado, badge automático `ON`/`OFF`, borde de acento con resplandor en ON, colores atenuados en OFF, acento por defecto ámbar y glifo de interruptor como fallback; el icono de .exe se extrae de `onAction`)  
> - `src/ui/ConfigDialog.cpp` (4º tipo "Conmutador On/Off (toggle)" con campos "Acción ON", "Acción OFF" + Examinar y checkbox "Estado inicial: encendido")  
> - `assets/config.json` (botón de ejemplo "Modo Foco" en el perfil Sistema & Tools)  
> 
> **Notas:**  
> - Si la sub-acción falla, el botón pasa a estado `Error` y `toggleState` no cambia.
> - Las sub-acciones de un toggle solo pueden ser `exec`, `batch` u `open` (un toggle anidado se marca como inválido).
> - La clave de `toggleStates` es el `id` del botón (según la especificación); si no hay valor guardado se usa `defaultState`.
> - En el Editor Visual el tipo de cada sub-acción se deduce del texto (`.exe/.com` → exec, `.bat/.cmd` → batch, URL/carpeta/otro → open) y los campos Argumentos / Carpeta de trabajo / Ocultar se comparten entre ON y OFF. Para sub-acciones con argumentos distintos, editar `config.json` a mano.
> - Verificado con un test de ida y vuelta Loader → Writer → Loader (JSON idéntico).

---

## M-06: Importar / Exportar Perfiles

### Objetivo

Permitir al usuario **exportar un perfil** (con sus botones, iconos y scripts referenciados) como un archivo `.sdprofile` (ZIP renombrado) e **importar perfiles** de otros usuarios o máquinas.

### Diseño de Interfaz

En el menú contextual del panel (y en el Editor Visual M-01):
- **"Exportar perfil actual..."** → Abre `GetSaveFileNameW` con filtro `*.sdprofile`. Genera un ZIP que contiene:
  - `profile.json` con la definición del perfil (solo el objeto `profile` extraído del config).
  - `icons/` con los archivos de icono referenciados por los botones.
  - `scripts/` con los scripts `.bat` / `.cmd` referenciados (solo rutas relativas).
- **"Importar perfil..."** → Abre `GetOpenFileNameW` con filtro `*.sdprofile`. Extrae el contenido, copia iconos/scripts a las carpetas locales y añade el perfil al array `profiles[]` del `config.json`.

### Especificación Técnica

#### Nuevos Archivos

| Archivo | Responsabilidad |
|:---|:---|
| `src/core/ProfileIO.h` | Declaración de funciones de importación/exportación |
| `src/core/ProfileIO.cpp` | Lógica de empaquetado/desempaquetado usando la API de minizip o ZIP nativo de Windows (`IStorage` / PowerShell como fallback) |

#### Archivos a Modificar

| Archivo | Cambio |
|:---|:---|
| `src/ui/MainWindow.h` | Añadir `CmdExportProfile` y `CmdImportProfile` al enum `MenuCommand` |
| `src/ui/MainWindow.cpp` | Manejar los nuevos comandos de menú |
| `CMakeLists.txt` | Añadir `src/core/ProfileIO.cpp` a SOURCES. Evaluar si añadir minizip como dependencia o usar shell |

### Restricciones

- Los iconos y scripts se copian con rutas relativas; la importación no debe sobrescribir archivos existentes sin confirmación.
- El formato `.sdprofile` es simplemente un archivo ZIP con extensión renombrada.
- Dependencia: requiere que M-01 (`ConfigWriter`) esté implementada para reescribir el config.json tras la importación.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:**  
> - `src/core/ProfileIO.h`  
> - `src/core/ProfileIO.cpp`  
> 
> **Archivos modificados:**  
> - `CMakeLists.txt` (agregado `src/core/ProfileIO.cpp` a SOURCES; sin dependencias nuevas)  
> - `src/core/ConfigWriter.h/.cpp` (helper `SerializeProfile` y nuevo `ConfigWriter::ProfileToJsonString` con el envoltorio `{ "format": "sdprofile", "version": 1, "profile": {...} }`)  
> - `src/core/ConfigLoader.h/.cpp` (helper `ParseProfile` y nuevo `ConfigLoader::ParseProfileJson`, que acepta el envoltorio o un objeto perfil directo)  
> - `src/ui/MainWindow.h/.cpp` (comandos `CmdExportProfile = 2010` y `CmdImportProfile = 2011`, métodos `ExportActiveProfile()` e `ImportProfile()`, entradas "Exportar perfil actual..." / "Importar perfil..." en el menú contextual)  
> - `src/ui/ConfigDialog.cpp` (botones `[Exportar...]` / `[Importar...]` en la pestaña Perfiles, operando sobre la copia de trabajo)  
> 
> **Notas:**  
> - ZIP sin dependencias externas: se usa PowerShell (fallback permitido por la especificación) con `System.IO.Compression.ZipFile` (`CreateFromDirectory` / `ExtractToDirectory`), que, a diferencia de `Compress-Archive`, acepta la extensión `.sdprofile`. El script se pasa con `-EncodedCommand` (UTF-16LE en Base64) para soportar rutas Unicode y con espacios; proceso oculto con timeout de 120 s. .NET protege contra *zip-slip* al extraer.
> - Exportación: se copian a `icons/` los iconos de imagen existentes (`.png/.jpg/.jpeg/.ico/.bmp/.gif`, rutas relativas o absolutas) y a `scripts/` los scripts `.bat/.cmd/.ps1` referenciados con ruta **relativa** (también en sub-acciones de toggles). Las referencias del perfil exportado se reescriben a `icons/<archivo>` / `scripts/<archivo>`. Emojis, ejecutables del sistema y rutas absolutas de programas se dejan tal cual. Nombres repetidos en el paquete se desambiguan con `" (n)"`.
> - Importación: si un archivo ya existe con el mismo contenido se omite; si es diferente se pregunta **Sí** (sobrescribir) / **No** (conservar ambos: el importado se renombra a `nombre (n).ext` y se reescriben sus referencias) / **Cancelar** (aborta la importación). El `id` del perfil se hace único (`id_2`, ...) y el nombre de la pestaña también (`Nombre (2)`).
> - Desde el menú contextual, el perfil importado se escribe en `config.json`, se recarga la configuración y se activa. Desde el Editor Visual se añade a la copia de trabajo y se guarda al pulsar "Guardar Cambios" (los iconos/scripts ya se habrán copiado a la carpeta de la app).
> - Verificado con un test real: exportación del perfil "Dev & Code" (4 iconos + `clean_temp.bat`) e importación en una carpeta limpia y luego repetida sobre la misma carpeta (archivos idénticos omitidos sin preguntar).

---

## M-07: Auto-Inicio con Windows (Registro del Sistema)

### Objetivo

Añadir una opción para que Stream Deck Virtual se **inicie automáticamente al arrancar Windows**, registrándose en la clave de registro `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`.

### Diseño de Interfaz

- Nueva opción en el menú contextual: **"Iniciar con Windows"** (checkbox).
- Nuevo campo en config.json: `"autoStart": true/false` en la sección `window{}`.
- En el Editor Visual (M-01): un checkbox en la pestaña "Apariencia de Ventana".

### Especificación Técnica

#### Archivos a Modificar

| Archivo | Cambio |
|:---|:---|
| `src/core/Types.h` | Añadir `bool autoStart = false;` a `WindowConfig` |
| `src/core/ConfigLoader.cpp` | Parsear `"autoStart"` en la sección `window` |
| `src/ui/MainWindow.h` | Añadir `CmdToggleAutoStart = 2007` y métodos `void ToggleAutoStart()`, `bool IsAutoStartEnabled()` |
| `src/ui/MainWindow.cpp` | Implementar lectura/escritura del registro. Añadir opción al menú contextual |

#### API Win32

```cpp
// Escribir: RegSetValueExW(hKey, L"StreamDeckVirtual", 0, REG_SZ, exePath, ...)
// Leer: RegQueryValueExW(hKey, L"StreamDeckVirtual", ...)
// Eliminar: RegDeleteValueW(hKey, L"StreamDeckVirtual")
// Clave: HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run
```

El valor registrado debe ser la **ruta absoluta completa** al ejecutable `StreamDeckVirtual.exe` (obtenida con `GetModuleFileNameW`).

### Restricciones

- Solo se escribe en `HKEY_CURRENT_USER` (no requiere permisos de administrador).
- Si el ejecutable se mueve de ubicación, la entrada del registro queda obsoleta. Al detectar un path diferente en el registro, actualizarlo automáticamente.
- Depende de M-04 (System Tray) para que el auto-inicio tenga sentido (iniciar minimizado al tray).

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/Types.h` (`WindowConfig::autoStart = false`)  
> - `src/core/ConfigLoader.cpp` / `src/core/ConfigWriter.cpp` (lectura/escritura de `window.autoStart`)  
> - `src/ui/MainWindow.h` (`CmdToggleAutoStart = 2007`, métodos `ToggleAutoStart()`, `IsAutoStartEnabled()`, `SyncAutoStart()`, constante `kStartHiddenArg = L"--tray"`, `Initialize(bool startHidden)`)  
> - `src/ui/MainWindow.cpp` (helpers de registro `ReadAutoStartValue` / `WriteAutoStartValue` / `DeleteAutoStartValue` sobre `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, valor `StreamDeckVirtual`; opción con check "Iniciar con Windows" en el menú contextual y en el menú de la bandeja; arranque oculto en la bandeja con `--tray`)  
> - `src/main.cpp` (detección del argumento `--tray`)  
> - `src/ui/ConfigDialog.cpp` (checkbox "Iniciar con Windows" en la pestaña Apariencia)  
> - `CMakeLists.txt` (enlazado explícito de `advapi32`)  
> - `assets/config.json` (clave `"autoStart": false` de ejemplo)  
> 
> **Notas:**  
> - El valor registrado es `"<ruta absoluta del .exe>" --tray` (ruta obtenida con `GetModuleFileNameW`), de modo que al arrancar con Windows la app queda oculta en la bandeja (M-04) en lugar de mostrar el panel.
> - `window.autoStart` en `config.json` es la fuente de verdad: `SyncAutoStart()` se ejecuta en `Initialize()` y tras cada `ReloadConfiguration()` (incluido el guardado del Editor Visual). Si está activo y el valor del registro difiere (p. ej. el ejecutable se movió), se reescribe; si está desactivado y existe el valor, se elimina.
> - "Iniciar con Windows" en los menús alterna el registro y guarda `autoStart` en `config.json`.
> - Solo se usa `HKEY_CURRENT_USER`: no requiere permisos de administrador.
> - Verificado el arranque oculto con `--tray` (sin ventana visible, icono en bandeja). La escritura real en el registro no se probó automáticamente para no modificar el inicio de Windows del equipo de desarrollo.

---

## M-08: Temas Visuales Completos (paleta por tema)

### Objetivo

Que los temas `obsidian`, `cyber` y `titanium` se distingan claramente. Hasta ahora solo cambiaban el degradado del fondo (casi idéntico entre temas) y el borde de 1 px; cabecera, pestañas, botones, insignias, textos y pie usaban colores fijos.

### Diseño de Interfaz

| Tema | Aspecto |
|:---|:---|
| `obsidian` | Gris muy oscuro neutro, pestaña activa índigo, esquinas redondeadas (14 px). |
| `cyber` | Negro azulado, todo el cromado en cian neón, pestaña activa e insignias magenta, esquinas casi rectas (5 px). |
| `titanium` | Gris metálico claro, botones plateados con bisel brillante, acento azul acero, esquinas de 10 px. |

Los colores semánticos no dependen del tema: verde ejecutando, rojo error, LED de conmutador, acento de cada botón.

### Especificación Técnica

- `struct ThemePalette` (anónima en `GridEngine.cpp`) con todos los colores de la interfaz + `radius` + `winBorderW`.
- `GetTheme(name)` devuelve la paleta; `Render()` sustituye todos los colores fijos por campos de la paleta.
- `DrawTopBevel()` adapta el bisel superior al radio de esquina del tema.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/ui/GridEngine.cpp` | Paleta por tema y uso en todo el renderizado |
| `MANUAL_USUARIO.md` | Descripción actualizada de los temas |

### Restricciones

- Sin cambios en el formato de `config.json` (`window.theme` ya existía).

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/ui/GridEngine.cpp` (`struct ThemePalette`, `MakeObsidian()` / `MakeCyber()` / `MakeTitanium()`, `GetTheme()`, `DrawTopBevel()`; todos los colores fijos de `Render()` sustituidos por la paleta)  
> - `MANUAL_USUARIO.md` (descripción de los temas)  
>
> **Notas:**  
> - Causa del fallo: el tema solo cambiaba el degradado de fondo (valores casi idénticos) y el borde de la ventana; el resto de la interfaz tenía colores fijos.
> - Cada tema define también el radio de esquina de los botones (14 / 5 / 10 px) y el grosor del borde de ventana.
> - Colores semánticos sin cambio: verde ejecutando, rojo error, LED de conmutador, acentos de botón, colores de CPU.
> - Verificado con capturas de pantalla de los tres temas en una copia aislada de la aplicación.
> - El código se incluyó en el commit `c9a8ac7` ("Funcionando v1.1.0"); este registro documenta el cambio.

---

## M-09: Pestañas de Perfil: Emojis y Ancho Adaptativo

### Objetivo

Corregir dos fallos visibles en la cabecera: el emoji del perfil (`💻`) se dibuja como un cuadrado vacío y los nombres largos ("⚡ Sistema & Tools") se parten en dos líneas.

### Diseño de Interfaz

- El icono del perfil se dibuja a color con la fuente *Segoe UI Emoji* y el nombre con *Segoe UI*.
- El ancho de cada pestaña se calcula a partir del texto real; si no caben todas, se reparten el espacio disponible y el nombre se recorta con "…" en una sola línea.

### Especificación Técnica

- `GridEngine::GetProfileTabRect()` mide los textos con `Gdiplus::Graphics::MeasureString` sobre un contexto de pantalla (caché por perfil + ancho de ventana).
- `StringFormatFlagsNoWrap` + `StringTrimmingEllipsisCharacter` en las pestañas.
- Ancho mínimo 48 px y máximo 160 px por pestaña.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/ui/GridEngine.h/.cpp` | Medición de texto, dibujo del emoji separado del nombre |

### Restricciones

- El hit-test de las pestañas debe usar exactamente los mismos rectángulos que el dibujo.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/ui/GridEngine.cpp` (`ComputeTabLayout()` con caché, `NeedsEmojiFont()`, `MeasureText()`; `GetProfileTabRect()` usa el layout medido; dibujo separado de icono y nombre; marca compacta "SD")  
> - `src/ui/MainWindow.h/.cpp` (`SetIsolatedMode()`: en modo aislado no se sincroniza el registro de inicio)  
> - `src/main.cpp` (opción de pruebas `--multi-instance`)  
>
> **Notas:**  
> - El icono del perfil se dibuja con *Segoe UI Emoji* (monocromo: GDI+ no soporta fuentes de color) y el nombre con *Segoe UI*, en una línea con recorte "…".
> - Ancho natural = icono + nombre medidos con `MeasureString` + márgenes, limitado a 48–160 px. Si no caben, la marca pasa a "SD" y el espacio se reparte (las pestañas cortas mantienen su ancho, las largas comparten el resto).
> - La zona disponible termina antes del widget de CPU, o antes del pin si la telemetría está desactivada.
> - El hit-test usa los mismos rectángulos que el dibujo (misma función con caché).
> - `--multi-instance` permite lanzar una copia aislada para pruebas sin cerrar la instancia del usuario; esa copia no toca `HKCU\...\Run`.
> - Verificado con capturas: 2 perfiles (caben completos con marca compacta) y 4 perfiles con nombres largos y telemetría (recorte con "…").

---

## M-10: Variables de Entorno en Rutas y Argumentos

### Objetivo

Permitir `%USERPROFILE%`, `%APPDATA%`, `%LOCALAPPDATA%`, `%TEMP%`, etc. en `path`, `target`, `workDir`, `args` e `icon`, para que los perfiles sean portables entre usuarios y equipos.

### Especificación Técnica

- Nueva función `utils::ExpandEnvVars(const std::wstring&)` basada en `ExpandEnvironmentStringsW`.
- `utils::ResolvePath()` expande variables antes de resolver la ruta relativa.
- `ProcessLauncher::Execute()` expande también `args`.
- La validación (`ConfigLoader::ValidateButtons`) comprueba la ruta ya expandida.
- `config.json` guarda siempre el texto original (sin expandir).

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/utils/StringUtils.h` | `ExpandEnvVars()`, uso en `ResolvePath()` |
| `src/exec/ProcessLauncher.cpp` | Expansión de `args` |

### Restricciones

- Una variable inexistente se deja tal cual (comportamiento estándar de Windows).

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/utils/StringUtils.h` (`ExpandEnvVars()` con `ExpandEnvironmentStringsW`; `ResolvePath()` expande antes de resolver)  
> - `src/exec/ProcessLauncher.cpp` (expansión de `args` en exec / batch / open)  
> - `src/core/ProfileIO.cpp` (`IsRelativePath()`: las rutas con `%VAR%` no se empaquetan, ya son portables)  
>
> **Notas:**  
> - Como `ResolvePath()` es el punto común, la expansión aplica a `path`, `workDir`, `icon`, `target` (no URL) y a la validación al cargar.
> - Las URLs (`https://…`, `ms-settings:`…) no se expanden, para no alterar secuencias `%20`.
> - `config.json` conserva el texto original con las variables.
> - Verificado con un programa de prueba: `%USERPROFILE%\x.exe`, `%APPDATA%`, `%TEMP%` en argumentos, variable inexistente (se mantiene) y URL con `%20` (sin cambios).

---

## M-11: `hidden` por Defecto Según el Tipo de Acción

### Objetivo

Hoy `hidden` vale `true` si se omite, de modo que un `exec` sin `hidden` abre los programas sin ventana. Es el error de configuración más común.

### Especificación Técnica

- Valor por defecto: `exec` → `false`; `batch` → `true` (los scripts suelen ejecutarse en silencio).
- `ConfigLoader::ParseSimpleAction()` aplica el valor por defecto según el tipo.
- `ConfigWriter` escribe **siempre** `hidden` en acciones `exec`/`batch`, para que el archivo sea explícito y no dependa de valores por defecto.
- El Editor Visual, al crear un botón nuevo, aplica el mismo criterio al cambiar el tipo de acción.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/core/ConfigLoader.cpp` | Valor por defecto según tipo |
| `src/core/ConfigWriter.cpp` | Escritura explícita de `hidden` |

### Restricciones

- Compatibilidad: los `exec` guardados antes por el Editor Visual con `hidden: true` omitían el campo; tras este cambio se abrirán con ventana. Se documenta en el manual.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/ConfigLoader.cpp` (`ParseSimpleAction()`: `hidden` por defecto `false` en `exec`, `true` en `batch`)  
> - `src/core/ConfigWriter.cpp` (`hidden` siempre explícito en acciones `exec` / `batch`)  
> - `src/ui/ConfigDialog.cpp` (al cambiar el tipo de acción a programa/script se sugiere la casilla "Ocultar ventana" acorde)  
>
> **Notas:**  
> - Verificado con un programa de prueba (Loader → Writer): `exec` sin `hidden` → `false`, `batch` sin `hidden` → `true`, `exec` con `hidden: true` explícito se respeta, y el JSON escrito incluye siempre el campo.
> - Compatibilidad: los `exec` que el Editor Visual guardó antes con `hidden: true` omitían el campo y ahora se abrirán con ventana. `assets/config.json` ya declaraba `hidden` en todos sus botones.

---

## M-12: Rotación de streamdeck.log

### Objetivo

El log crece indefinidamente (el README promete rotación pero no existe). Limitar su tamaño.

### Especificación Técnica

- Antes de escribir, si `streamdeck.log` supera **1 MB**, se renombra a `streamdeck.log.1` (sustituyendo el anterior) y se empieza uno nuevo.
- La comprobación se hace con `GetFileAttributesExW` dentro del mutex del logger.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/core/Logger.h/.cpp` | Rotación por tamaño |

### Restricciones

- Como máximo 2 archivos (≈ 2 MB en disco).

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/Logger.h` (`kMaxLogBytes = 1 MB`, `RotateIfNeeded()`)  
> - `src/core/Logger.cpp` (antes de cada escritura: si el log supera 1 MB se renombra a `streamdeck.log.1` con `MoveFileExW(MOVEFILE_REPLACE_EXISTING)`)  
>
> **Notas:**  
> - La comprobación se hace dentro del mutex del logger, así que es segura con los hilos de ejecución de acciones.
> - Máximo ≈ 2 MB en disco (log actual + uno anterior).
> - Verificado con un programa de prueba que escribe ≈ 2,5 MB: queda `rot.log` < 1 MB y `rot.log.1` ≈ 1 MB.
> - El README ya mencionaba la rotación; ahora es real.

---

## M-13: Posición de Ventana Válida en Multi-Monitor

### Objetivo

Si se desconecta un monitor, el panel se restaura en coordenadas que ya no existen y queda invisible.

### Especificación Técnica

- En `Initialize()`, comprobar la posición guardada con `MonitorFromRect(..., MONITOR_DEFAULTTONULL)`. Si no hay monitor, centrar en el monitor principal.
- Además, si el panel queda parcialmente fuera del área de trabajo (`MONITORINFO::rcWork`), desplazarlo hacia dentro.
- En `WM_DISPLAYCHANGE` repetir la comprobación.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/ui/MainWindow.h/.cpp` | `EnsureWindowOnScreen()` |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/ui/MainWindow.h` (`EnsureWindowOnScreen()`)  
> - `src/ui/MainWindow.cpp` (`FitToWorkArea()`; uso en `Initialize()`, en `ApplyWindowLayout()` y en `WM_DISPLAYCHANGE`)  
>
> **Notas:**  
> - `SettingsManager` ya descartaba posiciones fuera del escritorio virtual completo; esta mejora cubre los casos restantes: panel parcialmente fuera del área de trabajo, huecos entre monitores de distinto tamaño y cambios de resolución en caliente.
> - Sin monitor bajo el rectángulo (`MonitorFromRect(..., MONITOR_DEFAULTTONULL)`) → centrado en el monitor principal; con monitor → se ajusta al `rcWork` (respeta la barra de tareas).
> - Tras recolocar se guarda la nueva posición en `settings.json`.
> - Verificado en una copia aislada: (-5000,-5000) y (1800,300) → centrado; (1200,600) en pantalla 1366×738 → (906,456), justo dentro del área de trabajo.

---

## M-14: Escalado DPI Completo (Per-Monitor V2)

### Objetivo

Con escalado de Windows al 125–200 %, los botones (`buttonSize` en píxeles físicos) quedan pequeños y desproporcionados respecto al texto.

### Especificación Técnica

- Todas las medidas de `config.json` pasan a ser **píxeles lógicos a 96 DPI**.
- Factor `scale = GetDpiForWindow(hwnd) / 96.0`.
- `GridEngine::Render()` aplica `Graphics::ScaleTransform(scale, scale)`: el dibujo sigue en coordenadas lógicas. Las fuentes pasan a `UnitPixel` para no escalar dos veces.
- `MainWindow` convierte las coordenadas del ratón a lógicas (`pt / scale`) antes de cualquier hit-test, y el tamaño de la ventana se calcula multiplicando por `scale`.
- `WM_DPICHANGED`: recalcular la escala y aplicar el rectángulo sugerido por Windows.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/ui/GridEngine.h/.cpp` | Parámetro de escala, fuentes en píxeles |
| `src/ui/MainWindow.h/.cpp` | `m_dpiScale`, conversión de coordenadas, `WM_DPICHANGED` |

### Restricciones

- A 100 % el resultado debe ser idéntico al actual.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/Types.h` (`WindowConfig::uiScale = 1.0`)  
> - `src/core/ConfigLoader.cpp` / `ConfigWriter.cpp` (`window.uiScale`, rango 0.75 – 2.0)  
> - `src/ui/GridEngine.cpp` (`Render()` dibuja en coordenadas lógicas con `ScaleTransform(físico/lógico)`; fuentes en `UnitPixel` equivalentes a los puntos anteriores a 96 DPI)  
> - `src/ui/MainWindow.h/.cpp` (`m_scale`, `UpdateDpiScale()`, `PhysicalWindowSize()`, `ToLogical()`, `LogicalWidth()`; conversión del ratón en `WM_NCHITTEST`, `WM_MOUSEMOVE`, `WM_LBUTTONDOWN/UP`; `WM_DPICHANGED`; tamaño físico al crear la ventana y en `ApplyWindowLayout()`)  
> - `src/ui/ConfigDialog.cpp` (control "Escala interfaz" 75 – 200 % en la pestaña Apariencia)  
>
> **Notas:**  
> - Coordenadas lógicas = las de `config.json` (96 DPI). Escala física = `DPI/96 × uiScale`.
> - `ToLogical()` usa exactamente la proporción de la `ScaleTransform` (cliente físico / tamaño lógico), así que dibujo y hit-test coinciden sin errores de redondeo.
> - Se añadió `window.uiScale` (no estaba en la especificación): zoom manual para pantallas grandes o pequeñas, y permite comprobar el escalado en un monitor al 100 %.
> - Al pasar a un monitor con otro DPI (`WM_DPICHANGED`) se usa la posición sugerida por Windows y el tamaño se recalcula.
> - Verificado con capturas: 100 % idéntico al aspecto anterior (460×282); 150 % → 690×423 con texto nítido; un clic simulado en la pestaña 2 a 150 % cambia de perfil correctamente.

---

## M-15: Acción "Enviar Teclas" (keys)

### Objetivo

Nuevo tipo de acción que simula pulsaciones de teclado en la aplicación activa: silenciar Teams/Zoom, controlar OBS, atajos de edición o escribir texto predefinido.

### Diseño de Interfaz

```json
"action": { "type": "keys", "keys": "Ctrl+Shift+M" }
"action": { "type": "keys", "keys": "Ctrl+C, Alt+Tab, Ctrl+V" }
"action": { "type": "keys", "text": "Un saludo,\nEl equipo" }
```

- `keys`: una o varias combinaciones separadas por comas (misma sintaxis que los hotkeys de M-03), pulsadas en orden.
- `text`: texto literal que se escribe carácter a carácter (Unicode). Si existen ambos, primero `keys` y después `text`.
- Editor Visual: tipo "Enviar teclas (keys)"; el campo de ruta pasa a ser "Teclas o texto". Un texto que no sea una secuencia de teclas válida se guarda como `text`.

### Especificación Técnica

- Nuevo módulo `src/exec/KeySender.h/.cpp`: `ParseKeySequence()`, `SendKeySequence()`, `SendText()` con `SendInput` (`KEYEVENTF_UNICODE` para texto, `KEYEVENTF_EXTENDEDKEY` para flechas/navegación).
- **Foco:** al pulsar el botón con el ratón el panel se activa, así que las teclas irían al panel. `MainWindow` registra la última ventana externa en primer plano con `SetWinEventHook(EVENT_SYSTEM_FOREGROUND)` y, antes de enviar, la reactiva con `SetForegroundWindow`.
- **Hotkeys:** si la acción se dispara con un atajo global, se espera (máx. 1 s) a que el usuario suelte los modificadores físicos (`GetAsyncKeyState`) para que no se mezclen.
- El envío se hace en un hilo de trabajo para no bloquear la interfaz.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/exec/KeySender.h/.cpp` | **Nuevo** |
| `src/core/Types.h` | `ActionType::Keys`, campos `keys`, `text` en `ButtonAction` |
| `src/core/ConfigLoader.cpp`, `ConfigWriter.cpp` | Lectura/escritura/validación |
| `src/exec/ProcessLauncher.cpp` | Despacho del tipo `keys` |
| `src/ui/MainWindow.cpp` | Seguimiento de la ventana activa |
| `src/ui/ConfigDialog.cpp`, `GridEngine.cpp` | Editor y glifo de respaldo (teclado) |

### Restricciones

- Windows no permite enviar teclas a aplicaciones con más privilegios (UIPI) salvo que Stream Deck Virtual también se ejecute como administrador.
- Las sub-acciones de un conmutador pueden ser de tipo `keys`.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:**  
> - `src/exec/KeySender.h/.cpp` (`ParseKeySequence()`, `SendKeySequence()`, `SendText()`, `WaitForModifiersReleased()`, `RestoreForeground()`)  
> - `src/exec/ActionRunner.h/.cpp` (`Run()` síncrono, `RunAsync()` en hilo de trabajo con COM inicializado, `ActionResult` + mensaje `WM_APP + 2`)  
>
> **Archivos modificados:**  
> - `src/core/Types.h` (`ActionType::Keys`, campos `keys` / `text` en `ButtonAction`)  
> - `src/core/ConfigLoader.cpp` / `ConfigWriter.cpp` (tipo `keys`, validación de la secuencia)  
> - `src/ui/MainWindow.h/.cpp` (`SetWinEventHook(EVENT_SYSTEM_FOREGROUND)` → `m_lastExternalForeground`; `RunButtonAction()`, `KeysTargetWindow()`, `OnActionResult()`; `TriggerButton(index, fromHotkey)`)  
> - `src/ui/GridEngine.cpp` (glifo de teclado y acento naranja por defecto)  
> - `src/ui/ConfigDialog.cpp` (tipo "Enviar teclas (keys)"; un texto que es una secuencia válida se guarda en `keys`, cualquier otro en `text`; campos sin uso desactivados; los conmutadores aceptan secuencias como acción ON/OFF)  
> - `CMakeLists.txt` (nuevas fuentes)  
> - `assets/config.json` (ejemplo "Recorte" → `Win+Shift+S`)  
>
> **Notas:**  
> - Foco: el hook `WINEVENT_SKIPOWNPROCESS` registra la última ventana de otra aplicación; al pulsar con el ratón se le devuelve el foco antes de inyectar. Por hotkey se usa la ventana activa y se espera (máx. 1 s) a que el usuario suelte los modificadores.
> - Las teclas se envían con VK + scan code (`MapVirtualKeyW`) y `KEYEVENTF_EXTENDEDKEY` en navegación/multimedia; el texto con `KEYEVENTF_UNICODE` (`\n` → Enter, `\t` → Tab).
> - Si la acción falla en el hilo de trabajo, `OnActionResult()` marca el botón en rojo y muestra el error en el pie (se descarta si la configuración cambió entretanto).
> - Verificado: parser (válidas, inválidas, mayúsculas/espacios, texto libre); envío directo a un Bloc de notas (texto con ñ, €, salto de línea; `Home`, `Shift+Home`, `Ctrl+Home`, `Ctrl+Shift+Home`, `Ctrl+Z`); y prueba de extremo a extremo: clic simulado en un botón `keys` de una copia aislada → el texto aparece en el Bloc de notas que tenía el foco.
> - Nota de localización: en el Bloc de notas en español `Ctrl+A` es "Abrir" (seleccionar todo es `Ctrl+E`); los atajos de cada aplicación dependen de su idioma.

---

## M-16: Multi-Acción / Macros (multi)

### Objetivo

Un botón que ejecuta varias acciones en secuencia, con pausas opcionales.

### Diseño de Interfaz

```json
"action": {
  "type": "multi",
  "steps": [
    { "type": "exec", "path": "C:\\...\\Code.exe", "hidden": false },
    { "type": "open", "target": "https://github.com", "delayMs": 500 },
    { "type": "keys", "keys": "Win+Up", "delayMs": 1500 }
  ],
  "stopOnError": true
}
```

- `delayMs` (0–60000): espera **antes** de ese paso.
- `stopOnError` (por defecto `true`): si un paso falla, no se ejecutan los siguientes.
- Editor Visual: tipo "Multi-acción (multi)". Muestra un resumen de los pasos (solo lectura) y conserva los pasos al guardar; se editan en `config.json`.

### Especificación Técnica

- `Types.h`: `ActionType::Multi`, `struct MultiStep { ButtonAction action; int delayMs; }`, `std::vector<MultiStep> steps` y `bool stopOnError` en `ButtonItem`.
- Los pasos pueden ser `exec`, `batch`, `open` o `keys` (no `toggle` ni `multi`).
- Ejecución en un hilo de trabajo; el resultado final se notifica a la ventana con `PostMessage` (`WM_APP + 2`) para mostrar error en el botón y en el pie.
- Validación de cada paso con prefijo `Paso N: `.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/core/Types.h`, `ConfigLoader.cpp`, `ConfigWriter.cpp` | Tipo y (de)serialización |
| `src/ui/MainWindow.cpp` | Ejecución asíncrona y resultado |
| `src/ui/ConfigDialog.cpp`, `GridEngine.cpp` | Editor (resumen) y glifo |
| `src/core/ProfileIO.cpp` | Empaquetar iconos/scripts de los pasos al exportar |

### Restricciones

- Mientras la macro se ejecuta, el botón muestra el estado "ejecutando" y no acepta nuevas pulsaciones.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/Types.h` (`ActionType::Multi`, `struct MultiStep`, `ButtonItem::steps`, `stopOnError`, `running`)  
> - `src/exec/ActionRunner.h` (`RunStep` pasa a ser alias de `MultiStep`)  
> - `src/core/ConfigLoader.cpp` / `ConfigWriter.cpp` (tipo `multi`, `steps[]` con `delayMs` 0 – 60000, `stopOnError`; validación por paso con prefijo `Paso N:`)  
> - `src/ui/MainWindow.cpp` (ejecución con `ActionRunner::RunAsync`; el botón queda en estado de ejecución mientras `running`; resultado y error en `OnActionResult()`)  
> - `src/ui/GridEngine.cpp` (glifo de lista, acento púrpura, insignia automática `×N`, icono del primer paso)  
> - `src/ui/ConfigDialog.cpp` (tipo "Multi-acción / macro"; resumen de pasos de solo lectura; convertir un botón en macro usa su acción actual como primer paso)  
> - `src/core/ProfileIO.cpp` (exportar/importar scripts referenciados por los pasos)  
> - `assets/config.json` (ejemplo "Jornada": GitHub + Bloc de notas)  
>
> **Notas:**  
> - Los pasos se ejecutan en orden en un hilo de trabajo; `delayMs` es la espera previa a cada paso. Los pasos `keys` reutilizan el destino de foco de M-15.
> - Mientras la macro está en curso el botón repite la animación de ejecución y no acepta nuevas pulsaciones.
> - Verificado de extremo a extremo con un Bloc de notas: macro `keys "Uno"` → `open` inexistente → `keys "Dos"`. Con `stopOnError: true` el resultado es "Uno" y el log registra "Paso 2: Win32 Error 2…"; con `false` es "UnoDos".

---

## M-17: Atajo Global para Mostrar/Ocultar el Panel

### Objetivo

Mostrar u ocultar el panel desde cualquier aplicación con un atajo de teclado.

### Diseño de Interfaz

- `"window": { "toggleHotkey": "Ctrl+Alt+S" }` (vacío = desactivado).
- Si el panel está oculto o detrás de otras ventanas, el atajo lo muestra y lo trae al frente; si está visible y en primer plano, lo oculta en la bandeja.
- Editor Visual, pestaña 1: campo "Atajo mostrar/ocultar panel" con **[Grabar]** / **[Quitar]**.

### Especificación Técnica

- Id de hotkey reservado `0x00FF` (fuera del rango de botones `0x0100+`).
- Se registra en `RegisterHotkeys()` junto con los del perfil, y se libera mientras el editor está abierto.
- Si no se puede registrar, aviso en el pie y en el log.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/core/Types.h`, `ConfigLoader.cpp`, `ConfigWriter.cpp` | `window.toggleHotkey` |
| `src/core/HotkeyManager.h/.cpp` | Registro del atajo del panel |
| `src/ui/MainWindow.cpp` | `TogglePanelVisibility()` |
| `src/ui/ConfigDialog.cpp` | Campo de captura reutilizando la grabación de M-03 |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/Types.h`, `ConfigLoader.cpp`, `ConfigWriter.cpp` (`window.toggleHotkey`)  
> - `src/core/HotkeyManager.h/.cpp` (`kPanelHotkeyId = 0x00FF`, `RegisterPanelHotkey()`; `UnregisterAll()` también libera el del panel)  
> - `src/ui/MainWindow.h/.cpp` (`TogglePanelVisibility()`; `RegisterHotkeys()` registra el atajo del panel y avisa en el pie si falla; `WM_HOTKEY` distingue el id del panel)  
> - `src/ui/ConfigDialog.cpp` (campo "Atajo mostrar / ocultar panel" con [Grabar] / [Quitar] en la pestaña Apariencia; la grabación de atajos se generalizó a cualquier campo: `recEdit` / `recButton`)  
> - `assets/config.json` (claves `uiScale` y `toggleHotkey` vacías como referencia)  
>
> **Notas:**  
> - Comportamiento: si el panel está oculto, en la bandeja o detrás de otra ventana, el atajo lo muestra al frente; si ya está visible y activo, lo oculta en la bandeja.
> - Mientras el Editor Visual está abierto el atajo se libera, igual que los de los botones (permite volver a grabarlo).
> - Verificado con pulsaciones reales simuladas (`Ctrl+Alt+F9`) sobre una copia aislada: visible → oculto → visible y al frente; el log registra "Atajo del panel registrado".

---

## M-18: Recarga Automática de config.json

### Objetivo

Aplicar los cambios de `config.json` al guardarlo en cualquier editor de texto, sin pulsar "Recargar".

### Especificación Técnica

- Temporizador de 1 s que compara la fecha de modificación de `config.json` (`GetFileAttributesExW`).
- Si cambió, espera a que el archivo esté estable (dos lecturas iguales) y recarga.
- Las escrituras propias (Editor Visual, reordenar, importar) actualizan la fecha conocida para no provocar una recarga extra.
- En recarga automática, un error de sintaxis **no** abre un cuadro de diálogo: se muestra en el pie (`⚠ config.json tiene errores: ...`) y se mantiene la configuración anterior.
- No se recarga mientras el Editor Visual está abierto o hay un arrastre en curso.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/ui/MainWindow.h/.cpp` | Temporizador, `ReloadConfiguration(bool silent)` |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/ui/MainWindow.h` (`kConfigWatchTimerId`, `ReloadConfiguration(bool silent)`, `CheckConfigFileChanged()`, `ReadConfigStamp()`, `MarkConfigWritten()`, `m_editorOpen`, `m_configStamp`, `m_pendingStamp`)  
> - `src/ui/MainWindow.cpp` (temporizador de 1 s; recarga silenciosa; escrituras propias marcan la nueva versión: auto-inicio, reordenar, importar, recargas)  
> - `src/ui/GridEngine.cpp` (el mensaje de estado del pie va siempre en una línea con "…")  
>
> **Notas:**  
> - La "versión" del archivo combina la fecha de última escritura y el tamaño (`GetFileAttributesExW`). Un cambio se aplica cuando se observa igual en dos ticks consecutivos, para no leer un archivo a medio guardar.
> - En recarga automática un error de sintaxis no abre diálogo: se mantiene la configuración anterior y el pie muestra "⚠ Error en config.json, se mantiene la anterior: line X, column Y…". No se reintenta hasta el siguiente cambio del archivo.
> - No se recarga con el Editor Visual abierto (su bucle modal también procesa los temporizadores) ni durante un arrastre.
> - Verificado en una copia aislada: editar la etiqueta y el tema desde fuera se aplica en ~2 s; escribir un JSON roto muestra el aviso y conserva el panel.

---

## M-19: Editar un Botón desde su Menú Contextual

### Objetivo

Clic derecho sobre un botón → **"Editar «Etiqueta»..."** abre el Editor Visual directamente en ese botón. Sobre un hueco vacío → **"Añadir botón aquí..."**.

### Especificación Técnica

- `ConfigDialog::Show()` recibe opciones de apertura: pestaña inicial, perfil y botón a seleccionar, y si debe crear un botón nuevo.
- `OnRButtonUp()` hace hit-test del botón bajo el cursor y añade las entradas al principio del menú.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/ui/ConfigDialog.h/.cpp` | `struct ConfigDialogOptions` |
| `src/ui/MainWindow.h/.cpp` | Entradas de menú y comandos `CmdEditButton`, `CmdAddButtonHere` |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/ui/ConfigDialog.h` (`struct ConfigDialogOptions`: pestaña inicial, perfil, botón, crear botón nuevo; parámetro opcional en `Show()`)  
> - `src/ui/ConfigDialog.cpp` (preselección al abrir; foco en "Etiqueta"; `MakeNewButton()` compartido con "+ Añadir")  
> - `src/ui/MainWindow.h/.cpp` (`CmdEditButton = 2012`, `CmdAddButtonHere = 2013`, `m_contextButtonIndex`, `OpenConfigEditor()`; el menú contextual añade "✎ Editar «Etiqueta»..." o "+ Añadir botón aquí..." según lo que haya bajo el cursor)  
>
> **Notas:**  
> - El hit-test del clic derecho usa coordenadas lógicas (M-14) y la capacidad completa de la rejilla, para distinguir botones de huecos vacíos.
> - Corrección incluida: el botón nuevo usaba `notepad.exe` relativo (se resolvía contra la carpeta de la app y salía inválido); ahora usa `%WINDIR%\System32\notepad.exe`.
> - Verificado con clic derecho simulado + teclado: sobre "Limpiar Temp" el editor se abre en la pestaña Botones con ese botón seleccionado; sobre un hueco vacío se crea y selecciona "Nuevo Botón".

---

## M-20: Crear Botones Arrastrando Archivos desde el Explorador

### Objetivo

Soltar archivos, accesos directos o carpetas sobre el panel para crear botones automáticamente.

### Diseño de Interfaz

| Elemento soltado | Botón creado |
|:---|:---|
| `.exe` / `.com` | `exec` con `hidden: false`; el icono se extrae del ejecutable |
| `.bat` / `.cmd` | `batch` con `hidden: false` |
| `.lnk`, `.url`, carpetas, documentos | `open` |

- Etiqueta = nombre del archivo sin extensión. Si se sueltan varios, se crea uno por archivo.
- Los botones se añaden al final del perfil activo; si no hay huecos libres se avisa (o se crea en una página nueva si M-24 está implementada).
- Se guarda en `config.json` y se muestra `✓ N botón(es) creado(s)` en el pie.

### Especificación Técnica

- `DragAcceptFiles(hwnd, TRUE)` + `WM_DROPFILES` (`DragQueryFileW`).
- Ids únicos `drop_<n>`.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/ui/MainWindow.h/.cpp` | `OnDropFiles()` |

### Restricciones

- Si la app se ejecuta como administrador, Windows bloquea el arrastre desde un Explorador sin privilegios (UIPI).

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:**  
> - `src/core/ButtonFactory.h/.cpp` (`FromPath()`: ruta → botón con tipo, etiqueta, insignia, icono e id único `drop_<n>`)  
>
> **Archivos modificados:**  
> - `src/ui/MainWindow.h/.cpp` (`DragAcceptFiles`, `ChangeWindowMessageFilterEx` para permitir el arrastre si la app está elevada, `WM_DROPFILES` → `OnDropFiles()`: añade los botones al perfil activo, guarda, recarga y muestra la última página)  
> - `CMakeLists.txt` (nueva fuente)  
>
> **Notas:**  
> - `.exe`/`.com` → `exec` visible (icono extraído del ejecutable); `.bat`/`.cmd` → `batch` visible; accesos directos, `.url`, carpetas, unidades y documentos → `open` con el icono que les asigna Windows.
> - Insignia automática: `APP`, la extensión en mayúsculas o `DIR`.
> - Con M-24, si la rejilla está llena los botones nuevos pasan a una página nueva y el panel salta a ella.
> - La lógica se separó en `ButtonFactory` (núcleo) para poder probarla sin interfaz. Verificado con rutas reales (exe, bat, carpeta, documento, unidad `C:\`) y renderizando el `config.json` resultante en una copia aislada. El arrastre real desde el Explorador no se automatizó (requiere mover el ratón del usuario); conviene comprobarlo a mano.

---

## M-21: Control de Audio (volumen y silencio)

### Objetivo

Nuevo tipo de acción `audio` para controlar el volumen del sistema y el micrófono, con el estado real reflejado en el botón.

### Diseño de Interfaz

```json
"action": { "type": "audio", "command": "mute" }
"action": { "type": "audio", "command": "volumeUp", "step": 5 }
```

| `command` | Efecto | Indicador en el botón |
|:---|:---|:---|
| `mute` | Silencia/activa la salida | LED + insignia `MUTE` / volumen actual |
| `micMute` | Silencia/activa el micrófono predeterminado | LED + insignia `MIC OFF` / `MIC` |
| `volumeUp` / `volumeDown` | Sube/baja `step` % (1–50, por defecto 5) | Insignia con el volumen actual |
| `volumeSet` | Fija el volumen a `level` % | Insignia con el volumen actual |

### Especificación Técnica

- Nuevo módulo `src/exec/AudioController.h/.cpp` con Core Audio (`IMMDeviceEnumerator`, `IAudioEndpointVolume`), dispositivo predeterminado `eRender` / `eCapture`, rol `eMultimedia` / `eCommunications`.
- El estado se refresca con el temporizador de estadísticas (2 s) e inmediatamente tras cada acción.
- Editor Visual: tipo "Control de audio (audio)" con desplegable de comando.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/exec/AudioController.h/.cpp` | **Nuevo** |
| `src/core/Types.h`, `ConfigLoader.cpp`, `ConfigWriter.cpp` | Tipo `audio` |
| `src/ui/MainWindow.cpp`, `GridEngine.cpp`, `ConfigDialog.cpp` | Ejecución, indicadores y editor |
| `CMakeLists.txt` | Enlazar `uuid` |

### Restricciones

- Cambiar el dispositivo de salida predeterminado requiere API no documentada: fuera de alcance.

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:**  
> - `src/exec/AudioController.h/.cpp` (`Query()`, `Execute()`, `IsValidCommand()` con `IMMDeviceEnumerator` + `IAudioEndpointVolume`)  
>
> **Archivos modificados:**  
> - `src/core/Types.h` (`ActionType::Audio`, `audioCommand`, `audioStep`, `audioLevel`)  
> - `src/core/ConfigLoader.cpp` / `ConfigWriter.cpp` (tipo `audio` con `command`, `step` 1 – 50 y `level` 0 – 100; validación del comando)  
> - `src/exec/ActionRunner.cpp` (despacho de `audio`; también válido como paso de macro o acción de conmutador)  
> - `src/ui/GridEngine.h/.cpp` (estado de audio en `RenderContext`; insignia automática con el volumen, `MUTE`, `MIC` / `MIC OFF`; LED en `mute` / `micMute`; glifo de altavoz; acento cian)  
> - `src/ui/MainWindow.h/.cpp` (`RefreshAudioState()` en el temporizador de 2 s, al cambiar de perfil y justo después de cada acción de audio; las acciones síncronas pasan por `ActionRunner::Run`)  
> - `src/ui/ConfigDialog.cpp` (tipo "Control de audio"; desplegable de comandos en lugar de la ruta; "Paso o nivel (%)" reutiliza el campo de argumentos)  
> - `CMakeLists.txt` (nueva fuente)  
>
> **Notas:**  
> - Salida: dispositivo predeterminado `eRender` / `eMultimedia`; micrófono: `eCapture` / `eCommunications`.
> - Los GUID de Core Audio se definen localmente: no hace falta enlazar `uuid` (la especificación lo preveía).
> - El estado solo se consulta si el perfil activo tiene botones de audio.
> - Cambiar el dispositivo de salida predeterminado queda fuera de alcance (API no documentada), como indicaba la especificación.
> - Verificado contra el sistema real, restaurando el estado al final: `volumeUp` 3 % → 8 %, `volumeSet` → 3 %, `mute` ×2 → vuelve a sin silencio; comando inválido rechazado. Capturas del panel (volumen, MIC, LED) y del editor con el desplegable.

---

## M-22: Cambio Automático de Perfil por Aplicación Activa

### Objetivo

Activar un perfil automáticamente al pasar a cierta aplicación (por ejemplo "Código" al enfocar VS Code).

### Diseño de Interfaz

```json
{ "id": "dev", "name": "Dev & Code", "autoSwitch": ["Code.exe", "WindowsTerminal.exe"], ... }
```

- Se compara el nombre del ejecutable de la ventana en primer plano (sin distinguir mayúsculas).
- Si ninguna regla coincide, se mantiene el perfil actual.
- `window.autoSwitchProfiles` (por defecto `true`) permite desactivar la función globalmente.
- Editor Visual, pestaña Perfiles: campo "Apps que activan este perfil (separadas por comas)".

### Especificación Técnica

- Reutiliza el `SetWinEventHook(EVENT_SYSTEM_FOREGROUND)` de M-15.
- Nombre del proceso con `OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION)` + `QueryFullProcessImageNameW`.
- Se ignoran las ventanas del propio proceso.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/core/Types.h`, `ConfigLoader.cpp`, `ConfigWriter.cpp` | `autoSwitch`, `window.autoSwitchProfiles` |
| `src/ui/MainWindow.cpp`, `ConfigDialog.cpp` | Lógica y editor |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/Types.h` (`Profile::autoSwitch`, `WindowConfig::autoSwitchProfiles = true`)  
> - `src/core/ConfigLoader.cpp` / `ConfigWriter.cpp` (lista `autoSwitch` por perfil y `window.autoSwitchProfiles`)  
> - `src/ui/MainWindow.h/.cpp` (`AutoSwitchProfileFor()`, llamado desde `OnForegroundChanged()`: nombre del ejecutable con `QueryFullProcessImageNameW` y comparación sin distinguir mayúsculas)  
> - `src/ui/ConfigDialog.cpp` (campo "Apps que activan este perfil" en la pestaña Perfiles; casilla "Cambiar de perfil según la aplicación activa" en Apariencia)  
>
> **Notas:**  
> - Reutiliza el hook `EVENT_SYSTEM_FOREGROUND` de M-15 (que ya ignora las ventanas propias), así que no añade coste cuando no hay reglas: si ningún perfil tiene `autoSwitch`, no se abre ningún proceso.
> - Sin coincidencia se mantiene el perfil actual. No se cambia de perfil con el editor abierto, durante un arrastre o con una confirmación pendiente.
> - Verificado en una copia aislada con `autoSwitch: ["notepad.exe"]` en "Sistema & Tools": al dar el foco a un Bloc de notas el panel cambia a ese perfil, el pie lo indica y el log registra el cambio.

---

## M-23: Confirmación Opcional antes de Ejecutar

### Objetivo

Evitar ejecuciones accidentales de botones peligrosos (apagar, borrar, scripts destructivos).

### Diseño de Interfaz

- Campo `"confirm": true` en el botón.
- Antes de ejecutar (clic o atajo) aparece: *"¿Ejecutar «Etiqueta»?"* con **Sí / No** (No por defecto).
- Insignia por defecto `⚠` si el botón no tiene otra.
- Editor Visual: casilla "Pedir confirmación".

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/core/Types.h`, `ConfigLoader.cpp`, `ConfigWriter.cpp` | Campo `confirm` |
| `src/ui/MainWindow.cpp`, `ConfigDialog.cpp` | Diálogo y casilla |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/Types.h`, `ConfigLoader.cpp`, `ConfigWriter.cpp` (campo `confirm` del botón; solo se escribe si es `true`)  
> - `src/ui/MainWindow.h/.cpp` (`m_confirmOpen`; en `TriggerButton()` se pregunta antes de ejecutar, con "No" por defecto; tras el diálogo se comprueba que el botón sigue siendo el mismo; la recarga automática se pausa mientras el diálogo está abierto)  
> - `src/ui/GridEngine.cpp` (insignia `⚠` por defecto si el botón pide confirmación y no tiene otra)  
> - `src/ui/ConfigDialog.cpp` (casilla "Pedir confirmación" junto a "Ocultar ventana al ejecutar")  
>
> **Notas:**  
> - Aplica igual al clic y a los atajos globales. Mientras hay una confirmación abierta se ignoran otras pulsaciones.
> - Verificado con un botón `keys` + `confirm: true` sobre un Bloc de notas: "No" → no se escribe nada y el pie muestra "Acción cancelada"; "Sí" → el texto llega a la ventana que tenía el foco.

---

## M-24: Páginas dentro de un Perfil

### Objetivo

Un perfil puede tener más botones que huecos (`rows × columns`); los sobrantes se reparten en páginas.

### Diseño de Interfaz

- Si hay más de una página, el pie muestra `◀ 1/3 ▶` (clicables) y la rueda del ratón cambia de página.
- Al cambiar de perfil se vuelve a la página 1.
- Los atajos globales funcionan para todos los botones del perfil, estén en la página que estén.
- Reordenar arrastrando funciona dentro de la página visible.

### Especificación Técnica

- `AppConfig::activePage`; índice real = `página × capacidad + hueco`.
- `GridEngine::Render/HitTestButton` trabajan con el desplazamiento de página.
- Nuevas zonas de clic en el pie: `GetPagePrevRect()`, `GetPageNextRect()`.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/core/Types.h` | `activePage` y utilidades de página |
| `src/ui/GridEngine.h/.cpp` | Dibujo y hit-test paginados, indicador en el pie |
| `src/ui/MainWindow.cpp` | Rueda del ratón, clics en flechas, índices reales |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `src/core/Types.h` (`AppConfig::activePage`, `PageCapacity()`, `PageCount()`, `PageOffset()`)  
> - `src/ui/GridEngine.h/.cpp` (`GetPagePrevRect()` / `GetPageNextRect()`; la rejilla dibuja los botones `página × capacidad + hueco`; indicador "◀ 1/3 ▶" en el pie con flechas atenuadas en los extremos)  
> - `src/ui/MainWindow.h/.cpp` (`SetPage()`, `HitTestAbsolute()`; todos los hit-tests devuelven el índice real del botón; clic en las flechas; `WM_MOUSEWHEEL`; la página vuelve a 1 al cambiar de perfil y se conserva (acotada) al recargar)  
>
> **Notas:**  
> - Los índices de hover, pulsación, arrastre y menú contextual (M-19) son índices reales dentro del perfil, así que reordenar, editar y los atajos globales funcionan en cualquier página. Los atajos se registran para todos los botones del perfil, estén en la página que estén.
> - Con una sola página no se dibuja el indicador y el texto de estado mantiene su ancho.
> - Verificado con 11 botones en una rejilla 2×2: página 1/3 muestra los botones 1–4; un clic simulado en "▶" pasa a 2/3 con los botones 5–8 y el pie muestra "Página 2 de 3".

---

## M-25: Tests Unitarios del Núcleo

### Objetivo

Automatizar las comprobaciones que hasta ahora se hacían a mano.

### Especificación Técnica

- Nuevo ejecutable de consola `StreamDeckTests` (sin frameworks externos: macros `CHECK` propias) registrado en CTest.
- Las fuentes del núcleo se agrupan en una biblioteca estática `sdcore` compartida por la app y los tests.
- Casos mínimos:
  - `HotkeyManager::ParseHotkey/Normalize/FormatHotkey` (válidos, inválidos, mayúsculas, espacios).
  - `KeySender::ParseKeySequence` (M-15).
  - `utils::ResolvePath`, `ExpandEnvVars`, `IsUrlOrUri`, `Utf8ToWide/WideToUtf8`.
  - `ConfigLoader` → `ConfigWriter` → `ConfigLoader`: ida y vuelta idéntica, incluidos `toggle`, `keys`, `multi`, `audio`, `confirm`, `autoSwitch`.
  - Valores por defecto de `hidden` (M-11) y límites de `window`.
- Ejecución: `ctest --test-dir build --output-on-failure`.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `tests/TestMain.cpp` | **Nuevo** |
| `CMakeLists.txt` | Biblioteca `sdcore`, objetivo de tests, `enable_testing()` |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:**  
> - `tests/TestMain.cpp` (mini-framework propio: `TEST`, `CHECK`, `CHECK_EQ`; 16 tests, 119 comprobaciones)  
>
> **Archivos modificados:**  
> - `CMakeLists.txt` (biblioteca estática `sdcore` con `src/core` + `src/exec`; la app enlaza `sdcore` + bibliotecas de interfaz; objetivo `StreamDeckTests`; `enable_testing()` / `add_test()`; opción `SD_BUILD_TESTS`, activada por defecto)  
>
> **Notas:**  
> - Cobertura: parser y formato de atajos (M-03), secuencias de teclas (M-15), `ExpandEnvVars` / `ResolvePath` / UTF-8 (M-10), límites de ventana y `uiScale`, `hidden` por tipo (M-11), validación de todos los tipos (incluidos `keys`, `audio`, `multi` con "Paso N:"), error de sintaxis, retrocompatibilidad `buttons[]`, ida y vuelta Loader → Writer → Loader con todas las funciones (toggle con `keys`, multi con `delayMs` / `stopOnError`, audio, `confirm`, `autoSwitch`, `toggleHotkey`…), formato `.sdprofile`, `ButtonFactory` (M-20) y comandos de audio (sin tocar el sistema).
> - Ejecución: `ctest --test-dir build --output-on-failure` o `build\StreamDeckTests.exe`. Código de salida ≠ 0 si algo falla.
> - Verificado: todos pasan; una copia con una expectativa alterada a propósito informa "1 fallos" con archivo y línea.

---

## M-26: Integración Continua (GitHub Actions)

### Objetivo

Compilar y ejecutar los tests en cada push y pull request.

### Especificación Técnica

- `.github/workflows/build.yml` en `windows-latest` con `msys2/setup-msys2` (UCRT64: `gcc`, `cmake`, `ninja`).
- Pasos: configurar, compilar en Release, `ctest`, publicar `StreamDeckVirtual.exe` + `config.json` + `icons/` + `scripts/` como artefacto.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `.github/workflows/build.yml` | **Nuevo** |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:**  
> - `.github/workflows/build.yml` (flujo "Build y tests")  
>
> **Archivos modificados:** —  
>
> **Notas:**  
> - Se ejecuta en `push` a `main`, en pull requests y manualmente (`workflow_dispatch`) sobre `windows-latest` con `msys2/setup-msys2` (UCRT64: gcc, cmake, ninja).
> - Pasos: configurar (Ninja, Release) → compilar → `ctest --output-on-failure` → empaquetar `StreamDeckVirtual.exe`, `config.json`, `icons/`, `scripts/`, `README.md` y `MANUAL_USUARIO.md` → publicar como artefacto `StreamDeckVirtual-<sha>`.
> - Verificado en local: YAML válido y los mismos comandos del flujo (Ninja en una carpeta limpia, tests y empaquetado) se ejecutan sin errores. El flujo en GitHub no se ha ejecutado todavía porque el repositorio no tiene remoto configurado; se activará al subirlo.

---

## M-27: ZIP Integrado (miniz) para .sdprofile

### Objetivo

Eliminar la dependencia de PowerShell al exportar/importar perfiles: es lenta (1–2 s) y falla si las políticas de la empresa la restringen.

### Especificación Técnica

- Integrar **miniz** (licencia MIT) mediante `FetchContent`, como `nlohmann/json`.
- `ProfileIO` crea y extrae el ZIP con `mz_zip_writer_*` / `mz_zip_reader_*` en memoria del proceso.
- Nombres de archivo en UTF-8 dentro del ZIP; se rechazan entradas con rutas absolutas o `..` (zip-slip).
- El formato `.sdprofile` no cambia: los paquetes antiguos siguen siendo compatibles.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `CMakeLists.txt` | Dependencia `miniz` |
| `src/core/ProfileIO.cpp` | Sustitución de PowerShell por miniz |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA  
> **Fecha:** 2026-11-22  
> **Archivos creados:** —  
> **Archivos modificados:**  
> - `CMakeLists.txt` (proyecto con lenguajes `C CXX`; `FetchContent` de miniz 3.0.2 con `URL_HASH SHA256`; biblioteca estática `miniz` enlazada a `sdcore`)  
> - `src/core/ProfileIO.cpp` (`ZipDirectory()` / `UnzipToDirectory()` con `mz_zip_writer_*` / `mz_zip_reader_*` en memoria; se eliminaron `RunPowerShell`, `PsQuote`, `Base64Encode` y el tiempo de espera de PowerShell)  
>
> **Notas:**  
> - Todo el ZIP se crea y se lee en memoria y los archivos se escriben con `std::filesystem`, de modo que las rutas Unicode no dependen de `fopen`. Los nombres internos van en UTF-8 (bit 11 activado).
> - Seguridad al importar: se rechazan entradas con ruta absoluta, unidad o `..` (zip-slip) y paquetes de más de 200 MB descomprimidos.
> - El formato `.sdprofile` no cambia: los paquetes creados con la versión anterior (PowerShell) se siguen importando.
> - Verificado con un programa de prueba: exportar e importar un perfil "Perfil ñ 💻" con icono `terminal ñ.png` y script usados también en un paso de macro, en rutas con espacios, `ñ` y `&`; importar un paquete antiguo creado con `System.IO.Compression.ZipFile`; y un ZIP con `../evil.txt`, que se rechaza sin escribir fuera de la carpeta de destino.

---

## M-28: Modo Vertical / Compacto (una columna)

### Objetivo

Poder usar el panel como una tira vertical estrecha (1 columna × N filas, o 2 columnas) que se vea bien y ocupe poco. Hasta ahora el ancho mínimo era 460 px, fijado por la cabecera horizontal (marca, pestañas de perfil, CPU, pin y cerrar), así que una sola columna dejaba la rejilla perdida en medio de una ventana ancha.

### Diseño de Interfaz

- **Automático:** si la rejilla mide menos de 300 px de ancho lógico (p. ej. 1 columna, o 2 columnas de botones medianos), el panel pasa a **modo compacto** y su ancho se ajusta a la rejilla (mínimo 108 px).
- **Cabecera en dos filas:**
  - Fila 1: LED de marca ("SD" si cabe), 📌 y ✕.
  - Fila 2: **selector de perfil** `‹ 💻 Nombre ›` con puntos de posición (hasta 8 perfiles). `‹` / `›` pasan al perfil anterior / siguiente (de forma circular); un clic en el nombre abre un menú con todos los perfiles.
- **Rueda del ratón sobre la cabecera:** cambia de perfil (en los dos modos). Sobre la rejilla sigue cambiando de página (M-24).
- **Pie compacto:** LED + mensaje de estado recortado con "…", o el indicador de página `◀ 1/2 ▶` centrado si hay varias páginas. CPU y RAM no se muestran en este modo.
- **Girar panel:** nueva opción del menú contextual que intercambia filas y columnas (`4×2 → 2×4`) y lo guarda en `config.json`.

### Especificación Técnica

- `GridEngine::IsCompact(cfg)`: ancho de la rejilla < `kCompactThreshold` (300).
- `GridEngine::HeaderHeight(cfg)`: 36 px, o 64 px en modo compacto (fila extra `kSwitcherHeight`). Lo usan el tamaño de ventana, la posición de los botones y la zona de arrastre.
- `GetProfileSwitchRect(cfg, part)` / `HitTestProfileSwitch(config, pt)`: zonas del selector (anterior, nombre, siguiente).
- En modo compacto `GetProfileTabRect()` devuelve un rectángulo vacío (no hay pestañas) y las flechas de página se centran en el pie.

### Archivos

| Archivo | Cambio |
|:---|:---|
| `src/ui/GridEngine.h/.cpp` | Modo compacto, selector de perfil, cabecera y pie adaptados |
| `src/ui/MainWindow.h/.cpp` | Clics y hover del selector, menú de perfiles, rueda sobre la cabecera, "Girar panel" |

### Registro de Implementación

> **Estado:** ✅ COMPLETADA
> **Fecha:** 2026-11-23
> **Archivos creados:** —
> **Archivos modificados:**
> - `src/ui/GridEngine.h/.cpp` (`IsCompact()`, `HeaderHeight()`, `GetProfileSwitchRect()`, `HitTestProfileSwitch()`; ancho mínimo 108 px en modo compacto y 460 px en el normal; cabecera de dos filas con selector `‹ icono Nombre ›` y puntos de posición; marca reducida a "SD" o solo LED; sin CPU/RAM; pie con estado a todo el ancho o indicador de página centrado; `RenderContext::hoveredProfileSwitch`)
> - `src/ui/MainWindow.h/.cpp` (`CycleProfile()`, `ShowProfileMenu()`, `RotatePanel()` y `CmdRotatePanel`; hover y clic en el selector; `WM_MOUSEWHEEL` sobre la cabecera cambia de perfil; los nombres de perfil con `&` se muestran bien en los menús)
>
> **Notas:**
> - El modo es automático y no añade campos a `config.json`: basta con poner 1 columna (o usar *Girar panel*).
> - "Girar panel" se desactiva si el panel es cuadrado o si tiene más de 12 columnas (el máximo de filas es 12).
> - Corregido de paso: en el submenú *Cambiar Perfil* un nombre como "Dev & Code" aparecía como "Dev _Code" (Windows interpretaba el `&` como tecla de acceso).
> - Verificado con capturas de una copia aislada: 1×5 con botones de 80 px (ventana de 108×552); clic en `›` → pasa a "Sistema & Tools" y el pie muestra `◀ 1/2 ▶` centrado; clic en el nombre → menú con los dos perfiles; rueda sobre la cabecera → cambia de perfil; 2×4 con botones de 94 px (222×518) con la marca "SD"; *Girar panel* desde un 4×2 → `config.json` queda en 2×4 y la ventana se redimensiona.
