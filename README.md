# Stream Deck Virtual para Windows (v1.0)

Aplicación nativa para Windows desarrollada en **C++20 y Win32 API pura / GDI+**, diseñada para funcionar como un panel de macros y accesos directos virtual (Stream Deck) personalizable. Ejecuta aplicaciones, comandos del sistema, URLs y scripts `.bat` de forma totalmente asíncrona y desacoplada, con un consumo mínimo de memoria (<15 MB de RAM) y arranque instantáneo.

> 📖 **¿Buscas cómo usar la aplicación?** Consulta el **[Manual de Usuario](MANUAL_USUARIO.md)**: interfaz, perfiles, atajos globales, conmutadores, bandeja del sistema, inicio con Windows, exportar/importar perfiles, Editor Visual, referencia completa de `config.json`, recetas y solución de problemas.

---

## Características Principales

- **Sin dependencias pesadas de runtime:** Compilado a un único ejecutable binario nativo estático (`StreamDeckVirtual.exe`).
- **Ejecución Asíncrona sin Bloqueo:** Las acciones (`exec`, `batch`, `open`) se ejecutan en hilos separados sin congelar la interfaz ni los gráficos.
- **Feedback Visual Anti-Doble Clic:** Al pulsar un botón, se resalta en verde durante 800 ms bloqueando ejecuciones accidentales duplicadas.
- **Personalización Completa (`config.json`):** Configura filas, columnas, tamaño de botones, opacidad de ventana, iconos personalizados e indicador de estado siempre visible (*Always on Top*).
- **Recarga en Caliente:** Edita `config.json` y recárgalo instantáneamente desde el menú contextual sin necesidad de reiniciar la aplicación.
- **Persistencia de Posición (`settings.json`):** Arrastra el panel desde su barra superior y recordará su ubicación exacta al volver a abrirlo.
- **Registro de Eventos y Diagnóstico (`streamdeck.log`):** Auditoría en tiempo real de ejecuciones, advertencias y posibles errores de configuración.

---

## Estructura del Proyecto

```text
StreamDeckVirtual/
├── CMakeLists.txt              # Configuración de compilación CMake
├── build.cmd                   # Script de compilación automática para CMD / Doble clic
├── build.ps1                   # Script de compilación avanzada para PowerShell
├── README.md                   # Esta documentación
├── MANUAL_USUARIO.md           # Manual de usuario detallado
├── src/                        # Código fuente C++20
│   ├── main.cpp                # Punto de entrada de la aplicación Win32 (wWinMain)
│   ├── core/
│   │   ├── Types.h             # Estructuras de datos (AppConfig, ButtonItem, etc.)
│   │   ├── Logger.h / .cpp     # Sistema de registro con rotación y salida a streamdeck.log
│   │   ├── ConfigLoader.h/.cpp # Parser y validador de config.json (nlohmann/json)
│   │   └── SettingsManager.h/.cpp # Almacenamiento de posición y estado de ventana
│   ├── exec/
│   │   └── ProcessLauncher.h/.cpp # Ejecutor asíncrono de procesos, scripts y URLs
│   ├── ui/
│   │   ├── IconCache.h / .cpp  # Caché y decodificador de imágenes mediante GDI+
│   │   ├── GridEngine.h / .cpp # Motor de renderizado vectorial de cuadrícula y botones
│   │   └── MainWindow.h / .cpp # Ventana Win32 sin bordes, gestión de eventos y menú contextual
│   └── utils/
│       └── StringUtils.h       # Conversiones Unicode (UTF-8 <-> UTF-16) y rutas
├── resources/                  # Recursos de Windows
│   ├── app.manifest            # Manifiesto DPI-Aware V2 y compatibilidad Win10/Win11
│   └── app.rc                  # Script de recursos Win32
└── assets/                     # Archivos de distribución copiados automáticamente al compilar
    ├── config.json             # Archivo de configuración por defecto
    ├── icons/                  # Iconos de ejemplo para los botones
    └── scripts/                # Scripts por lotes de ejemplo (clean_temp.bat)
```

---

## Requisitos del Sistema para Compilar

