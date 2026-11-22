# Manual de Usuario — Stream Deck Virtual para Windows (v1.0)

> Panel flotante de botones para lanzar programas, scripts, páginas web, carpetas y ajustes de Windows con un solo clic o con un atajo de teclado.

---

## Índice

1. [¿Qué es Stream Deck Virtual?](#1-qué-es-stream-deck-virtual)
2. [Requisitos](#2-requisitos)
3. [Instalación y archivos de la aplicación](#3-instalación-y-archivos-de-la-aplicación)
4. [Primer arranque](#4-primer-arranque)
5. [Conociendo la interfaz](#5-conociendo-la-interfaz)
6. [Uso básico: ejecutar botones](#6-uso-básico-ejecutar-botones)
7. [Mover y fijar la ventana](#7-mover-y-fijar-la-ventana)
8. [Perfiles (pestañas)](#8-perfiles-pestañas)
9. [Reordenar botones arrastrando](#9-reordenar-botones-arrastrando)
10. [Menú contextual (clic derecho)](#10-menú-contextual-clic-derecho)
11. [Icono en la bandeja del sistema](#11-icono-en-la-bandeja-del-sistema)
12. [Atajos de teclado globales](#12-atajos-de-teclado-globales)
13. [Botones conmutadores (On/Off)](#13-botones-conmutadores-onoff)
14. [Iniciar con Windows](#14-iniciar-con-windows)
15. [Exportar e importar perfiles (.sdprofile)](#15-exportar-e-importar-perfiles-sdprofile)
16. [El Editor Visual de configuración](#16-el-editor-visual-de-configuración)
17. [Referencia completa de `config.json`](#17-referencia-completa-de-configjson)
18. [Iconos de los botones](#18-iconos-de-los-botones)
19. [Rutas: relativas, absolutas, URLs y protocolos](#19-rutas-relativas-absolutas-urls-y-protocolos)
20. [Archivos `settings.json` y `streamdeck.log`](#20-archivos-settingsjson-y-streamdecklog)
21. [Recetas y ejemplos prácticos](#21-recetas-y-ejemplos-prácticos)
22. [Solución de problemas](#22-solución-de-problemas)
23. [Preguntas frecuentes](#23-preguntas-frecuentes)
24. [Desinstalación](#24-desinstalación)
25. [Apéndices](#25-apéndices)

---

## 1. ¿Qué es Stream Deck Virtual?

**Stream Deck Virtual** es una aplicación nativa de Windows que muestra un panel flotante con una rejilla de botones configurables. Cada botón puede:

- **Ejecutar un programa** (`.exe`) con argumentos y carpeta de trabajo.
- **Ejecutar un script por lotes** (`.bat` / `.cmd`), opcionalmente sin mostrar la consola.
- **Abrir** una página web, una carpeta, un documento o un ajuste de Windows (`ms-settings:`).
- **Conmutar** entre dos acciones (encender / apagar), recordando su estado.

Además ofrece:

| Función | Descripción breve |
|:---|:---|
| Perfiles | Varias páginas de botones intercambiables con un clic en las pestañas. |
| Atajos globales | Lanza un botón con una combinación de teclas aunque el panel esté oculto. |
| Bandeja del sistema | El panel puede ocultarse y seguir funcionando junto al reloj. |
| Inicio automático | Arranca con Windows, oculto en la bandeja. |
| Exportar / Importar | Comparte perfiles completos (con iconos y scripts) en un archivo `.sdprofile`. |
| Editor visual | Configura todo sin tocar el JSON. |
| Telemetría | Muestra el uso de CPU y RAM en el propio panel. |
| Temas | Tres estilos visuales oscuros: Obsidian, Cyber y Titanium. |

La aplicación es **portátil**: no necesita instalación, no requiere permisos de administrador y guarda toda su configuración en la misma carpeta que el ejecutable. Consume muy poca memoria (normalmente menos de 15 MB) y las acciones se lanzan en segundo plano, por lo que el panel nunca se congela.

---

## 2. Requisitos

| Requisito | Detalle |
|:---|:---|
| Sistema operativo | Windows 10 (versión 1803 o superior) o Windows 11, 64 bits. |
| Permisos | Usuario estándar. No se necesita ser administrador. |
| Espacio | Menos de 5 MB (sin contar tus iconos y scripts). |
| Opcional | PowerShell 5 (incluido en Windows) para exportar/importar perfiles. |

> En Windows 11 el panel aprovecha los efectos modernos (esquinas redondeadas, modo oscuro). En Windows 10 funciona igual, con un aspecto ligeramente más plano.

---

## 3. Instalación y archivos de la aplicación

1. Copia la carpeta de la aplicación a una ubicación permanente, por ejemplo `C:\Herramientas\StreamDeckVirtual\`.
   - Evita carpetas temporales o la carpeta de Descargas: si activas *Iniciar con Windows*, el sistema buscará el ejecutable en esa ruta.
2. Haz doble clic en **`StreamDeckVirtual.exe`**.

Contenido de la carpeta:

```text
StreamDeckVirtual\
├── StreamDeckVirtual.exe   ← el programa
├── config.json             ← tu configuración (botones, perfiles, apariencia)
├── settings.json           ← estado de la ventana (se crea automáticamente)
├── streamdeck.log          ← registro de actividad (se crea automáticamente)
├── icons\                  ← imágenes para los botones
└── scripts\                ← tus scripts .bat / .cmd
```

| Archivo | ¿Lo editas tú? | Para qué sirve |
|:---|:---|:---|
| `config.json` | Sí (a mano o con el Editor Visual) | Define ventana, perfiles y botones. |
| `settings.json` | No es necesario | Recuerda posición, perfil activo, "siempre visible" y estado de los conmutadores. |
| `streamdeck.log` | No | Historial de ejecuciones, avisos y errores. |
| `icons\`, `scripts\` | Sí | Coloca aquí tus recursos para referenciarlos con rutas relativas. |

> **Si compilas desde el código fuente**, todos estos archivos se generan en la carpeta `build\` (consulta el `README.md`).

---

## 4. Primer arranque

Al abrir la aplicación por primera vez:

1. Se lee `config.json`. Si contiene un error de sintaxis, aparece un cuadro de diálogo indicando la línea y la causa, y la aplicación no se abre hasta que lo corrijas.
2. El panel aparece **centrado en la pantalla principal**.
3. Aparece un **icono en la bandeja del sistema** (junto al reloj).
4. Se registran los **atajos globales** del perfil activo.

La configuración de ejemplo incluye dos perfiles:

- **💻 Dev & Code**: Terminal (con atajo `Ctrl+Alt+T`), Limpiar Temp, GitHub y Bloc de notas.
- **⚡ Sistema & Tools**: Calculadora, Documentos, Configuración, Administrador de tareas y el conmutador **Modo Foco**.

### Una sola instancia

Solo puede haber un Stream Deck Virtual abierto a la vez. Si vuelves a ejecutar `StreamDeckVirtual.exe` mientras ya está en marcha (por ejemplo, oculto en la bandeja), **no se abre una segunda copia**: la ventana existente se muestra y pasa al frente.

> El panel no aparece en la barra de tareas (es una ventana de herramientas). Para encontrarlo cuando está oculto, usa el icono de la bandeja o vuelve a ejecutar el `.exe`.

---

## 5. Conociendo la interfaz

```text
┌──────────────────────────────────────────────────────────────┐
│ [💻 Dev & Code] [⚡ Sistema & Tools]    CPU 12%    📌   ✕     │  ← Cabecera
├──────────────────────────────────────────────────────────────┤
│  ┌───────┐  ┌───────┐  ┌───────┐  ┌───────┐                  │
│  │  CLI  │  │  .bat │  │  Web  │  │  TXT  │  ← insignia      │
│  │  >_   │  │  🧹   │  │  🌐   │  │  📝   │  ← icono         │
│  │Terminal│ │Limpiar│  │GitHub │  │Bloc N.│  ← etiqueta      │
│  │CMD/Con│  │clean_…│  │Repos… │  │Editor…│  ← sub-etiqueta  │
│  └───────┘  └───────┘  └───────┘  └───────┘                  │  ← Rejilla
├──────────────────────────────────────────────────────────────┤
│ Listo • Stream Deck Virtual activo              RAM: 8123 MB │  ← Pie
└──────────────────────────────────────────────────────────────┘
```

### 5.1 Cabecera

| Elemento | Función |
|:---|:---|
| **Pestañas de perfil** | Un clic cambia al perfil correspondiente. La pestaña activa aparece resaltada. |
| **CPU xx%** | Uso actual del procesador (se actualiza cada 2 segundos). Se puede ocultar. |
| **📌 Pin** | Activa o desactiva *Siempre visible* (el panel flota sobre las demás ventanas). |
| **✕ Cerrar** | Cierra la aplicación, o la oculta en la bandeja si tienes activado *Minimizar a la bandeja*. |
| **Zona vacía** | Mantén pulsado y arrastra para mover el panel. |

### 5.2 Rejilla de botones

Cada botón puede mostrar:

- **Icono**: imagen, emoji o un dibujo automático según el tipo de acción.
- **Etiqueta** (texto principal) y **sub-etiqueta** (descripción corta).
- **Insignia** en la esquina superior derecha (por ejemplo `CLI`, `.bat`, `Web`).
- **Color de acento**: el color del brillo y el borde al pasar el ratón o al ejecutar.
- **Indicadores especiales**:
  - `ON` / `OFF` y un **LED** en la esquina inferior izquierda en los conmutadores.
  - `⚠ HK` (ámbar) si su atajo de teclado no se pudo registrar.
  - **Borde rojo** si la configuración del botón no es válida (por ejemplo, el programa no existe).

### 5.3 Pie del panel

- **Mensaje de estado** a la izquierda: `Listo`, `Ejecutando: …`, `Error: …`, `Perfil activo: …`, etc.
- **RAM usada** del sistema a la derecha (si la telemetría está activada).

---

## 6. Uso básico: ejecutar botones

1. Pasa el ratón sobre un botón: se ilumina con su color de acento.
2. Haz **clic izquierdo** (pulsar y soltar sobre el mismo botón).
3. El botón muestra una **animación de ejecución** (destello y borde verde) durante 800 ms (configurable).

### Estados visuales de un botón

| Estado | Aspecto | Significado |
|:---|:---|:---|
| Reposo | Normal | Listo para usar. |
| Hover | Iluminado con el color de acento | El ratón está encima. |
| Pulsado | Ligeramente hundido | Mantienes el clic. |
| Ejecutando | Borde verde y destello animado | La acción se lanzó correctamente. |
| Error | Borde rojo | La acción falló o el botón está mal configurado. El motivo aparece en el pie y en el log. |

### Protección contra doble clic

Mientras un botón muestra la animación de ejecución, **ignora nuevas pulsaciones**. Así se evita abrir el mismo programa dos veces por accidente. La duración se ajusta con `executingFeedbackMs` (entre 100 y 5000 ms).

### Cancelar una pulsación

Si pulsas un botón y, sin soltar, sacas el ratón fuera de él, al soltar **no se ejecuta nada**.

---

## 7. Mover y fijar la ventana

- **Mover**: mantén pulsado el botón izquierdo sobre una zona vacía de la cabecera y arrastra. Puedes llevar el panel a cualquier monitor.
- **Posición recordada**: al soltar, la posición se guarda en `settings.json`; la próxima vez el panel aparecerá en el mismo sitio.
- **Siempre visible**: pulsa el **📌** de la cabecera o usa *Siempre visible (Always on Top)* en el menú contextual. Esta preferencia también se recuerda.
- **Volver a centrar**: cierra la aplicación, abre `settings.json` y pon `"x": -1, "y": -1`.

> El tamaño de la ventana no se cambia arrastrando bordes: se calcula a partir de las filas, columnas, tamaño de botón y espaciado configurados.

---

## 8. Perfiles (pestañas)

Un **perfil** es una página completa de botones. Sirven para separar contextos: *Trabajo*, *Streaming*, *Sistema*, *Juegos*…

### Cambiar de perfil

- Clic en su **pestaña** de la cabecera, o
- Clic derecho → **Cambiar Perfil** → elige uno (el activo aparece marcado).

El perfil activo se recuerda entre sesiones.

> **Importante:** los atajos de teclado globales solo funcionan para los botones del **perfil activo**. Al cambiar de perfil, los atajos cambian con él (ver [sección 12](#12-atajos-de-teclado-globales)).

### Crear, renombrar, duplicar, ordenar y eliminar perfiles

Se hace desde el **Editor Visual → pestaña "2. Perfiles"** (ver [sección 16.2](#162-pestaña-2-perfiles)) o editando la lista `profiles` en `config.json`.

---

## 9. Reordenar botones arrastrando

Puedes cambiar el orden de los botones directamente en el panel:

1. Mantén pulsado un botón y **muévelo** (más de unos 5 píxeles), o mantenlo pulsado unos instantes y empieza a moverlo.
2. El cursor cambia a una mano y aparece una "copia fantasma" del botón siguiendo al ratón. El pie muestra `Reordenando: …`.
3. Suelta sobre **otro botón**: ambos **intercambian su posición**.
4. Para cancelar, pulsa **Esc** o suelta fuera de la rejilla.

El nuevo orden se guarda automáticamente en `config.json`, y los atajos de teclado se reasignan a sus botones correctamente.

> Un botón que se está ejecutando (animación activa) no se puede arrastrar hasta que termine.

---

## 10. Menú contextual (clic derecho)

Haz **clic derecho** en cualquier parte del panel:

| Opción | Qué hace |
|:---|:---|
| **Cambiar Perfil ▸** | Submenú con todos los perfiles; el activo aparece marcado. |
| **Configuración visual (Editor GUI)...** | Abre el Editor Visual ([sección 16](#16-el-editor-visual-de-configuración)). |
| **Recargar configuracion (config.json)** | Vuelve a leer `config.json` sin cerrar la aplicación. Mantiene el perfil activo. |
| **Siempre visible (Always on Top)** ✓ | Activa/desactiva que el panel flote sobre las demás ventanas. |
| **Iniciar con Windows** ✓ | Activa/desactiva el arranque automático ([sección 14](#14-iniciar-con-windows)). |
| **Exportar perfil actual...** | Guarda el perfil activo en un archivo `.sdprofile`. |
| **Importar perfil...** | Añade un perfil desde un archivo `.sdprofile`. |
| **Editar config.json (Manual)** | Abre `config.json` en tu editor de texto predeterminado. |
| **Abrir streamdeck.log** | Abre el registro de actividad. |
| **Ocultar en la bandeja del sistema** | Esconde el panel; sigue funcionando en segundo plano. |
| **Salir** | Cierra la aplicación por completo (siempre, aunque *Minimizar a la bandeja* esté activo). |

> Tras editar `config.json` a mano, guarda el archivo y usa **Recargar configuracion** para aplicar los cambios.

---

## 11. Icono en la bandeja del sistema

Mientras la aplicación está abierta, hay un icono (cuatro teclas de colores) en la bandeja del sistema, junto al reloj. Si no lo ves, puede estar en el área de iconos ocultos (flecha **^**).

| Acción sobre el icono | Resultado |
|:---|:---|
| **Doble clic** | Muestra el panel y lo trae al frente. |
| **Clic derecho** | Menú rápido: *Mostrar panel*, *Recargar config.json*, *Iniciar con Windows*, *Salir*. |
| **Pasar el ratón** | Tooltip con el nombre de la aplicación y el perfil activo. |

### Ocultar el panel en la bandeja

- Clic derecho en el panel → **Ocultar en la bandeja del sistema**, o
- Activa **`minimizeToTray`** (Editor Visual → *Minimizar a la bandeja del sistema al cerrar*). Con esta opción, el botón **✕** y **Alt+F4** **ocultan** el panel en lugar de cerrar la aplicación.

La primera vez que ocultas el panel en cada sesión aparece una notificación: *"Sigue ejecutándose en la bandeja. Doble clic para mostrar el panel."*

Con el panel oculto, **los atajos globales siguen funcionando**.

> Para cerrar la aplicación de verdad con `minimizeToTray` activo, usa **Salir** (menú del panel o de la bandeja).

> Si el Explorador de Windows se reinicia (por ejemplo, tras un bloqueo), el icono de la bandeja vuelve a aparecer automáticamente.

---

## 12. Atajos de teclado globales

Puedes asignar a cada botón una combinación de teclas que lo ejecute **desde cualquier aplicación**, aunque el panel esté oculto o detrás de otras ventanas.

### 12.1 Asignar un atajo con el Editor Visual

1. Abre el **Editor Visual** → pestaña **3. Botones y Acciones**.
2. Selecciona el botón.
3. Junto a **Atajo global**, pulsa **[Grabar]**.
4. Pulsa la combinación deseada (por ejemplo `Ctrl` + `Alt` + `T`). Verás `✓ Atajo capturado: Ctrl+Alt+T`.
   - **Esc** cancela la grabación.
   - **[Quitar]** elimina el atajo del botón.
5. Pulsa **Guardar Cambios**.

Mientras el Editor Visual está abierto, los atajos globales quedan **desactivados temporalmente**, para que puedas grabar combinaciones que ya estén asignadas. Se reactivan al cerrar el editor.

### 12.2 Asignar un atajo en `config.json`

```json
{
  "id": "cmd-terminal",
  "label": "Terminal",
  "hotkey": "Ctrl+Alt+T",
  "action": { "type": "exec", "path": "C:\\Windows\\System32\\cmd.exe" }
}
```

### 12.3 Sintaxis

Formato: `Modificador+Modificador+Tecla`. No distingue mayúsculas y minúsculas y admite espacios (`ctrl + alt + t` es válido).

| Modificadores | Se escriben como |
|:---|:---|
| Control | `Ctrl` o `Control` |
| Alt | `Alt` |
| Mayúsculas | `Shift` |
| Tecla Windows | `Win` |

Teclas admitidas:

| Grupo | Nombres |
|:---|:---|
| Letras | `A` … `Z` |
| Números | `0` … `9` |
| Funciones | `F1` … `F24` |
| Teclado numérico | `Num0` … `Num9`, `NumAdd`, `NumSubtract`, `NumMultiply`, `NumDivide`, `NumDecimal` |
| Navegación | `Insert`/`Ins`, `Delete`/`Del`, `Home`, `End`, `PgUp`/`PageUp`, `PgDn`/`PageDown`, `Up`, `Down`, `Left`, `Right` |
| Otras | `Space`, `Tab`, `Enter`/`Return`, `Esc`/`Escape`, `Backspace`, `PrintScreen`/`PrtSc`, `Pause`, `ScrollLock` |
| Multimedia | `MediaPlayPause`, `MediaNext`, `MediaPrev`, `MediaStop`, `VolumeUp`, `VolumeDown`, `VolumeMute` |

Ejemplos válidos: `Ctrl+Alt+T`, `Ctrl+Shift+F5`, `Win+Alt+1`, `Ctrl+Num5`, `Alt+MediaPlayPause`, `F13`.

### 12.4 Reglas y limitaciones

- **Solo el perfil activo**: al cambiar de perfil se desactivan los atajos del anterior y se activan los del nuevo. Dos perfiles distintos pueden usar la misma combinación.
- **Máximo 100 atajos** por perfil.
- **Atajos en conflicto**: si otra aplicación (o Windows) ya usa la combinación, o si dos botones del mismo perfil la repiten, no se puede registrar. El botón muestra la insignia **`⚠ HK`**, el pie muestra cuántos atajos fallaron y el detalle queda en `streamdeck.log`. Elige otra combinación.
- **Sin modificadores**: un atajo como `F9` funciona, pero **bloquea esa tecla en todo el sistema** mientras la aplicación esté abierta. El editor te avisa de ello.
- Mantener pulsada la combinación **no repite** la acción.
- Combinaciones reservadas por Windows (como `Ctrl+Alt+Supr` o muchas de `Win+letra`) no se pueden usar.

---

## 13. Botones conmutadores (On/Off)

Un **conmutador** (`toggle`) es un botón con **dos acciones**: una para *encender* y otra para *apagar*. Cada pulsación alterna entre ellas.

### 13.1 Cómo se comporta

- Si está en **OFF** y lo pulsas, ejecuta la **acción ON** y pasa a ON.
- Si está en **ON** y lo pulsas, ejecuta la **acción OFF** y pasa a OFF.
- **El estado solo cambia si la acción se ejecuta correctamente.** Si falla, el botón muestra error y conserva su estado.
- El estado se **guarda en `settings.json`** y se restaura al reiniciar la aplicación.
- La primera vez se usa el **estado inicial** configurado (`defaultState`).

### 13.2 Aspecto visual

| Estado | Aspecto |
|:---|:---|
| **ON** | LED verde brillante en la esquina inferior izquierda, insignia `ON`, borde y brillo con el color de acento. |
| **OFF** | LED rojo tenue, insignia `OFF` y colores atenuados. |

Si el conmutador no tiene color de acento, se usa **ámbar**. Si no tiene icono, se dibuja un interruptor.

### 13.3 Crear un conmutador con el Editor Visual

1. Pestaña **3. Botones y Acciones** → selecciona o añade un botón.
2. **Tipo de Acción**: *Conmutador On/Off (toggle)*.
3. **Acción ON**: programa, script, URL o carpeta que se ejecuta al encender.
4. **Acción OFF**: lo que se ejecuta al apagar.
5. Marca **Estado inicial: encendido (ON)** si quieres que empiece en ON.
6. **Guardar Cambios**.

El editor deduce el tipo de cada sub-acción por el texto:

| Texto introducido | Tipo deducido |
|:---|:---|
| Termina en `.exe` o `.com` | `exec` (ejecutar programa) |
| Termina en `.bat` o `.cmd` | `batch` (script) |
| URL, protocolo (`ms-settings:`…), carpeta u otro archivo | `open` |

> En el Editor Visual, **Argumentos**, **Carpeta Trabajo** y **Ocultar ventana de consola** se comparten entre ON y OFF. Si necesitas valores distintos para cada acción, edita `config.json` a mano (ver [17.6](#176-acción-toggle-conmutador)).

### 13.4 Conmutador en `config.json`

```json
{
  "id": "focus-toggle",
  "label": "Modo Foco",
  "subLabel": "Asistente concentración",
  "icon": "🎯",
  "accent": "emerald",
  "action": {
    "type": "toggle",
    "onAction":  { "type": "open", "target": "ms-settings:quiethours" },
    "offAction": { "type": "open", "target": "ms-settings:notifications" },
    "defaultState": "off"
  }
}
```

> **El `id` es obligatorio para recordar el estado.** Un conmutador sin `id` funciona, pero vuelve a su estado inicial cada vez que se abre la aplicación.

> Stream Deck Virtual **no comprueba** el estado real del sistema: solo recuerda qué acción ejecutó por última vez. Si cambias algo por fuera (por ejemplo, desde Configuración de Windows), el LED puede no coincidir. Púlsalo una vez para resincronizarlo.

---

## 14. Iniciar con Windows

Con esta opción, Stream Deck Virtual se abre al iniciar sesión, **directamente oculto en la bandeja**, listo para usar con atajos o con doble clic en su icono.

### Activar o desactivar

- Clic derecho en el panel (o en el icono de la bandeja) → **Iniciar con Windows**, o
- Editor Visual → pestaña 1 → **Iniciar con Windows (arranca oculto en la bandeja)** → *Guardar Cambios*, o
- `config.json` → `"window": { "autoStart": true }` → *Recargar*.

### Cómo funciona

- Se crea una entrada en el registro de **tu usuario** (no requiere administrador):
  `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run` → valor `StreamDeckVirtual` = `"<ruta>\StreamDeckVirtual.exe" --tray`.
- La opción `autoStart` de `config.json` y el registro se mantienen sincronizados.
- **Si mueves la carpeta de la aplicación**, basta con abrirla una vez desde la nueva ubicación: la ruta del registro se corrige sola.
- También puedes verla y desactivarla en **Administrador de tareas → Inicio**.

### Arranque oculto manual

Puedes arrancar la aplicación oculta en la bandeja por tu cuenta (por ejemplo, desde un acceso directo):

```cmd
StreamDeckVirtual.exe --tray
```

---

## 15. Exportar e importar perfiles (.sdprofile)

Un archivo **`.sdprofile`** contiene un perfil completo para compartirlo con otra persona, llevarlo a otro equipo o hacer una copia de seguridad.

### 15.1 Qué incluye el paquete

Un `.sdprofile` es un ZIP con:

```text
mi-perfil.sdprofile
├── profile.json     ← definición del perfil y sus botones
├── icons\           ← imágenes de los botones (PNG, JPG, ICO…)
└── scripts\         ← scripts .bat / .cmd / .ps1 referenciados con ruta relativa
```

- Los iconos de imagen y los scripts con **ruta relativa** se copian dentro del paquete y sus referencias se reescriben.
- Los **programas** (`.exe`) y las rutas **absolutas** (`C:\…`) no se copian; se exportan tal cual. En el otro equipo deben existir en la misma ruta.
- Las URLs, carpetas y protocolos se exportan sin cambios.

### 15.2 Exportar

1. Activa el perfil que quieres exportar.
2. Clic derecho → **Exportar perfil actual...** (o Editor Visual → *2. Perfiles* → selecciona el perfil → **Exportar...**).
3. Elige ubicación y nombre. Se propone el nombre del perfil.
4. El pie muestra `Perfil exportado: …`.

### 15.3 Importar

1. Clic derecho → **Importar perfil...** (o Editor Visual → *2. Perfiles* → **Importar...**).
2. Selecciona el archivo `.sdprofile`.
3. Los iconos se copian a `icons\` y los scripts a `scripts\` de tu instalación.
4. El perfil se añade al final de la lista y se activa automáticamente.

**Nombres duplicados:** si ya existe un perfil con ese nombre o identificador, el importado se renombra automáticamente (por ejemplo `Streaming (2)`); nunca se sobrescribe un perfil existente.

**Archivos en conflicto:** si un icono o script ya existe con el mismo nombre pero distinto contenido, se pregunta:

| Botón | Resultado |
|:---|:---|
| **Sí** | Sobrescribe el archivo existente con el del paquete. |
| **No** | Conserva ambos: el importado se guarda como `nombre (2).ext` y el perfil se ajusta para usarlo. |
| **Cancelar** | Cancela toda la importación. |

Si el archivo es idéntico, se reutiliza sin preguntar.

> Desde el **menú contextual**, la importación se guarda en `config.json` al instante. Desde el **Editor Visual**, el perfil importado se añade a la lista, pero **debes pulsar *Guardar Cambios*** para conservarlo.

> **Seguridad:** un perfil importado puede contener scripts y programas. Revisa los botones (sobre todo los de tipo `batch` y `exec`) antes de pulsarlos si el archivo no viene de una fuente de confianza.

---

## 16. El Editor Visual de configuración

Ábrelo con clic derecho → **Configuración visual (Editor GUI)...**. Permite editar todo `config.json` con formularios. Los cambios **solo se aplican al pulsar *Guardar Cambios***; *Cancelar* los descarta.

Al guardar, el editor escribe `config.json` y el panel se recarga al instante.

### 16.1 Pestaña "1. Apariencia de Ventana"

| Control | Rango / valores | Descripción |
|:---|:---|:---|
| **Columnas** | 1 – 16 | Botones por fila. |
| **Filas** | 1 – 12 | Número de filas de la rejilla. |
| **Tamaño Botón (px)** | 48 – 256 | Lado de cada botón cuadrado. |
| **Espaciado (px)** | 0 – 48 | Separación entre botones. |
| **Opacidad Ventana** | 20 % – 100 % | Transparencia del panel. |
| **Tema Visual** | Obsidian Mica / Cyber Neon / Titanium Dark | Estilo de color del panel. |
| **Animación Clic (ms)** | 100 – 5000 | Duración del efecto de ejecución y del bloqueo anti-doble clic. |
| **Siempre al Frente** | Sí/No | Valor inicial de *Always on Top*. |
| **Mostrar Telemetría CPU / RAM** | Sí/No | Muestra u oculta CPU y RAM. |
| **Minimizar a la bandeja al cerrar (✕ / Alt+F4)** | Sí/No | Cerrar oculta el panel en lugar de salir. |
| **Iniciar con Windows** | Sí/No | Arranque automático oculto en la bandeja. |

### 16.2 Pestaña "2. Perfiles"

- **Lista de Perfiles**: selecciona uno para editarlo.
- **+ Nuevo**: crea un perfil vacío llamado *Nuevo Perfil*.
- **Duplicar**: copia el perfil seleccionado con todos sus botones (*… (Copia)*).
- **Eliminar**: borra el perfil seleccionado. Siempre debe quedar al menos uno.
- **▲ Subir / ▼ Bajar**: cambia el orden de las pestañas.
- **Exportar... / Importar...**: ver [sección 15](#15-exportar-e-importar-perfiles-sdprofile).
- **Nombre del Perfil**: texto de la pestaña. Puedes empezar por un emoji si lo deseas.
- **Identificador interno (ID)**: nombre técnico único (sin espacios, por ejemplo `streaming`).

### 16.3 Pestaña "3. Botones y Acciones"

Muestra los botones del perfil seleccionado en la pestaña 2. Cada entrada de la lista indica su tipo (`[exec]`, `[batch]`, `[open]`, `[toggle]`).

Botones de la lista: **+ Añadir**, **Duplicar**, **Eliminar**, **▲ Subir**, **▼ Bajar**.

Propiedades del botón seleccionado:

| Campo | Descripción |
|:---|:---|
| **Etiqueta (Label)** | Texto principal. |
| **Sub-etiqueta** | Texto secundario, más pequeño. |
| **Icono / Emoji** | Ruta a una imagen o a un `.exe`, o un emoji. **Examinar...** abre un selector (PNG, ICO, EXE). |
| **Insignia (Badge)** | Texto corto en la esquina (por ejemplo `APP`, `.bat`). |
| **Color Acento** | Automático, Azul, Esmeralda, Ámbar, Rosa, Cian, Púrpura o Naranja. |
| **Tipo de Acción** | Ejecutar Programa (exec), Script por Lotes (batch), Abrir URL / Carpeta (open) o Conmutador On/Off (toggle). |
| **Ruta ejecutable / Destino / Acción ON** | Según el tipo: programa, script, URL o carpeta. **Examinar...** ayuda a elegirlo. |
| **Argumentos** | Parámetros de línea de comandos (exec / batch). |
| **Carpeta Trabajo** | Directorio desde el que se ejecuta el programa. |
| **Ocultar ventana de consola al ejecutar** | Ejecuta sin mostrar ventana (útil en scripts). |
| **Atajo global** | **[Grabar]** captura una combinación y **[Quitar]** la elimina. |
| **Acción OFF** | Solo en conmutadores: lo que se ejecuta al apagar. |
| **Estado inicial: encendido (ON)** | Solo en conmutadores. |

Los campos que no aplican al tipo elegido se desactivan automáticamente.

---

## 17. Referencia completa de `config.json`

`config.json` usa formato JSON con codificación **UTF-8**. Reglas básicas:

- Las barras invertidas de las rutas se escriben **dobles**: `"C:\\Windows\\notepad.exe"`. También puedes usar barras normales: `"C:/Windows/notepad.exe"`.
- No se permiten comentarios ni comas finales.
- Tras editarlo, usa **Recargar configuracion**.

### 17.1 Estructura general

```json
{
  "window": { ... },
  "executingFeedbackMs": 800,
  "profiles": [
    { "id": "...", "name": "...", "icon": "...", "buttons": [ ... ] }
  ]
}
```

### 17.2 Bloque `window`

| Clave | Tipo | Defecto | Rango | Descripción |
|:---|:---|:---|:---|:---|
| `alwaysOnTop` | bool | `true` | — | Valor inicial de *Siempre visible* (después manda `settings.json`). |
| `columns` | int | `4` | 1 – 16 | Columnas de la rejilla. |
| `rows` | int | `3` | 1 – 12 | Filas de la rejilla. |
| `buttonSize` | int | `96` | 48 – 256 | Tamaño del botón en píxeles. |
| `spacing` | int | `8` | 0 – 48 | Espacio entre botones. |
| `opacity` | número | `0.95` | 0.2 – 1.0 | Opacidad de la ventana. |
| `theme` | texto | `"obsidian"` | `obsidian`, `cyber`, `titanium` | Tema visual. |
| `showSystemStats` | bool | `true` | — | Muestra CPU y RAM. |
| `minimizeToTray` | bool | `false` | — | ✕ / Alt+F4 ocultan en la bandeja. |
| `autoStart` | bool | `false` | — | Iniciar con Windows. |

Los valores fuera de rango se ajustan automáticamente al límite más cercano.

**Temas:**

| Tema | Aspecto |
|:---|:---|
| `obsidian` | Gris muy oscuro y neutro, pestaña activa en índigo y esquinas redondeadas (predeterminado). |
| `cyber` | Negro azulado con todo el contorno en cian neón, pestaña activa e insignias en magenta y esquinas casi rectas. |
| `titanium` | Gris metálico claro con botones plateados, bordes brillantes y acento azul acero. |

El tema cambia el fondo, la cabecera, las pestañas, los botones, las insignias, los textos y el pie. Los colores con significado propio no cambian: verde al ejecutar, rojo en error y el color de acento de cada botón.

### 17.3 `executingFeedbackMs`

Duración en milisegundos (100 – 5000, por defecto 800) de la animación de ejecución y del bloqueo anti-doble clic.

### 17.4 Perfiles (`profiles`)

| Clave | Tipo | Descripción |
|:---|:---|:---|
| `id` | texto | Identificador único (por ejemplo `"dev"`). |
| `name` | texto | Nombre visible en la pestaña. |
| `icon` | texto | Emoji o abreviatura que precede al nombre en la pestaña (por ejemplo `"💻"`). |
| `buttons` | lista | Botones del perfil. |

> **Compatibilidad:** si `config.json` no tiene `profiles` pero sí una lista `buttons` en la raíz, se carga como un perfil llamado **General**.

### 17.5 Botones

| Clave | Tipo | Obligatorio | Descripción |
|:---|:---|:---|:---|
| `id` | texto | Recomendado | Identificador único. Necesario para recordar el estado de los conmutadores. |
| `label` | texto | Recomendado | Texto principal. |
| `subLabel` | texto | No | Texto secundario. |
| `icon` | texto | No | Ruta de imagen/`.exe` o emoji ([sección 18](#18-iconos-de-los-botones)). |
| `badge` | texto | No | Insignia de la esquina. |
| `accent` | texto | No | `blue`, `emerald`, `amber`, `rose`, `cyan`, `purple`, `orange`. Si se omite, se elige según el tipo de acción. |
| `hotkey` | texto | No | Atajo global ([sección 12](#12-atajos-de-teclado-globales)). |
| `action` | objeto | **Sí** | Qué hace el botón. |

**Color automático** (cuando no se indica `accent`): `exec` → índigo, `batch` → esmeralda, `open` → azul cielo, `toggle` → ámbar.

> Solo se muestran los primeros `rows × columns` botones de cada perfil; los que sobran no aparecen ni se pueden pulsar. Si un perfil tiene más botones que huecos, aumenta filas o columnas.

### 17.6 Acciones

#### Acción `exec` — Ejecutar un programa

| Clave | Tipo | Defecto | Descripción |
|:---|:---|:---|:---|
| `type` | `"exec"` | — | — |
| `path` | texto | — | **Obligatorio.** Ruta del `.exe` (absoluta o relativa a la carpeta de la app). |
| `args` | texto | `""` | Argumentos de línea de comandos. |
| `workDir` | texto | `""` | Carpeta de trabajo. Vacía = la carpeta donde está el programa (o el script). Una ruta relativa (por ejemplo `"."`) se toma desde la carpeta de la aplicación. |
| `hidden` | bool | **`true`** | Si es `true`, el programa se inicia sin ventana. **Pon `false` para aplicaciones con interfaz.** |

```json
"action": {
  "type": "exec",
  "path": "C:\\Windows\\System32\\cmd.exe",
  "args": "/k cd /d C:\\",
  "workDir": "C:\\",
  "hidden": false
}
```

> ⚠️ Si omites `hidden`, vale `true`. Para programas como el Bloc de notas o la calculadora indica siempre `"hidden": false`.

#### Acción `batch` — Ejecutar un script `.bat` / `.cmd`

Se ejecuta con `cmd.exe /c`. Mismas claves que `exec` (`path`, `args`, `workDir`, `hidden`).

```json
"action": {
  "type": "batch",
  "path": "scripts/clean_temp.bat",
  "args": "",
  "hidden": true
}
```

Con `"hidden": true` el script se ejecuta en silencio, sin ventana negra. Con `false` verás la consola (útil para depurar; añade `pause` al final del script para que no se cierre).

#### Acción `open` — Abrir URL, carpeta, archivo o protocolo

| Clave | Tipo | Descripción |
|:---|:---|:---|
| `type` | `"open"` | — |
| `target` | texto | **Obligatorio.** URL, carpeta, documento o protocolo. |

Se abre con el programa asociado de Windows (como hacer doble clic en el Explorador).

```json
"action": { "type": "open", "target": "https://github.com" }
"action": { "type": "open", "target": "C:\\Users\\Public\\Documents" }
"action": { "type": "open", "target": "D:\\Informes\\ventas.xlsx" }
"action": { "type": "open", "target": "ms-settings:display" }
"action": { "type": "open", "target": "mailto:soporte@ejemplo.com" }
```

#### Acción `toggle` — Conmutador

| Clave | Tipo | Defecto | Descripción |
|:---|:---|:---|:---|
| `type` | `"toggle"` | — | — |
| `onAction` | objeto | — | **Obligatorio.** Acción `exec`, `batch` u `open` al encender. |
| `offAction` | objeto | — | **Obligatorio.** Acción `exec`, `batch` u `open` al apagar. |
| `defaultState` | `"on"` / `"off"` | `"off"` | Estado inicial si no hay uno guardado. |

Cada sub-acción admite sus propias claves (`path`, `args`, `workDir`, `hidden`, `target`). Un conmutador no puede contener otro conmutador.

```json
"action": {
  "type": "toggle",
  "onAction":  { "type": "batch", "path": "scripts/vpn_on.bat",  "hidden": true },
  "offAction": { "type": "batch", "path": "scripts/vpn_off.bat", "hidden": true },
  "defaultState": "off"
}
```

### 17.7 Validación al cargar

Al cargar o recargar, cada botón se comprueba:

- El tipo de acción debe ser `exec`, `batch`, `open` o `toggle`.
- En `exec` / `batch`, `path` no puede estar vacío y el archivo debe existir.
- En `open`, `target` no puede estar vacío.
- En `toggle`, se validan `onAction` y `offAction` por separado.

Un botón no válido se muestra con **borde rojo**. Al pulsarlo, el pie indica el motivo (por ejemplo `Error: Archivo no encontrado: C:\…` u `offAction: Target vacio en accion open`). El resto del panel funciona con normalidad.

### 17.8 Ejemplo completo

```json
{
  "window": {
    "alwaysOnTop": true,
    "columns": 4,
    "rows": 2,
    "buttonSize": 94,
    "spacing": 10,
    "opacity": 0.95,
    "theme": "obsidian",
    "showSystemStats": true,
    "minimizeToTray": true,
    "autoStart": false
  },
  "executingFeedbackMs": 800,
  "profiles": [
    {
      "id": "dev",
      "name": "Dev & Code",
      "icon": "💻",
      "buttons": [
        {
          "id": "cmd-terminal",
          "label": "Terminal",
          "subLabel": "CMD / Console",
          "icon": "icons/terminal.png",
          "badge": "CLI",
          "accent": "purple",
          "hotkey": "Ctrl+Alt+T",
          "action": {
            "type": "exec",
            "path": "C:\\Windows\\System32\\cmd.exe",
            "args": "/k cd /d C:\\",
            "workDir": "C:\\",
            "hidden": false
          }
        },
        {
          "id": "web-github",
          "label": "GitHub",
          "icon": "icons/web.png",
          "accent": "cyan",
          "action": { "type": "open", "target": "https://github.com" }
        }
      ]
    }
  ]
}
```

---

## 18. Iconos de los botones

El campo `icon` admite varias formas:

| Valor | Ejemplo | Resultado |
|:---|:---|:---|
| **Emoji** (hasta 4 caracteres, sin `.`, `/` ni `\`) | `"🎯"`, `"🚀"`, `"🎧"` | Se dibuja el emoji a color (fuente Segoe UI Emoji). |
| **Imagen** | `"icons/terminal.png"` | PNG (recomendado, con transparencia), JPG, BMP o GIF. |
| **Icono de Windows** | `"icons/app.ico"` | Archivo `.ico`. |
| **Ejecutable o DLL** | `"C:\\Program Files\\App\\app.exe"` | Usa el icono incrustado en el archivo. |
| **Vacío o no encontrado** | `""` | Si la acción es `exec` (o la acción ON de un conmutador), se usa el icono del programa; si no, se dibuja un símbolo según el tipo de acción. |

Consejos:

- Usa imágenes cuadradas de **128×128 o 256×256 px** con fondo transparente.
- Guárdalas en `icons\` y referéncialas con ruta relativa (`icons/mi-icono.png`): así se incluyen al exportar el perfil.
- Si una imagen no se puede leer, se registra un aviso en `streamdeck.log` y se usa el icono de respaldo.

---

## 19. Rutas: relativas, absolutas, URLs y protocolos

| Tipo | Ejemplo | Cómo se interpreta |
|:---|:---|:---|
| **Relativa** | `scripts/backup.bat`, `icons\web.png` | Respecto a la carpeta de `StreamDeckVirtual.exe`. |
| **Absoluta** | `C:\\Tools\\app.exe` | Tal cual. |
| **Red (UNC)** | `\\\\servidor\\compartido\\app.exe` | Tal cual. |
| **URL** | `https://…`, `ftp://…` | Se abre con el programa predeterminado (en `open`). |
| **Protocolo** | `ms-settings:`, `mailto:`, `steam://…`, `spotify:` | Lo gestiona la aplicación registrada para ese protocolo. |

> Las **variables de entorno** (`%USERPROFILE%`, `%APPDATA%`…) no se expanden en `path` ni en `target`. Escribe la ruta completa, o usa un script `.bat`, donde sí funcionan.

> Usa **rutas relativas** para tus recursos (`icons\`, `scripts\`): la aplicación sigue funcionando si mueves la carpeta completa y tus perfiles se pueden exportar con todo incluido.

---

## 20. Archivos `settings.json` y `streamdeck.log`

### 20.1 `settings.json`

Se crea y actualiza automáticamente. Guarda el estado de la sesión:

```json
{
  "x": 1520,
  "y": 80,
  "alwaysOnTop": true,
  "activeProfile": 1,
  "toggleStates": {
    "focus-toggle": true
  }
}
```

| Clave | Descripción |
|:---|:---|
| `x`, `y` | Posición del panel. `-1` = centrar en pantalla. |
| `alwaysOnTop` | Estado actual del pin. |
| `activeProfile` | Índice (empezando en 0) del último perfil activo. |
| `toggleStates` | Estado ON (`true`) / OFF (`false`) de cada conmutador, por su `id`. |

Para **restablecer** el estado (posición, perfil y conmutadores), cierra la aplicación con **Salir** y borra `settings.json`.

### 20.2 `streamdeck.log`

Registro de texto con fecha, hora y nivel (`INFO`, `WARN`, `ERROR`):

```text
[2026-11-22 10:15:03] [INFO] === Iniciando Stream Deck Virtual v1.0 ===
[2026-11-22 10:15:03] [INFO] Configuracion cargada. Perfiles: 2, Botones totales: 9
[2026-11-22 10:15:03] [INFO] Hotkey registrado: Ctrl+Alt+T -> Terminal
[2026-11-22 10:16:41] [ERROR] Archivo no encontrado: C:\Tools\app.exe
```

Ábrelo con clic derecho → **Abrir streamdeck.log**. Es el primer lugar donde mirar cuando algo no funciona. El archivo crece con el tiempo: puedes borrarlo sin problema con la aplicación cerrada.

---

## 21. Recetas y ejemplos prácticos

### 21.1 Abrir un proyecto en Visual Studio Code

```json
{
  "id": "vscode-proyecto",
  "label": "Mi Proyecto",
  "subLabel": "VS Code",
  "badge": "CODE",
  "accent": "blue",
  "action": {
    "type": "exec",
    "path": "C:\\Users\\TU_USUARIO\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe",
    "args": "\"D:\\Proyectos\\mi-proyecto\"",
    "hidden": false
  }
}
```

> Las rutas con espacios dentro de `args` se encierran entre comillas escapadas: `\"…\"`.

### 21.2 Ejecutar un script de PowerShell

No hay un tipo específico para `.ps1`: ejecuta `powershell.exe` con `exec`.

```json
{
  "id": "ps-backup",
  "label": "Backup",
  "badge": "PS1",
  "accent": "cyan",
  "action": {
    "type": "exec",
    "path": "C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe",
    "args": "-NoProfile -ExecutionPolicy Bypass -File scripts\\backup.ps1",
    "workDir": ".",
    "hidden": true
  }
}
```

> `"workDir": "."` hace que PowerShell arranque en la carpeta de la aplicación, de modo que la ruta relativa `scripts\backup.ps1` se encuentra. Si dejaras `workDir` vacío, arrancaría en la carpeta de `powershell.exe` y no encontraría el script (o usa la ruta absoluta del `.ps1`).

### 21.3 Script por lotes silencioso

`scripts\vaciar_papelera.bat`:

```bat
@echo off
PowerShell -NoProfile -Command "Clear-RecycleBin -Force -ErrorAction SilentlyContinue"
exit /b 0
```

```json
{
  "id": "papelera",
  "label": "Vaciar Papelera",
  "icon": "🗑",
  "accent": "rose",
  "action": { "type": "batch", "path": "scripts/vaciar_papelera.bat", "hidden": true }
}
```

### 21.4 Abrir ajustes de Windows

```json
{ "id": "pantalla", "label": "Pantalla", "icon": "🖥", "action": { "type": "open", "target": "ms-settings:display" } }
{ "id": "sonido",   "label": "Sonido",   "icon": "🔊", "action": { "type": "open", "target": "ms-settings:sound" } }
{ "id": "bt",       "label": "Bluetooth","icon": "📶", "action": { "type": "open", "target": "ms-settings:bluetooth" } }
```

Más direcciones en el [Apéndice B](#apéndice-b-direcciones-ms-settings-útiles).

### 21.5 Conmutador que inicia y detiene un programa

`scripts\obs_on.bat`:

```bat
@echo off
start "" "C:\Program Files\obs-studio\bin\64bit\obs64.exe"
```

`scripts\obs_off.bat`:

```bat
@echo off
taskkill /im obs64.exe /f >nul 2>&1
exit /b 0
```

```json
{
  "id": "obs-toggle",
  "label": "OBS",
  "subLabel": "Grabación",
  "icon": "🎥",
  "accent": "rose",
  "hotkey": "Ctrl+Alt+O",
  "action": {
    "type": "toggle",
    "onAction":  { "type": "batch", "path": "scripts/obs_on.bat",  "hidden": true },
    "offAction": { "type": "batch", "path": "scripts/obs_off.bat", "hidden": true },
    "defaultState": "off"
  }
}
```

> Un `start` dentro de `obs_on.bat` evita que el programa se lance con la carpeta de trabajo equivocada. Si OBS no encuentra sus archivos, añade `cd /d "C:\Program Files\obs-studio\bin\64bit"` antes del `start`.

### 21.6 Control multimedia con atajos

Combina botones con atajos multimedia, por ejemplo para abrir tu reproductor:

```json
{
  "id": "spotify",
  "label": "Spotify",
  "icon": "🎧",
  "hotkey": "Ctrl+Alt+M",
  "action": { "type": "open", "target": "spotify:" }
}
```

### 21.7 Un perfil "Streaming" listo para compartir

1. Crea el perfil en el Editor Visual (pestaña 2 → **+ Nuevo**).
2. Guarda iconos en `icons\` y scripts en `scripts\`, y referéncialos con rutas relativas.
3. Clic derecho → **Exportar perfil actual...** → `streaming.sdprofile`.
4. Envía el archivo. Quien lo reciba solo tiene que usar **Importar perfil...**.

---

## 22. Solución de problemas

| Síntoma | Causa probable | Solución |
|:---|:---|:---|
| **Al arrancar aparece "Error de sintaxis JSON en config.json"** | Falta una coma, comilla o llave, o sobra una coma final. | Corrige la línea indicada. Valida el archivo con un validador JSON o abre el Editor Visual cuando el archivo vuelva a ser válido. |
| **Un botón tiene borde rojo** | La ruta del programa o script no existe, o falta `target`. | Púlsalo y lee el motivo en el pie, o revisa `streamdeck.log`. Corrige la ruta y recarga. |
| **El programa se ejecuta pero no se ve** | `hidden` es `true` (es el valor por defecto). | Pon `"hidden": false` o desmarca *Ocultar ventana de consola*. |
| **Las rutas con `\` dan error de JSON** | Barras simples en JSON. | Usa `\\` o `/`. |
| **El atajo no funciona** | Otro programa ya lo usa, o el botón está en otro perfil. | Mira si el botón tiene `⚠ HK`. Comprueba que su perfil esté activo. Prueba otra combinación. |
| **Aparece "⚠ N atajo(s) no se pudieron registrar"** | Conflictos de atajos. | Revisa `streamdeck.log`; cambia las combinaciones repetidas. |
| **No encuentro el panel** | Está oculto en la bandeja o fuera de la pantalla. | Doble clic en el icono de la bandeja, o vuelve a ejecutar el `.exe`. Si sigue fuera de la pantalla, cierra la app y pon `"x": -1, "y": -1` en `settings.json`. |
| **El ✕ no cierra la aplicación** | `minimizeToTray` activado. | Usa **Salir** en el menú contextual o en el de la bandeja. |
| **No veo el icono en la bandeja** | Está en los iconos ocultos. | Pulsa la flecha **^** junto al reloj. Puedes arrastrarlo a la zona visible. |
| **"Iniciar con Windows" no arranca la app** | Se movió o borró la carpeta, o está desactivado en el Administrador de tareas. | Abre la app una vez desde su nueva ubicación. Revisa *Administrador de tareas → Inicio*. |
| **Error al exportar o importar** | PowerShell bloqueado o no disponible, archivo dañado, o falta de permisos en la carpeta. | Comprueba que `powershell.exe` funciona, que el `.sdprofile` no está dañado y que puedes escribir en la carpeta de destino. |
| **Un perfil importado no encuentra un programa** | Los `.exe` y rutas absolutas no se incluyen en el paquete. | Instala el programa en la misma ruta o edita el botón. |
| **El LED del conmutador no coincide con la realidad** | El estado se cambió por fuera de la aplicación. | Pulsa el conmutador para resincronizarlo. |
| **El conmutador olvida su estado al reiniciar** | El botón no tiene `id`. | Añade un `id` único. |
| **Un icono no aparece** | Ruta incorrecta o formato no soportado. | Revisa el aviso en `streamdeck.log`; usa PNG. |
| **Los cambios hechos a mano no se ven** | No se recargó la configuración. | Clic derecho → **Recargar configuracion**. |
| **Un script no hace lo esperado** | Errores ocultos con `hidden: true`. | Pon `hidden: false` y añade `pause` al final del script para ver los mensajes. |
| **Faltan botones en el panel** | Hay más botones que huecos en la rejilla. | Aumenta `rows` o `columns`, o reparte los botones en varios perfiles. |

---

## 23. Preguntas frecuentes

**¿Necesito permisos de administrador?**
No. La aplicación y el inicio automático funcionan con un usuario estándar. Si un botón lanza un programa que pide elevación, Windows mostrará su propio aviso de Control de cuentas de usuario.

**¿Puedo tener la aplicación en una memoria USB?**
Sí, es portátil. Usa rutas relativas para iconos y scripts. Evita activar *Iniciar con Windows* desde una unidad extraíble.

**¿Se pierde mi configuración al actualizar?**
No, si conservas `config.json`, `settings.json`, `icons\` y `scripts\`. Haz una copia antes de sustituir el ejecutable, o exporta tus perfiles.

**¿Puedo usar el mismo atajo en dos perfiles?**
Sí. Solo están activos los atajos del perfil actual.

**¿Por qué el panel no aparece en la barra de tareas?**
Es una ventana de herramientas flotante, pensada para estar siempre a mano sin ocupar espacio en la barra. Usa la bandeja del sistema o vuelve a ejecutar el `.exe` para mostrarla.

**¿Cuántos botones puedo tener?**
Hasta 16 columnas × 12 filas por perfil y tantos perfiles como quieras. Los atajos globales están limitados a 100 por perfil.

**¿Puedo editar `config.json` mientras la aplicación está abierta?**
Sí. Guarda el archivo y usa **Recargar configuracion**. No lo edites a mano mientras el Editor Visual está abierto, porque al guardar desde el editor se sobrescribirían tus cambios.

**¿Qué pasa si reordeno botones arrastrando?**
El nuevo orden se guarda en `config.json` al instante. Si tenías el archivo abierto en un editor de texto, recárgalo antes de seguir editándolo.

---

## 24. Desinstalación

1. Si tienes activado *Iniciar con Windows*, **desactívalo primero** (clic derecho → *Iniciar con Windows*) para eliminar la entrada del registro.
2. Cierra la aplicación con **Salir**.
3. Borra la carpeta de la aplicación.

Si ya borraste la carpeta sin desactivar el inicio automático, elimina la entrada desde **Administrador de tareas → Inicio**, o borra el valor `StreamDeckVirtual` de `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run` con el Editor del Registro.

La aplicación no deja otros archivos fuera de su carpeta.

---

## 25. Apéndices

### Apéndice A: Resumen de controles

| Acción | Cómo |
|:---|:---|
| Ejecutar botón | Clic izquierdo |
| Ejecutar con teclado | Atajo global asignado |
| Cambiar de perfil | Clic en la pestaña, o clic derecho → *Cambiar Perfil* |
| Mover el panel | Arrastrar desde una zona vacía de la cabecera |
| Reordenar botones | Arrastrar un botón sobre otro |
| Cancelar reordenación | **Esc** |
| Siempre visible | **📌** en la cabecera |
| Menú de opciones | Clic derecho en el panel |
| Ocultar en la bandeja | Menú → *Ocultar en la bandeja*, o ✕ con `minimizeToTray` |
| Mostrar desde la bandeja | Doble clic en el icono, o volver a ejecutar el `.exe` |
| Cerrar del todo | Menú → *Salir* |
| Arrancar oculto | `StreamDeckVirtual.exe --tray` |

### Apéndice B: Direcciones `ms-settings:` útiles

| Dirección | Abre |
|:---|:---|
| `ms-settings:` | Página principal de Configuración |
| `ms-settings:display` | Pantalla |
| `ms-settings:sound` | Sonido |
| `ms-settings:notifications` | Notificaciones |
| `ms-settings:quiethours` | Asistente de concentración / No molestar |
| `ms-settings:bluetooth` | Bluetooth y dispositivos |
| `ms-settings:network-status` | Estado de red |
| `ms-settings:network-wifi` | Wi-Fi |
| `ms-settings:personalization` | Personalización |
| `ms-settings:colors` | Colores (modo claro/oscuro) |
| `ms-settings:powersleep` | Inicio/apagado y suspensión |
| `ms-settings:batterysaver` | Ahorro de batería |
| `ms-settings:appsfeatures` | Aplicaciones instaladas |
| `ms-settings:defaultapps` | Aplicaciones predeterminadas |
| `ms-settings:windowsupdate` | Windows Update |
| `ms-settings:privacy-microphone` | Privacidad del micrófono |
| `ms-settings:privacy-webcam` | Privacidad de la cámara |
| `ms-settings:printers` | Impresoras y escáneres |
| `ms-settings:dateandtime` | Fecha y hora |
| `ms-settings:storagesense` | Almacenamiento |

Disponibilidad según la versión de Windows.

### Apéndice C: Colores de acento

| Valor | Color |
|:---|:---|
| `blue` | Azul `#3B82F6` |
| `emerald` | Esmeralda `#10B981` |
| `amber` | Ámbar `#F59E0B` |
| `rose` | Rosa `#F43F5E` |
| `cyan` | Cian `#06B6D4` |
| `purple` | Púrpura `#A855F7` |
| `orange` | Naranja `#F97316` |

### Apéndice D: Programas del sistema habituales

| Programa | Ruta |
|:---|:---|
| Símbolo del sistema | `C:\\Windows\\System32\\cmd.exe` |
| PowerShell | `C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe` |
| Bloc de notas | `C:\\Windows\\System32\\notepad.exe` |
| Calculadora | `C:\\Windows\\System32\\calc.exe` |
| Administrador de tareas | `C:\\Windows\\System32\\Taskmgr.exe` |
| Paint | `C:\\Windows\\System32\\mspaint.exe` |
| Recortes | `C:\\Windows\\System32\\SnippingTool.exe` |
| Panel de control | `C:\\Windows\\System32\\control.exe` |
| Explorador | `C:\\Windows\\explorer.exe` |
| Editor del Registro | `C:\\Windows\\regedit.exe` |

---

*Stream Deck Virtual v1.0 — Manual de usuario.*
