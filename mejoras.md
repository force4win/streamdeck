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
│   ├── HotkeyManager.h / .cpp  → Atajos globales RegisterHotKey (M-03)
│   └── ProfileIO.h / .cpp      → Importar / exportar perfiles .sdprofile (M-06)
├── exec/
│   └── ProcessLauncher.h / .cpp→ Ejecución asíncrona de procesos (CreateProcessW, ShellExecuteW)
├── ui/
│   ├── IconCache.h / .cpp      → Caché de iconos con GDI+, extracción de .exe via SHGetFileInfoW
│   ├── GridEngine.h / .cpp     → Motor de renderizado: header, pestañas, rejilla, badges, shimmer, footer
│   ├── ConfigDialog.h / .cpp   → Editor visual de configuración (M-01)
│   └── MainWindow.h / .cpp     → Ventana Win32 sin bordes, eventos, timers, menú contextual, bandeja, auto-inicio
└── utils/
    ├── StringUtils.h           → UTF-8↔UTF-16, rutas, detección de URLs
    └── SystemStats.h           → Lectura de CPU (GetSystemTimes) y RAM (GlobalMemoryStatusEx)
```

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
| Temas visuales: obsidian, cyber, titanium | `GridEngine.cpp` → Render(), campo `theme` en config | Cambian gradientes de fondo y color de borde de ventana |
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
| Importar / Exportar perfiles .sdprofile (M-06) | `ProfileIO.cpp` | ZIP vía PowerShell `System.IO.Compression` |
| Auto-inicio con Windows (M-07) | `MainWindow.cpp` | `HKCU\...\Run`, arranca oculto con `--tray` |

### Dependencias Externas

| Librería | Versión | Integración |
|:---|:---|:---|
| nlohmann/json | 3.11.3 | FetchContent en CMakeLists.txt (descarga automática) |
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