1. **Sistema Operativo:** Windows 10 (versión 1803+) o Windows 11 (64-bit).
2. **CMake:** Versión 3.20 o superior.
3. **Compilador C++20 compatible:**
   - **Recomendado:** **MinGW-w64 (GCC 13+)** mediante [MSYS2](https://www.msys2.org/) (entorno UCRT64 o MINGW64).
   - **Alternativa:** **Visual Studio 2022** (MSVC v143) con la carga de trabajo *"Desarrollo para el escritorio con C++"*.

---

## Métodos de Compilación Rápida (Recomendado)

El proyecto incluye dos scripts listos para usar que detectan automáticamente CMake y el compilador instalado en tu sistema (incluyendo rutas de MSYS2 como `C:\msys64\ucrt64\bin`).

### Opción 1: Mediante Script por Lotes (`build.cmd`)

Puedes compilar haciendo **doble clic en `build.cmd`** desde el Explorador de Windows, o ejecutarlo desde la consola de comandos (`cmd.exe`):

```cmd
:: Compilación estándar (Release)
build.cmd

:: Limpiar compilación previa y volver a compilar
build.cmd clean

:: Compilar e iniciar la aplicación inmediatamente
build.cmd run

:: Limpiar, compilar y ejecutar
build.cmd clean run
```

### Opción 2: Mediante PowerShell (`build.ps1`)

Abre PowerShell en la carpeta del proyecto y ejecuta:

```powershell
# Compilación estándar (Release)
.\build.ps1

# Limpiar compilación previa antes de compilar
.\build.ps1 -Clean

# Compilar y arrancar la aplicación automáticamente
.\build.ps1 -Run

# Compilar en modo Debug
.\build.ps1 -BuildType Debug
```

> [!TIP]
> Si PowerShell bloquea la ejecución de scripts por la política de ejecución del sistema, ejecuta previamente en esa ventana:
> ```powershell
> Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
> ```

---

## Compilación Manual Paso a Paso

Si prefieres compilar directamente utilizando los comandos de CMake en tu terminal:

### Con MinGW-w64 (MSYS2 UCRT64)

1. Abre tu terminal de PowerShell o CMD y asegúrate de que las herramientas de MSYS2 están en el `PATH`:
   ```powershell
   $env:Path = "C:\msys64\ucrt64\bin;" + $env:Path
   ```
2. Genera los archivos del proyecto:
   ```powershell
   cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
   ```
3. Compila el ejecutable:
   ```powershell
   cmake --build build -j
   ```

### Con Visual Studio 2022 (MSVC)

Desde *x64 Native Tools Command Prompt for VS 2022* o PowerShell:

1. Configura el generador para 64-bit:
   ```powershell
   cmake -B build -G "Visual Studio 17 2022" -A x64
   ```
2. Compila la solución en modo Release:
   ```powershell
   cmake --build build --config Release
   ```

---

## Archivos Generados en `build/`

Al finalizar la compilación exitosa, encontrarás en la carpeta `build/` todos los archivos necesarios para ejecutar y distribuir la aplicación de forma autónoma:

- **`StreamDeckVirtual.exe`**: Binario compilado y auto-contenido.
- **`config.json`**: Archivo de configuración activo copiado desde `assets/`.
- **`icons/`**: Carpeta de iconos para los botones.
- **`scripts/`**: Carpeta de scripts ejecutables.
- **`streamdeck.log`**: Se genera automáticamente en la primera ejecución con el registro de eventos.
- **`settings.json`**: Se genera automáticamente al mover la ventana para guardar su posición.

---

## Guía de Configuración (`config.json`)

El archivo `config.json` define la disposición de la interfaz y las acciones de cada botón.

### Parámetros de Ventana

```json
"window": {
  "alwaysOnTop": true,        // Fijar siempre al frente sobre otras ventanas
  "columns": 4,               // Número de columnas (1 a 16)
  "rows": 2,                  // Número de filas (1 a 12)
  "buttonSize": 94,           // Tamaño en píxeles de cada botón cuadrado (48 a 256)
  "spacing": 10,              // Espaciado entre botones en píxeles (0 a 48)
  "opacity": 0.95,            // Nivel de opacidad de la ventana (0.2 a 1.0)
  "theme": "obsidian",        // Tema visual: "obsidian", "cyber", "titanium"
  "showSystemStats": true     // Muestra telemetría en vivo de CPU y RAM en el header
}
```

### Organización por Perfiles / Pestañas (`profiles`)

El panel soporta múltiples páginas temáticas intercambiables con 1 clic en el header o desde el menú contextual:

```json
"profiles": [
  {
    "id": "dev",
    "name": "Dev & Code",
    "icon": "💻",
    "buttons": [ ... ]
  },
  {
    "id": "tools",
    "name": "Sistema & Tools",
    "icon": "⚡",
    "buttons": [ ... ]
  }
]
```

> [!NOTE]
> **Retrocompatibilidad:** Si tu `config.json` no tiene la clave `"profiles"` y en su lugar tiene la lista directa `"buttons"`, la aplicación la cargará automáticamente dentro de un perfil por defecto denominado *"General"*.

### Atributos Visuales de Botones

Cada botón dentro de un perfil cuenta con opciones avanzadas de presentación:
- **`label`**: Título principal del botón.
- **`subLabel`**: Subtítulo o descripción breve renderizada con tipografía secundaria.
- **`badge`**: Insignia en la esquina superior derecha (ej. `"CLI"`, `".bat"`, `"PROJ"`, `"Win11"`).
- **`accent`**: Color de acento de iluminación (`"blue"`, `"emerald"`, `"amber"`, `"rose"`, `"cyan"`, `"purple"`, `"orange"`).
- **`icon`**: Ruta al icono o imagen (soporta PNG, JPG, ICO; si no existe, dibuja un icono vectorial automático).

### Tipos de Acciones en Botones

Cada botón en la lista `"buttons"` puede tener uno de tres tipos de acción:

#### 1. Tipo `exec` (Ejecutar Aplicación)
Ejecuta un programa `.exe`. Permite argumentos, directorio de trabajo y ejecución en segundo plano.

```json
{
  "id": "btn_calc",
  "label": "Calculadora",
  "icon": "icons/calculator.png",
  "action": {
    "type": "exec",
    "path": "C:\\Windows\\System32\\calc.exe",
    "args": "",
    "workDir": "",
    "hidden": false
  }
}
```

#### 2. Tipo `batch` (Ejecutar Script por Lotes)
Ejecuta scripts `.bat` o `.cmd` a través de `cmd.exe /c`. Si `"hidden": true`, el script se ejecuta de forma silenciosa sin abrir ventanas negras de terminal.

```json
{
  "id": "btn_clean",
  "label": "Limpiar Temp",
  "icon": "icons/clean.png",
  "action": {
    "type": "batch",
    "path": "scripts/clean_temp.bat",
    "args": "",
    "workDir": "",
    "hidden": true
  }
}
```

#### 3. Tipo `open` (Abrir URL, Archivo o Carpeta)
Abre un enlace en tu navegador web predeterminado, un protocolo de Windows o un archivo/carpeta con su programa asociado.

```json
{
  "id": "btn_github",
  "label": "GitHub",
  "icon": "icons/github.png",
  "action": {
    "type": "open",
    "target": "https://github.com"
  }
}
```

---

## Uso y Controles de la Aplicación

- **Ejecutar Botón:** Haz clic izquierdo sobre cualquier botón. El botón mostrará un borde verde durante `800 ms` para confirmar la ejecución e ignorará pulsaciones duplicadas durante ese lapso.
- **Mover la Ventana:** Mantén presionado el clic izquierdo sobre la barra superior oscura (`STREAM DECK`) y arrastra el panel a la posición deseada en cualquier monitor.
- **Menú Contextual:** Haz **clic derecho** en cualquier parte de la ventana para abrir el menú con las siguientes opciones:
  - **Recargar config.json:** Aplica cambios en los botones o estilos sin cerrar el programa.
  - **Always on Top:** Activa o desactiva si la ventana permanece flotando sobre otras aplicaciones.
  - **Abrir config.json:** Abre tu archivo de configuración en tu editor predeterminado (por ejemplo, Bloc de notas o VS Code).
  - **Abrir streamdeck.log:** Consulta el historial de actividad y errores de ejecución.
  - **Salir:** Cierra la aplicación.

---

## Diagnóstico y Solución de Problemas

- **El botón muestra borde rojo y no ejecuta nada:** Revisa `streamdeck.log` en la carpeta del ejecutable. La ruta indicada en `path` no existe o no tiene permisos de ejecución.
- **La ventana no inicia tras modificar `config.json`:** Stream Deck valida la sintaxis JSON al arrancar. Si hay una coma o comilla faltante, mostrará un cuadro de diálogo detallando la línea del error.
- **Iconos no visibles:** Si no se encuentra el archivo de imagen de un botón o el formato no es compatible, la aplicación dibujará automáticamente un icono vectorial de respaldo (*fallback*) acorde al tipo de acción.
