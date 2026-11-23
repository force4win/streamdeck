# Manual de Usuario — Stream Deck Virtual para Windows (v1.0)

> Panel flotante de botones para lanzar programas, scripts, páginas web, carpetas, ajustes de Windows, atajos de teclado, macros y controles de audio con un solo clic o con un atajo global.

---

## Índice

1. [¿Qué es Stream Deck Virtual?](#1-qué-es-stream-deck-virtual)
2. [Requisitos](#2-requisitos)
3. [Instalación y archivos de la aplicación](#3-instalación-y-archivos-de-la-aplicación)
4. [Primer arranque](#4-primer-arranque)
5. [Conociendo la interfaz](#5-conociendo-la-interfaz)
6. [Uso básico: ejecutar botones](#6-uso-básico-ejecutar-botones)
7. [Mover, fijar y escalar la ventana](#7-mover-fijar-y-escalar-la-ventana)
8. [Perfiles (pestañas)](#8-perfiles-pestañas)
9. [Reordenar botones arrastrando](#9-reordenar-botones-arrastrando)
10. [Menú contextual (clic derecho)](#10-menú-contextual-clic-derecho)
11. [Icono en la bandeja del sistema](#11-icono-en-la-bandeja-del-sistema)
12. [Atajos de teclado globales](#12-atajos-de-teclado-globales)
13. [Botones conmutadores (On/Off)](#13-botones-conmutadores-onoff)
14. [Iniciar con Windows](#14-iniciar-con-windows)
15. [Exportar e importar perfiles (.sdprofile)](#15-exportar-e-importar-perfiles-sdprofile)
16. [Enviar teclas y texto (keys)](#16-enviar-teclas-y-texto-keys)
17. [Macros: varias acciones en un botón (multi)](#17-macros-varias-acciones-en-un-botón-multi)
18. [Control de audio (audio)](#18-control-de-audio-audio)
19. [Páginas dentro de un perfil](#19-páginas-dentro-de-un-perfil)
20. [Crear botones arrastrando archivos](#20-crear-botones-arrastrando-archivos)
21. [El Editor Visual de configuración](#21-el-editor-visual-de-configuración)
22. [Referencia completa de `config.json`](#22-referencia-completa-de-configjson)
23. [Iconos de los botones](#23-iconos-de-los-botones)
24. [Rutas, variables de entorno, URLs y protocolos](#24-rutas-variables-de-entorno-urls-y-protocolos)
25. [Archivos `settings.json` y `streamdeck.log`](#25-archivos-settingsjson-y-streamdecklog)
26. [Recetas y ejemplos prácticos](#26-recetas-y-ejemplos-prácticos)
27. [Solución de problemas](#27-solución-de-problemas)
28. [Preguntas frecuentes](#28-preguntas-frecuentes)
29. [Desinstalación](#29-desinstalación)
30. [Apéndices](#30-apéndices)

---

## 1. ¿Qué es Stream Deck Virtual?

**Stream Deck Virtual** es una aplicación nativa de Windows que muestra un panel flotante con una rejilla de botones configurables. Cada botón puede:

- **Ejecutar un programa** (`.exe`) con argumentos y carpeta de trabajo.
- **Ejecutar un script por lotes** (`.bat` / `.cmd`), opcionalmente sin mostrar la consola.
- **Abrir** una página web, una carpeta, un documento o un ajuste de Windows (`ms-settings:`).
- **Enviar teclas o escribir texto** en la aplicación que estabas usando (por ejemplo `Ctrl+Shift+M` para silenciarte en una reunión).
- **Ejecutar una macro**: varias acciones seguidas, con pausas entre ellas.
- **Controlar el audio**: silenciar el sonido o el micrófono y subir, bajar o fijar el volumen.
- **Conmutar** entre dos acciones (encender / apagar), recordando su estado.

Además ofrece:

| Función | Descripción breve |
|:---|:---|
| Perfiles | Varias rejillas de botones intercambiables con un clic en las pestañas. |
| Cambio automático de perfil | Activa un perfil al pasar a cierta aplicación (por ejemplo, VS Code). |
| Páginas | Si un perfil tiene más botones que huecos, se reparten en páginas. |
| Atajos globales | Lanza un botón, o muestra/oculta el panel, con una combinación de teclas. |
| Bandeja del sistema | El panel puede ocultarse y seguir funcionando junto al reloj. |
| Inicio automático | Arranca con Windows, oculto en la bandeja. |
| Exportar / Importar | Comparte perfiles completos (con iconos y scripts) en un archivo `.sdprofile`. |
| Editor visual | Configura todo sin tocar el JSON; también desde el clic derecho de cada botón. |
| Arrastrar y soltar | Suelta archivos, accesos directos o carpetas sobre el panel para crear botones. |
| Recarga automática | Los cambios en `config.json` se aplican solos al guardar el archivo. |
| Telemetría | Muestra el uso de CPU y RAM en el propio panel. |
| Temas y escala | Tres estilos visuales (Obsidian, Cyber, Titanium) y zoom de la interfaz. |

La aplicación es **portátil**: no necesita instalación, no requiere permisos de administrador y guarda toda su configuración en la misma carpeta que el ejecutable. Consume muy poca memoria y las acciones se lanzan en segundo plano, por lo que el panel nunca se congela.

---

## 2. Requisitos

| Requisito | Detalle |
|:---|:---|
| Sistema operativo | Windows 10 (versión 1803 o superior) o Windows 11, 64 bits. |
| Permisos | Usuario estándar. No se necesita ser administrador. |
| Espacio | Menos de 5 MB (sin contar tus iconos y scripts). |

> En Windows 11 el panel aprovecha los efectos modernos (esquinas redondeadas, modo oscuro). En Windows 10 funciona igual, con un aspecto ligeramente más plano. El panel se adapta al escalado de pantalla de Windows (125 %, 150 %…) en cada monitor.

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
├── streamdeck.log.1        ← registro anterior (cuando el actual supera 1 MB)
├── icons\                  ← imágenes para los botones
└── scripts\                ← tus scripts .bat / .cmd / .ps1
```

| Archivo | ¿Lo editas tú? | Para qué sirve |
|:---|:---|:---|
| `config.json` | Sí (a mano o con el Editor Visual) | Define ventana, perfiles y botones. Los cambios se aplican solos al guardar. |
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

- **💻 Dev & Code**: Terminal (con atajo `Ctrl+Alt+T`), Limpiar Temp, GitHub, Bloc de notas y la macro **Jornada** (abre GitHub y el Bloc de notas).
- **⚡ Sistema & Tools**: Calculadora, Documentos, Configuración, Administrador de tareas, el conmutador **Modo Foco** y **Recorte** (envía `Win+Shift+S`).

### Una sola instancia

Solo puede haber un Stream Deck Virtual abierto a la vez. Si vuelves a ejecutar `StreamDeckVirtual.exe` mientras ya está en marcha (por ejemplo, oculto en la bandeja), **no se abre una segunda copia**: la ventana existente se muestra y pasa al frente.

> El panel no aparece en la barra de tareas (es una ventana de herramientas). Para encontrarlo cuando está oculto, usa el icono de la bandeja, el atajo del panel ([12.5](#125-atajo-para-mostrar-u-ocultar-el-panel)) o vuelve a ejecutar el `.exe`.

---

## 5. Conociendo la interfaz

```text
┌──────────────────────────────────────────────────────────────┐
│ [SD] [💻 Dev & Code] [⚡ Sistema & Tools]   CPU 12%   📌   ✕   │  ← Cabecera
├──────────────────────────────────────────────────────────────┤
│  ┌───────┐  ┌───────┐  ┌───────┐  ┌───────┐                  │
│  │  CLI  │  │  .bat │  │  Web  │  │  TXT  │  ← insignia      │
│  │  >_   │  │  🧹   │  │  🌐   │  │  📝   │  ← icono         │
│  │Terminal│ │Limpiar│  │GitHub │  │Bloc N.│  ← etiqueta      │
│  │CMD/Con│  │clean_…│  │Repos… │  │Editor…│  ← sub-etiqueta  │
│  └───────┘  └───────┘  └───────┘  └───────┘                  │  ← Rejilla
├──────────────────────────────────────────────────────────────┤
│ ● Listo • Stream Deck Virtual activo      ◀ 1/2 ▶  RAM: 8123 MB│  ← Pie
└──────────────────────────────────────────────────────────────┘
```

### 5.1 Cabecera

| Elemento | Función |
|:---|:---|
| **Marca** | "STREAM DECK", o "SD" cuando hace falta espacio para las pestañas. |
| **Pestañas de perfil** | Un clic cambia al perfil. Muestran su icono (también emojis) y su nombre; si no caben, el nombre se recorta con "…". |
| **CPU xx%** | Uso actual del procesador (se actualiza cada 2 segundos). Se puede ocultar. |
| **📌 Pin** | Activa o desactiva *Siempre visible* (el panel flota sobre las demás ventanas). |
| **✕ Cerrar** | Cierra la aplicación, o la oculta en la bandeja si tienes activado *Minimizar a la bandeja*. |
| **Zona vacía** | Mantén pulsado y arrastra para mover el panel. |

### 5.2 Rejilla de botones

Cada botón puede mostrar:

- **Icono**: imagen, emoji, el icono del programa o un dibujo automático según el tipo de acción.
- **Etiqueta** (texto principal) y **sub-etiqueta** (descripción corta).
- **Insignia** en la esquina superior derecha (por ejemplo `CLI`, `.bat`, `Web`).
- **Color de acento**: el color del brillo y el borde al pasar el ratón o al ejecutar.
- **Indicadores especiales**:

| Indicador | Significado |
|:---|:---|
| `ON` / `OFF` + **LED** abajo a la izquierda | Conmutador encendido / apagado. |
| `×3` | Macro con 3 pasos. |
| `45%`, `MUTE`, `MIC` / `MIC OFF` + **LED** | Estado real del audio en los botones de audio. |
| `⚠` | El botón pide confirmación antes de ejecutarse. |
| `⚠ HK` (ámbar) | Su atajo de teclado no se pudo registrar. |
| **Borde rojo** | La configuración del botón no es válida (por ejemplo, el programa no existe). |

> Las insignias automáticas solo aparecen si el botón no tiene una insignia propia (salvo `⚠ HK` y `ON`/`OFF`, que siempre se muestran).

### 5.3 Pie del panel

- **Mensaje de estado** a la izquierda: `Listo`, `Ejecutando: …`, `Error: …`, `Perfil activo: …`, etc. Siempre en una línea; los mensajes largos terminan en "…".
- **Indicador de página** `◀ 1/2 ▶` cuando el perfil tiene varias páginas ([sección 19](#19-páginas-dentro-de-un-perfil)).
- **RAM usada** del sistema a la derecha (si la telemetría está activada).

---

## 6. Uso básico: ejecutar botones

1. Pasa el ratón sobre un botón: se ilumina con su color de acento.
2. Haz **clic izquierdo** (pulsar y soltar sobre el mismo botón).
3. El botón muestra una **animación de ejecución** (destello y borde verde) durante 800 ms (configurable). Las macros mantienen la animación hasta terminar.

### Estados visuales de un botón

| Estado | Aspecto | Significado |
|:---|:---|:---|
| Reposo | Normal | Listo para usar. |
| Hover | Iluminado con el color de acento | El ratón está encima. |
| Pulsado | Ligeramente hundido | Mantienes el clic. |
| Ejecutando | Borde verde y destello animado | La acción se lanzó correctamente (o la macro sigue en curso). |
| Error | Borde rojo | La acción falló o el botón está mal configurado. El motivo aparece en el pie y en el log. |

### Protección contra doble clic

Mientras un botón muestra la animación de ejecución, **ignora nuevas pulsaciones**. Así se evita abrir el mismo programa dos veces por accidente. La duración se ajusta con `executingFeedbackMs` (entre 100 y 5000 ms).

### Cancelar una pulsación

Si pulsas un botón y, sin soltar, sacas el ratón fuera de él, al soltar **no se ejecuta nada**.

### Pedir confirmación (botones peligrosos)

Para botones que apagan el equipo, borran archivos o hacen algo difícil de deshacer, activa **Pedir confirmación** en el Editor Visual (o `"confirm": true` en `config.json`). Antes de ejecutarse aparece:

> **Confirmar acción** — ¿Ejecutar «Apagar equipo»?  **[Sí]  [No]**

El botón seleccionado por defecto es **No**. Funciona igual con el clic y con los atajos de teclado. Si respondes *No*, el pie muestra "Acción cancelada".

---

## 7. Mover, fijar y escalar la ventana

- **Mover**: mantén pulsado el botón izquierdo sobre una zona vacía de la cabecera y arrastra. Puedes llevar el panel a cualquier monitor.
- **Posición recordada**: al soltar, la posición se guarda en `settings.json`; la próxima vez el panel aparecerá en el mismo sitio.
- **Siempre dentro de la pantalla**: si desconectas un monitor o cambias la resolución, el panel se recoloca solo dentro del área visible (respetando la barra de tareas).
- **Siempre visible**: pulsa el **📌** de la cabecera o usa *Siempre visible (Always on Top)* en el menú contextual. Esta preferencia también se recuerda.
- **Escalado de Windows**: el panel se adapta automáticamente al escalado de cada monitor (100 %, 125 %, 150 %…) y se redimensiona al moverlo entre monitores con distinto escalado.
- **Zoom propio**: en el Editor Visual → *Escala interfaz* (75 % – 200 %), o `"uiScale"` en `config.json`, puedes agrandar o reducir todo el panel, por encima del escalado de Windows.
- **Volver a centrar**: cierra la aplicación, abre `settings.json` y pon `"x": -1, "y": -1`.

> El tamaño de la ventana no se cambia arrastrando bordes: se calcula a partir de las filas, columnas, tamaño de botón, espaciado y escala configurados.

### Modo vertical (compacto)

Si configuras una rejilla estrecha, por ejemplo **1 columna** y varias filas, el panel se convierte en una **tira vertical** del ancho justo de los botones:

```text
┌──────────┐
│ ●   📌 ✕ │  ← LED, pin y cerrar
│‹💻 Dev… ›│  ← selector de perfil
│   • •    │
├──────────┤
│ ┌──────┐ │
│ │  >_  │ │
│ │Termin│ │
│ └──────┘ │
│ ┌──────┐ │
│ │  🌐  │ │
│ │GitHub│ │
│ └──────┘ │
│    …     │
├──────────┤
│ ● ◀1/2▶  │  ← estado o página
└──────────┘
```

- Se activa **solo** cuando la rejilla mide menos de unos 300 px de ancho (1 columna, o 2 columnas de botones medianos). No hay que tocar nada más.
- Las pestañas se sustituyen por un **selector de perfil**: **‹** y **›** pasan al perfil anterior / siguiente, y un clic en el nombre abre la lista de perfiles. Los puntos indican en qué perfil estás.
- La **rueda del ratón sobre la cabecera** también cambia de perfil (en cualquier modo).
- El pie muestra el estado recortado o, si hay varias páginas, `◀ 1/2 ▶` centrado. La CPU y la RAM no se muestran en este modo.
- Para pasar de horizontal a vertical rápidamente: clic derecho → **Girar panel** (intercambia filas y columnas, p. ej. 4×2 → 2×4). Para una sola columna, pon *Columnas = 1* en el Editor Visual.

---

## 8. Perfiles (pestañas)

Un **perfil** es una rejilla completa de botones. Sirven para separar contextos: *Trabajo*, *Streaming*, *Sistema*, *Juegos*…

### Cambiar de perfil

- Clic en su **pestaña** de la cabecera (en el [modo vertical](#modo-vertical-compacto), con **‹ ›** o clic en el nombre del selector), o
- **Rueda del ratón** sobre la cabecera, o
- Clic derecho → **Cambiar Perfil** → elige uno (el activo aparece marcado), o
- **Automáticamente**, al pasar a una aplicación asociada (ver abajo).

El perfil activo se recuerda entre sesiones.

> **Importante:** los atajos de teclado globales solo funcionan para los botones del **perfil activo**. Al cambiar de perfil, los atajos cambian con él (ver [sección 12](#12-atajos-de-teclado-globales)).

### Cambio automático según la aplicación activa

Puedes asociar aplicaciones a un perfil para que se active solo cuando pasas a ellas:

- **Editor Visual → 2. Perfiles →** *Apps que activan este perfil*: escribe los nombres de los ejecutables separados por comas, por ejemplo `Code.exe, WindowsTerminal.exe`.
- O en `config.json`: `"autoSwitch": ["Code.exe", "WindowsTerminal.exe"]` dentro del perfil.

Reglas:

- Se compara el **nombre del ejecutable** de la ventana activa, sin distinguir mayúsculas (`code.exe` = `Code.exe`).
- Si la aplicación activa no coincide con ninguna regla, **se mantiene el perfil actual**.
- El pie indica el cambio: *Perfil automático: Dev & Code (Code.exe)*.
- Para desactivar la función por completo: Editor Visual → 1. Apariencia → desmarca *Cambiar de perfil según la aplicación activa* (o `"autoSwitchProfiles": false`).

> Para saber el nombre exacto del ejecutable de una aplicación, abre el **Administrador de tareas → Detalles** y mira la columna *Nombre*.

### Crear, renombrar, duplicar, ordenar y eliminar perfiles

Se hace desde el **Editor Visual → pestaña "2. Perfiles"** (ver [sección 21.2](#212-pestaña-2-perfiles)) o editando la lista `profiles` en `config.json`.

---

## 9. Reordenar botones arrastrando

Puedes cambiar el orden de los botones directamente en el panel:

1. Mantén pulsado un botón y **muévelo** (más de unos 5 píxeles), o mantenlo pulsado unos instantes y empieza a moverlo.
2. El cursor cambia a una mano y aparece una "copia fantasma" del botón siguiendo al ratón. El pie muestra `Reordenando: …`.
3. Suelta sobre **otro botón** de la página visible: ambos **intercambian su posición**.
4. Para cancelar, pulsa **Esc** o suelta fuera de la rejilla.

El nuevo orden se guarda automáticamente en `config.json`, y los atajos de teclado se reasignan a sus botones correctamente.

> Un botón que se está ejecutando (animación activa) no se puede arrastrar hasta que termine.

> ¿Quieres **añadir** botones arrastrando desde el Explorador? Ver [sección 20](#20-crear-botones-arrastrando-archivos).

---

## 10. Menú contextual (clic derecho)

Haz **clic derecho** en cualquier parte del panel. Si lo haces **sobre un botón** o **sobre un hueco vacío**, la primera opción depende de lo que haya debajo:

| Opción | Dónde aparece | Qué hace |
|:---|:---|:---|
| **✎ Editar «Etiqueta»...** | Sobre un botón | Abre el Editor Visual directamente en ese botón. |
| **+ Añadir botón aquí...** | Sobre un hueco vacío | Abre el Editor Visual con un botón nuevo ya creado y seleccionado. |
| **Cambiar Perfil ▸** | Siempre | Submenú con todos los perfiles; el activo aparece marcado. |
| **Girar panel (4×2 → 2×4)** | Siempre | Intercambia filas y columnas y lo guarda; con rejillas estrechas el panel pasa al [modo vertical](#modo-vertical-compacto). |
| **Configuración visual (Editor GUI)...** | Siempre | Abre el Editor Visual ([sección 21](#21-el-editor-visual-de-configuración)). |
| **Recargar configuracion (config.json)** | Siempre | Vuelve a leer `config.json` (normalmente no hace falta: se recarga solo). |
| **Siempre visible (Always on Top)** ✓ | Siempre | Activa/desactiva que el panel flote sobre las demás ventanas. |
| **Iniciar con Windows** ✓ | Siempre | Activa/desactiva el arranque automático ([sección 14](#14-iniciar-con-windows)). |
| **Exportar perfil actual...** | Siempre | Guarda el perfil activo en un archivo `.sdprofile`. |
| **Importar perfil...** | Siempre | Añade un perfil desde un archivo `.sdprofile`. |
| **Editar config.json (Manual)** | Siempre | Abre `config.json` en tu editor de texto predeterminado. |
| **Abrir streamdeck.log** | Siempre | Abre el registro de actividad. |
| **Ocultar en la bandeja del sistema** | Siempre | Esconde el panel; sigue funcionando en segundo plano. |
| **Salir** | Siempre | Cierra la aplicación por completo (siempre, aunque *Minimizar a la bandeja* esté activo). |

### Recarga automática de `config.json`

Si editas `config.json` con cualquier editor de texto, **los cambios se aplican solos** uno o dos segundos después de guardar el archivo.

- Si el archivo tiene un error de sintaxis, **no aparece ningún cuadro de diálogo**: se mantiene la configuración anterior y el pie muestra, por ejemplo, *⚠ Error en config.json, se mantiene la anterior: line 12, column 5…*. Corrige y guarda de nuevo.
- La recarga automática se pausa mientras el Editor Visual está abierto o mientras arrastras un botón.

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
- el **atajo del panel** ([12.5](#125-atajo-para-mostrar-u-ocultar-el-panel)), o
- Activa **`minimizeToTray`** (Editor Visual → *Minimizar a la bandeja del sistema al cerrar*). Con esta opción, el botón **✕** y **Alt+F4** **ocultan** el panel en lugar de cerrar la aplicación.

La primera vez que ocultas el panel en cada sesión aparece una notificación: *"Sigue ejecutándose en la bandeja. Doble clic para mostrar el panel."*

Con el panel oculto, **los atajos globales siguen funcionando**.

> Para cerrar la aplicación de verdad con `minimizeToTray` activo, usa **Salir** (menú del panel o de la bandeja).

> Si el Explorador de Windows se reinicia (por ejemplo, tras un bloqueo), el icono de la bandeja vuelve a aparecer automáticamente.

---

## 12. Atajos de teclado globales

Puedes asignar a cada botón una combinación de teclas que lo ejecute **desde cualquier aplicación**, aunque el panel esté oculto o detrás de otras ventanas.

### 12.1 Asignar un atajo con el Editor Visual

1. Abre el **Editor Visual** → pestaña **3. Botones y Acciones** (o clic derecho sobre el botón → *Editar*).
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
  "action": { "type": "exec", "path": "C:\\Windows\\System32\\cmd.exe", "hidden": false }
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

> La misma sintaxis se usa para las acciones que **envían** teclas ([sección 16](#16-enviar-teclas-y-texto-keys)).

### 12.4 Reglas y limitaciones

- **Solo el perfil activo**: al cambiar de perfil se desactivan los atajos del anterior y se activan los del nuevo. Dos perfiles distintos pueden usar la misma combinación.
- **Todas las páginas**: los atajos funcionan para cualquier botón del perfil activo, esté en la página que esté.
- **Máximo 100 atajos** por perfil.
- **Atajos en conflicto**: si otra aplicación (o Windows) ya usa la combinación, o si dos botones del mismo perfil la repiten, no se puede registrar. El botón muestra la insignia **`⚠ HK`**, el pie muestra cuántos atajos fallaron y el detalle queda en `streamdeck.log`. Elige otra combinación.
- **Sin modificadores**: un atajo como `F9` funciona, pero **bloquea esa tecla en todo el sistema** mientras la aplicación esté abierta. El editor te avisa de ello.
- Mantener pulsada la combinación **no repite** la acción.
- Combinaciones reservadas por Windows (como `Ctrl+Alt+Supr` o muchas de `Win+letra`) no se pueden usar.

### 12.5 Atajo para mostrar u ocultar el panel

Además de los atajos de cada botón, puedes definir uno para el propio panel:

- **Editor Visual → 1. Apariencia →** *Atajo mostrar / ocultar panel* → **[Grabar]**, o
- `config.json`: `"window": { "toggleHotkey": "Ctrl+Alt+S" }` (vacío = desactivado).

Comportamiento:

| Situación del panel | Al pulsar el atajo |
|:---|:---|
| Oculto en la bandeja | Se muestra y pasa al frente. |
| Visible pero detrás de otras ventanas | Pasa al frente. |
| Visible y al frente | Se oculta en la bandeja. |

Si no se puede registrar (otra aplicación lo usa), el pie lo indica y el detalle queda en el log.

---

## 13. Botones conmutadores (On/Off)

Un **conmutador** (`toggle`) es un botón con **dos acciones**: una para *encender* y otra para *apagar*. Cada pulsación alterna entre ellas.

### 13.1 Cómo se comporta

- Si está en **OFF** y lo pulsas, ejecuta la **acción ON** y pasa a ON.
- Si está en **ON** y lo pulsas, ejecuta la **acción OFF** y pasa a OFF.
- **El estado solo cambia si la acción se ejecuta correctamente.** Si falla, el botón muestra error y conserva su estado.
- El estado se **guarda en `settings.json`** y se restaura al reiniciar la aplicación.
- La primera vez se usa el **estado inicial** configurado (`defaultState`).
- Las acciones ON y OFF pueden ser de tipo `exec`, `batch`, `open`, `keys` o `audio`.

### 13.2 Aspecto visual

| Estado | Aspecto |
|:---|:---|
| **ON** | LED verde brillante en la esquina inferior izquierda, insignia `ON`, borde y brillo con el color de acento. |
| **OFF** | LED rojo tenue, insignia `OFF` y colores atenuados. |

Si el conmutador no tiene color de acento, se usa **ámbar**. Si no tiene icono, se dibuja un interruptor.

### 13.3 Crear un conmutador con el Editor Visual

1. Pestaña **3. Botones y Acciones** → selecciona o añade un botón.
2. **Tipo de Acción**: *Conmutador On/Off (toggle)*.
3. **Acción ON**: programa, script, URL, carpeta o combinación de teclas que se ejecuta al encender.
4. **Acción OFF**: lo que se ejecuta al apagar.
5. Marca **Estado inicial: encendido (ON)** si quieres que empiece en ON.
6. **Guardar Cambios**.

El editor deduce el tipo de cada sub-acción por el texto:

| Texto introducido | Tipo deducido |
|:---|:---|
| Una combinación de teclas válida (`Ctrl+Shift+M`) | `keys` (enviar teclas) |
| Termina en `.exe` o `.com` | `exec` (ejecutar programa) |
| Termina en `.bat` o `.cmd` | `batch` (script) |
| URL, protocolo (`ms-settings:`…), carpeta u otro archivo | `open` |

> En el Editor Visual, **Argumentos**, **Carpeta Trabajo** y **Ocultar ventana** se comparten entre ON y OFF. Si necesitas valores distintos para cada acción, edita `config.json` a mano (ver [22.6](#226-acciones)).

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

> Stream Deck Virtual **no comprueba** el estado real del sistema: solo recuerda qué acción ejecutó por última vez. Si cambias algo por fuera, el LED puede no coincidir. Púlsalo una vez para resincronizarlo. (Los botones de **audio**, en cambio, sí muestran el estado real: [sección 18](#18-control-de-audio-audio).)

---

## 14. Iniciar con Windows

Con esta opción, Stream Deck Virtual se abre al iniciar sesión, **directamente oculto en la bandeja**, listo para usar con atajos o con doble clic en su icono.

### Activar o desactivar

- Clic derecho en el panel (o en el icono de la bandeja) → **Iniciar con Windows**, o
- Editor Visual → pestaña 1 → **Iniciar con Windows (arranca oculto en la bandeja)** → *Guardar Cambios*, o
- `config.json` → `"window": { "autoStart": true }` (se aplica al guardar).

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

- Los iconos de imagen y los scripts con **ruta relativa** se copian dentro del paquete y sus referencias se reescriben (también los usados en los pasos de una macro).
- Los **programas** (`.exe`) y las rutas **absolutas** (`C:\…`) no se copian; se exportan tal cual. En el otro equipo deben existir en la misma ruta.
- Las rutas con **variables de entorno** (`%APPDATA%\…`) se exportan tal cual: ya son portables.
- Las URLs, carpetas y protocolos se exportan sin cambios.

La compresión la hace la propia aplicación (no necesita PowerShell) y admite nombres con acentos, `ñ` o emojis.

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

> **Seguridad:** un perfil importado puede contener scripts, programas, macros y botones que envían teclas. Revísalos antes de pulsarlos si el archivo no viene de una fuente de confianza. La aplicación rechaza paquetes que intenten escribir fuera de sus carpetas o que ocupen más de 200 MB descomprimidos.

---

## 16. Enviar teclas y texto (keys)

Un botón de tipo **`keys`** pulsa combinaciones de teclas o escribe texto **en la aplicación que estabas usando**. Ejemplos:

- `Ctrl+Shift+M`: activar/desactivar el micrófono en Teams.
- `Alt+A`: silenciarte en Zoom.
- `Win+Shift+S`: abrir la herramienta de recortes de Windows.
- Escribir una firma, un saludo o un texto que repites a menudo.

### 16.1 Cómo funciona

- Al **hacer clic** en el botón, el panel devuelve el foco a la **última ventana que estabas usando** y envía allí las teclas.
- Al usar un **atajo global**, las teclas van a la ventana activa. La aplicación espera a que sueltes tus propias teclas modificadoras (`Ctrl`, `Alt`…) para que no se mezclen.
- Se pueden encadenar varias combinaciones separadas por comas: `Ctrl+C, Alt+Tab, Ctrl+V`.
- El texto se escribe tal cual, con acentos, `ñ`, símbolos y emojis. Un salto de línea equivale a pulsar **Enter** y un tabulador a **Tab**.

### 16.2 Crear un botón de teclas con el Editor Visual

1. **Tipo de Acción**: *Enviar teclas (keys)*.
2. En **Teclas o texto a escribir** escribe:
   - una combinación o secuencia (`Ctrl+Shift+M`, `Ctrl+C, Ctrl+V`) → se guardará como teclas, o
   - cualquier otro texto (`Un saludo, Ana`) → se guardará como texto a escribir.
3. **Guardar Cambios**.

### 16.3 En `config.json`

```json
{ "id": "mute-teams", "label": "Mute Teams", "icon": "🎙", "action": { "type": "keys", "keys": "Ctrl+Shift+M" } }
{ "id": "copiar-pegar", "label": "Copiar →", "action": { "type": "keys", "keys": "Ctrl+C, Alt+Tab, Ctrl+V" } }
{ "id": "firma", "label": "Firma", "action": { "type": "keys", "text": "Un saludo,\nEl equipo" } }
```

| Clave | Descripción |
|:---|:---|
| `keys` | Una o varias combinaciones separadas por comas (sintaxis de la [sección 12.3](#123-sintaxis)). |
| `text` | Texto literal a escribir. `\n` = Enter, `\t` = Tab. |

Si un botón tiene `keys` y `text`, primero pulsa las teclas y después escribe el texto.

### 16.4 Limitaciones

- Los atajos de cada aplicación dependen de **su idioma**: por ejemplo, en el Bloc de notas en español *Seleccionar todo* es `Ctrl+E` (y `Ctrl+A` es *Abrir*).
- Windows no permite enviar teclas a una aplicación que se ejecuta **como administrador** si Stream Deck Virtual no lo está también. En ese caso el botón muestra un error.
- `Ctrl+Alt+Supr` no se puede simular.

---

## 17. Macros: varias acciones en un botón (multi)

Una **macro** (`multi`) ejecuta varias acciones seguidas con un solo clic: abrir tus herramientas de trabajo, preparar una emisión, colocar ventanas…

### 17.1 Cómo funciona

- Los pasos se ejecutan **en orden**. Cada uno puede esperar un tiempo antes de ejecutarse (`delayMs`).
- Cada paso puede ser `exec`, `batch`, `open`, `keys` o `audio`.
- Por defecto, si un paso falla, **los siguientes no se ejecutan** (`stopOnError`). El botón se pone en rojo y el pie indica qué paso falló: *Error: Paso 2: …*.
- Mientras la macro se ejecuta, el botón mantiene la animación y no acepta nuevas pulsaciones. Al terminar, el pie muestra *Macro completada*.
- El botón muestra la insignia `×N` (número de pasos) y, si no tiene icono, el del primer programa de la macro.

### 17.2 En `config.json`

```json
{
  "id": "inicio-jornada",
  "label": "Jornada",
  "icon": "🚀",
  "action": {
    "type": "multi",
    "steps": [
      { "type": "exec", "path": "%LOCALAPPDATA%\\Programs\\Microsoft VS Code\\Code.exe", "hidden": false },
      { "type": "open", "target": "https://github.com", "delayMs": 1500 },
      { "type": "keys", "keys": "Win+Up", "delayMs": 1000 }
    ],
    "stopOnError": true
  }
}
```

| Clave | Descripción |
|:---|:---|
| `steps` | Lista de acciones (mismas claves que una acción normal). |
| `delayMs` (en cada paso) | Espera previa en milisegundos (0 – 60000). |
| `stopOnError` | `true` (defecto): detener la macro si un paso falla. `false`: seguir con los demás. |

### 17.3 Con el Editor Visual

El Editor Visual muestra un **resumen** de los pasos (por ejemplo `3 pasos: exec Code.exe → (1500 ms) open https://github.com → (1000 ms) keys Win+Up`), pero los pasos **se editan en `config.json`**.

Truco: si eliges *Multi-acción / macro* en un botón que ya tenía una acción, esa acción se convierte en el **primer paso** de la macro. Después añade el resto en `config.json` (los cambios se aplican solos al guardar).

---

## 18. Control de audio (audio)

Los botones de tipo **`audio`** controlan el sonido del equipo y **muestran su estado real**:

| Comando | Qué hace | Indicador en el botón |
|:---|:---|:---|
| `mute` | Silencia / activa el sonido | Volumen actual (`45%`) o `MUTE`; LED verde (sonido) / rojo (silencio) |
| `micMute` | Silencia / activa el micrófono predeterminado | `MIC` / `MIC OFF`; LED verde / rojo |
| `volumeUp` | Sube el volumen `step` % (por defecto 5) | Volumen actual |
| `volumeDown` | Baja el volumen `step` % | Volumen actual |
| `volumeSet` | Fija el volumen en `level` % | Volumen actual |

El estado se actualiza cada 2 segundos (también si lo cambias desde Windows) y al instante cuando pulsas el botón.

### 18.1 Con el Editor Visual

1. **Tipo de Acción**: *Control de audio (audio)*.
2. Elige el **comando** en el desplegable.
3. En **Paso o nivel (%)** indica cuánto sube/baja (`volumeUp`/`volumeDown`) o el nivel fijo (`volumeSet`).

### 18.2 En `config.json`

```json
{ "id": "silencio", "label": "Silencio", "action": { "type": "audio", "command": "mute" } }
{ "id": "mic", "label": "Micrófono", "hotkey": "Ctrl+Alt+M", "action": { "type": "audio", "command": "micMute" } }
{ "id": "vol-up", "label": "Vol +", "action": { "type": "audio", "command": "volumeUp", "step": 10 } }
{ "id": "vol-30", "label": "Vol 30%", "action": { "type": "audio", "command": "volumeSet", "level": 30 } }
```

> Se controla el **dispositivo predeterminado** de Windows (salida multimedia y micrófono de comunicaciones). Cambiar de altavoces a auriculares no está disponible.

---

## 19. Páginas dentro de un perfil

Si un perfil tiene **más botones que huecos** en la rejilla (`filas × columnas`), los botones se reparten en **páginas**:

- El pie muestra `◀ 1/3 ▶`. Haz clic en **◀** / **▶** para cambiar de página.
- También puedes usar la **rueda del ratón** sobre el panel.
- Al cambiar de perfil se vuelve a la página 1.
- Los **atajos globales** funcionan para todos los botones del perfil, estén en la página que estén.
- Reordenar arrastrando funciona dentro de la página visible.

> Ejemplo: con 4 columnas × 2 filas (8 huecos) y 19 botones, hay 3 páginas: 1–8, 9–16 y 17–19.

---

## 20. Crear botones arrastrando archivos

Arrastra uno o varios **archivos, accesos directos, carpetas o unidades** desde el Explorador (o el escritorio) y **suéltalos sobre el panel**. Se crea un botón por cada elemento:

| Elemento soltado | Botón creado |
|:---|:---|
| Programa `.exe` / `.com` | Ejecutar programa (visible), con el icono del programa. Insignia `APP`. |
| Script `.bat` / `.cmd` | Script por lotes (visible). Insignia `BAT` / `CMD`. |
| Acceso directo `.lnk`, enlace `.url`, carpeta, unidad o documento | Abrir, con el icono que le asigna Windows. Insignia con la extensión o `DIR`. |

- La **etiqueta** es el nombre del archivo sin extensión.
- Los botones se añaden **al final del perfil activo**; si la rejilla está llena, aparecen en una página nueva y el panel salta a ella.
- Se guardan en `config.json` al instante. El pie muestra *✓ 3 botones creados (clic derecho → Editar para ajustarlos)*.

> Si ejecutas Stream Deck Virtual **como administrador**, Windows puede bloquear el arrastre desde el Explorador normal. Ejecútalo como usuario estándar.

---

## 21. El Editor Visual de configuración

Ábrelo con clic derecho → **Configuración visual (Editor GUI)...**, o con clic derecho sobre un botón → **✎ Editar «…»**. Permite editar todo `config.json` con formularios. Los cambios **solo se aplican al pulsar *Guardar Cambios***; *Cancelar* los descarta.

Al guardar, el editor escribe `config.json` y el panel se recarga al instante.

### 21.1 Pestaña "1. Apariencia de Ventana"

| Control | Rango / valores | Descripción |
|:---|:---|:---|
| **Columnas** | 1 – 16 | Botones por fila. |
| **Filas** | 1 – 12 | Número de filas de la rejilla. |
| **Tamaño Botón (px)** | 48 – 256 | Lado de cada botón cuadrado (a escala 100 %). |
| **Espaciado (px)** | 0 – 48 | Separación entre botones. |
| **Opacidad Ventana** | 20 % – 100 % | Transparencia del panel. |
| **Tema Visual** | Obsidian Mica / Cyber Neon / Titanium Dark | Estilo de color del panel. |
| **Animación Clic (ms)** | 100 – 3000 | Duración del efecto de ejecución y del bloqueo anti-doble clic. |
| **Siempre al Frente** | Sí/No | Valor inicial de *Always on Top*. |
| **Mostrar Telemetría CPU / RAM** | Sí/No | Muestra u oculta CPU y RAM. |
| **Minimizar a la bandeja al cerrar (✕ / Alt+F4)** | Sí/No | Cerrar oculta el panel en lugar de salir. |
| **Iniciar con Windows** | Sí/No | Arranque automático oculto en la bandeja. |
| **Cambiar de perfil según la aplicación activa** | Sí/No | Activa las reglas *Apps que activan este perfil*. |
| **Escala interfaz** | 75 % – 200 % | Zoom del panel, además del escalado de Windows. |
| **Atajo mostrar / ocultar panel** | [Grabar] / [Quitar] | Atajo global del panel ([12.5](#125-atajo-para-mostrar-u-ocultar-el-panel)). |

### 21.2 Pestaña "2. Perfiles"

- **Lista de Perfiles**: selecciona uno para editarlo.
- **+ Nuevo**: crea un perfil vacío llamado *Nuevo Perfil*.
- **Duplicar**: copia el perfil seleccionado con todos sus botones (*… (Copia)*).
- **Eliminar**: borra el perfil seleccionado. Siempre debe quedar al menos uno.
- **▲ Subir / ▼ Bajar**: cambia el orden de las pestañas.
- **Exportar... / Importar...**: ver [sección 15](#15-exportar-e-importar-perfiles-sdprofile).
- **Nombre del Perfil**: texto de la pestaña.
- **Icono o Emoji**: se muestra delante del nombre en la pestaña (por ejemplo `💻`).
- **Identificador interno (ID)**: nombre técnico único (sin espacios, por ejemplo `streaming`).
- **Apps que activan este perfil**: ejecutables separados por comas (por ejemplo `Code.exe, obs64.exe`).

### 21.3 Pestaña "3. Botones y Acciones"

Muestra los botones del perfil seleccionado en la pestaña 2. Cada entrada de la lista indica su tipo (`[exec]`, `[batch]`, `[open]`, `[toggle]`, `[keys]`, `[multi]`, `[audio]`).

Botones de la lista: **+ Añadir**, **Duplicar**, **Eliminar**, **▲ Subir**, **▼ Bajar**.

Propiedades del botón seleccionado:

| Campo | Descripción |
|:---|:---|
| **Etiqueta (Label)** | Texto principal. |
| **Sub-etiqueta** | Texto secundario, más pequeño. |
| **Icono / Emoji** | Ruta a una imagen o a un `.exe`, o un emoji. **Examinar...** abre un selector (PNG, ICO, EXE). |
| **Insignia (Badge)** | Texto corto en la esquina (por ejemplo `APP`, `.bat`). |
| **Color Acento** | Automático, Azul, Esmeralda, Ámbar, Rosa, Cian, Púrpura o Naranja. |
| **Tipo de Acción** | Ejecutar Programa (exec), Script por Lotes (batch), Abrir URL / Carpeta (open), Conmutador On/Off (toggle), Enviar teclas (keys), Multi-acción / macro (multi) o Control de audio (audio). |
| **Ruta / Destino / Acción ON / Teclas / Pasos / Comando** | Cambia según el tipo: programa, script, URL, combinación de teclas o texto, resumen de la macro, o desplegable de comandos de audio. **Examinar...** ayuda a elegir archivos y carpetas. |
| **Argumentos** | Parámetros de línea de comandos (exec / batch). En audio: **Paso o nivel (%)**. |
| **Carpeta Trabajo** | Directorio desde el que se ejecuta el programa. |
| **Ocultar ventana al ejecutar** | Ejecuta sin mostrar ventana. Al elegir *programa* se desmarca y al elegir *script* se marca, pero puedes cambiarlo. |
| **Pedir confirmación** | Pregunta antes de ejecutar ([sección 6](#6-uso-básico-ejecutar-botones)). |
| **Atajo global** | **[Grabar]** captura una combinación y **[Quitar]** la elimina. |
| **Acción OFF** | Solo en conmutadores: lo que se ejecuta al apagar. |
| **Estado inicial: encendido (ON)** | Solo en conmutadores. |

Los campos que no aplican al tipo elegido se desactivan automáticamente.

---

## 22. Referencia completa de `config.json`

`config.json` usa formato JSON con codificación **UTF-8**. Reglas básicas:

- Las barras invertidas de las rutas se escriben **dobles**: `"C:\\Windows\\notepad.exe"`. También puedes usar barras normales: `"C:/Windows/notepad.exe"`.
- No se permiten comentarios ni comas finales.
- Los cambios se aplican **automáticamente** al guardar el archivo.

### 22.1 Estructura general

```json
{
  "window": { ... },
  "executingFeedbackMs": 800,
  "profiles": [
    { "id": "...", "name": "...", "icon": "...", "autoSwitch": [ ... ], "buttons": [ ... ] }
  ]
}
```

### 22.2 Bloque `window`

| Clave | Tipo | Defecto | Rango | Descripción |
|:---|:---|:---|:---|:---|
| `alwaysOnTop` | bool | `true` | — | Valor inicial de *Siempre visible* (después manda `settings.json`). |
| `columns` | int | `4` | 1 – 16 | Columnas de la rejilla. |
| `rows` | int | `3` | 1 – 12 | Filas de la rejilla. |
| `buttonSize` | int | `96` | 48 – 256 | Tamaño del botón en píxeles a escala 100 %. |
| `spacing` | int | `8` | 0 – 48 | Espacio entre botones. |
| `opacity` | número | `0.95` | 0.2 – 1.0 | Opacidad de la ventana. |
| `theme` | texto | `"obsidian"` | `obsidian`, `cyber`, `titanium` | Tema visual. |
| `showSystemStats` | bool | `true` | — | Muestra CPU y RAM. |
| `minimizeToTray` | bool | `false` | — | ✕ / Alt+F4 ocultan en la bandeja. |
| `autoStart` | bool | `false` | — | Iniciar con Windows. |
| `uiScale` | número | `1.0` | 0.75 – 2.0 | Zoom de la interfaz, además del escalado de Windows. |
| `toggleHotkey` | texto | `""` | — | Atajo global para mostrar/ocultar el panel. |
| `autoSwitchProfiles` | bool | `true` | — | Cambiar de perfil según la aplicación activa. |

Los valores fuera de rango se ajustan automáticamente al límite más cercano.

**Temas:**

| Tema | Aspecto |
|:---|:---|
| `obsidian` | Gris muy oscuro y neutro, pestaña activa en índigo y esquinas redondeadas (predeterminado). |
| `cyber` | Negro azulado con todo el contorno en cian neón, pestaña activa e insignias en magenta y esquinas casi rectas. |
| `titanium` | Gris metálico claro con botones plateados, bordes brillantes y acento azul acero. |

El tema cambia el fondo, la cabecera, las pestañas, los botones, las insignias, los textos y el pie. Los colores con significado propio no cambian: verde al ejecutar, rojo en error y el color de acento de cada botón.

### 22.3 `executingFeedbackMs`

Duración en milisegundos (100 – 5000, por defecto 800) de la animación de ejecución y del bloqueo anti-doble clic.

### 22.4 Perfiles (`profiles`)

| Clave | Tipo | Descripción |
|:---|:---|:---|
| `id` | texto | Identificador único (por ejemplo `"dev"`). |
| `name` | texto | Nombre visible en la pestaña. |
| `icon` | texto | Emoji o abreviatura que precede al nombre en la pestaña (por ejemplo `"💻"`). |
| `autoSwitch` | lista de textos | Ejecutables que activan este perfil (por ejemplo `["Code.exe"]`). Opcional. |
| `buttons` | lista | Botones del perfil. |

> **Compatibilidad:** si `config.json` no tiene `profiles` pero sí una lista `buttons` en la raíz, se carga como un perfil llamado **General**.

### 22.5 Botones

| Clave | Tipo | Obligatorio | Descripción |
|:---|:---|:---|:---|
| `id` | texto | Recomendado | Identificador único. Necesario para recordar el estado de los conmutadores. |
| `label` | texto | Recomendado | Texto principal. |
| `subLabel` | texto | No | Texto secundario. |
| `icon` | texto | No | Ruta de imagen/`.exe` o emoji ([sección 23](#23-iconos-de-los-botones)). |
| `badge` | texto | No | Insignia de la esquina. |
| `accent` | texto | No | `blue`, `emerald`, `amber`, `rose`, `cyan`, `purple`, `orange`. Si se omite, se elige según el tipo de acción. |
| `hotkey` | texto | No | Atajo global ([sección 12](#12-atajos-de-teclado-globales)). |
| `confirm` | bool | No | `true` = pedir confirmación antes de ejecutar. |
| `action` | objeto | **Sí** | Qué hace el botón. |

**Color automático** (cuando no se indica `accent`): `exec` → índigo, `batch` → esmeralda, `open` → azul cielo, `toggle` → ámbar, `keys` → naranja, `multi` → púrpura, `audio` → cian.

> Si un perfil tiene más botones que huecos en la rejilla, se reparten en páginas ([sección 19](#19-páginas-dentro-de-un-perfil)).

### 22.6 Acciones

#### Acción `exec` — Ejecutar un programa

| Clave | Tipo | Defecto | Descripción |
|:---|:---|:---|:---|
| `type` | `"exec"` | — | — |
| `path` | texto | — | **Obligatorio.** Ruta del `.exe` (absoluta, relativa a la carpeta de la app o con variables `%…%`). |
| `args` | texto | `""` | Argumentos de línea de comandos (admite variables `%…%`). |
| `workDir` | texto | `""` | Carpeta de trabajo. Vacía = la carpeta donde está el programa. Una ruta relativa (por ejemplo `"."`) se toma desde la carpeta de la aplicación. |
| `hidden` | bool | **`false`** | Si es `true`, el programa se inicia sin ventana. |

```json
"action": {
  "type": "exec",
  "path": "C:\\Windows\\System32\\cmd.exe",
  "args": "/k cd /d %USERPROFILE%",
  "workDir": "C:\\",
  "hidden": false
}
```

#### Acción `batch` — Ejecutar un script `.bat` / `.cmd`

Se ejecuta con `cmd.exe /c`. Mismas claves que `exec` (`path`, `args`, `workDir`, `hidden`), pero aquí `hidden` vale **`true`** por defecto: el script se ejecuta en silencio, sin ventana negra.

```json
"action": {
  "type": "batch",
  "path": "scripts/clean_temp.bat",
  "hidden": true
}
```

Con `"hidden": false` verás la consola (útil para depurar; añade `pause` al final del script para que no se cierre).

> Al guardar desde la aplicación, `hidden` se escribe siempre de forma explícita en `exec` y `batch`. **Si tienes un `config.json` antiguo** (guardado por una versión anterior del Editor Visual) con programas que debían ejecutarse ocultos, revisa que tengan `"hidden": true`.

#### Acción `open` — Abrir URL, carpeta, archivo o protocolo

| Clave | Tipo | Descripción |
|:---|:---|:---|
| `type` | `"open"` | — |
| `target` | texto | **Obligatorio.** URL, carpeta, documento o protocolo. |

Se abre con el programa asociado de Windows (como hacer doble clic en el Explorador).

```json
"action": { "type": "open", "target": "https://github.com" }
"action": { "type": "open", "target": "%USERPROFILE%\\Documents" }
"action": { "type": "open", "target": "D:\\Informes\\ventas.xlsx" }
"action": { "type": "open", "target": "ms-settings:display" }
"action": { "type": "open", "target": "mailto:soporte@ejemplo.com" }
```

#### Acción `keys` — Enviar teclas o texto

| Clave | Tipo | Descripción |
|:---|:---|:---|
| `type` | `"keys"` | — |
| `keys` | texto | Combinaciones separadas por comas (`"Ctrl+C, Alt+Tab"`). |
| `text` | texto | Texto literal a escribir (`\n` = Enter). |

Al menos uno de los dos es obligatorio. Detalles en la [sección 16](#16-enviar-teclas-y-texto-keys).

#### Acción `multi` — Macro

| Clave | Tipo | Defecto | Descripción |
|:---|:---|:---|:---|
| `type` | `"multi"` | — | — |
| `steps` | lista | — | **Obligatorio.** Acciones `exec`, `batch`, `open`, `keys` o `audio`; cada una admite `delayMs` (0 – 60000). |
| `stopOnError` | bool | `true` | Detener la macro si un paso falla. |

Detalles en la [sección 17](#17-macros-varias-acciones-en-un-botón-multi).

#### Acción `audio` — Control de audio

| Clave | Tipo | Defecto | Descripción |
|:---|:---|:---|:---|
| `type` | `"audio"` | — | — |
| `command` | texto | — | **Obligatorio.** `mute`, `micMute`, `volumeUp`, `volumeDown` o `volumeSet`. |
| `step` | int | `5` | % que sube o baja `volumeUp` / `volumeDown` (1 – 50). |
| `level` | int | `50` | % que fija `volumeSet` (0 – 100). |

Detalles en la [sección 18](#18-control-de-audio-audio).

#### Acción `toggle` — Conmutador

| Clave | Tipo | Defecto | Descripción |
|:---|:---|:---|:---|
| `type` | `"toggle"` | — | — |
| `onAction` | objeto | — | **Obligatorio.** Acción `exec`, `batch`, `open`, `keys` o `audio` al encender. |
| `offAction` | objeto | — | **Obligatorio.** Acción al apagar. |
| `defaultState` | `"on"` / `"off"` | `"off"` | Estado inicial si no hay uno guardado. |

Cada sub-acción admite sus propias claves. Un conmutador no puede contener otro conmutador ni una macro.

```json
"action": {
  "type": "toggle",
  "onAction":  { "type": "batch", "path": "scripts/vpn_on.bat" },
  "offAction": { "type": "batch", "path": "scripts/vpn_off.bat" },
  "defaultState": "off"
}
```

### 22.7 Validación al cargar

Al cargar (o recargar), cada botón se comprueba:

- El tipo de acción debe ser `exec`, `batch`, `open`, `keys`, `multi`, `audio` o `toggle`.
- En `exec` / `batch`, `path` no puede estar vacío y el archivo debe existir (tras expandir las variables).
- En `open`, `target` no puede estar vacío.
- En `keys`, la secuencia debe ser válida (o haber un `text`).
- En `audio`, el comando debe ser uno de los cinco válidos.
- En `multi`, debe haber al menos un paso y cada paso se valida por separado (`Paso 2: …`).
- En `toggle`, se validan `onAction` y `offAction` por separado.

Un botón no válido se muestra con **borde rojo**. Al pulsarlo, el pie indica el motivo (por ejemplo `Error: Archivo no encontrado: C:\…`, `Secuencia de teclas no valida: Ctrl+Nada` u `offAction: Target vacio en accion open`). El resto del panel funciona con normalidad.

### 22.8 Ejemplo completo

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
    "autoStart": false,
    "uiScale": 1.0,
    "toggleHotkey": "Ctrl+Alt+S",
    "autoSwitchProfiles": true
  },
  "executingFeedbackMs": 800,
  "profiles": [
    {
      "id": "dev",
      "name": "Dev & Code",
      "icon": "💻",
      "autoSwitch": ["Code.exe", "WindowsTerminal.exe"],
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
            "args": "/k cd /d %USERPROFILE%",
            "hidden": false
          }
        },
        {
          "id": "mute-teams",
          "label": "Mute Teams",
          "icon": "🎙",
          "hotkey": "Ctrl+Alt+M",
          "action": { "type": "keys", "keys": "Ctrl+Shift+M" }
        },
        {
          "id": "jornada",
          "label": "Jornada",
          "icon": "🚀",
          "action": {
            "type": "multi",
            "steps": [
              { "type": "open", "target": "https://github.com" },
              { "type": "exec", "path": "%WINDIR%\\System32\\notepad.exe", "hidden": false, "delayMs": 800 }
            ]
          }
        },
        {
          "id": "volumen",
          "label": "Silencio",
          "action": { "type": "audio", "command": "mute" }
        },
        {
          "id": "apagar",
          "label": "Apagar",
          "icon": "⏻",
          "confirm": true,
          "action": { "type": "exec", "path": "%WINDIR%\\System32\\shutdown.exe", "args": "/s /t 0", "hidden": true }
        }
      ]
    }
  ]
}
```

---

## 23. Iconos de los botones

El campo `icon` admite varias formas:

| Valor | Ejemplo | Resultado |
|:---|:---|:---|
| **Emoji** (hasta 4 caracteres, sin `.`, `/` ni `\`) | `"🎯"`, `"🚀"`, `"🎧"` | Se dibuja el emoji (fuente Segoe UI Emoji, monocromo). |
| **Imagen** | `"icons/terminal.png"` | PNG (recomendado, con transparencia), JPG, BMP o GIF. |
| **Icono de Windows** | `"icons/app.ico"` | Archivo `.ico`. |
| **Ejecutable o DLL** | `"C:\\Program Files\\App\\app.exe"` | Usa el icono incrustado en el archivo. |
| **Acceso directo, carpeta o documento** | `"C:\\Users\\Public\\Documents"` | Usa el icono que le asigna Windows. |
| **Vacío o no encontrado** | `""` | Si la acción es `exec` (o la acción ON de un conmutador, o el primer paso de una macro), se usa el icono del programa; si no, se dibuja un símbolo según el tipo de acción. |

Consejos:

- Usa imágenes cuadradas de **128×128 o 256×256 px** con fondo transparente.
- Guárdalas en `icons\` y referéncialas con ruta relativa (`icons/mi-icono.png`): así se incluyen al exportar el perfil.
- Si una imagen no se puede leer, se registra un aviso en `streamdeck.log` y se usa el icono de respaldo.

---

## 24. Rutas, variables de entorno, URLs y protocolos

| Tipo | Ejemplo | Cómo se interpreta |
|:---|:---|:---|
| **Relativa** | `scripts/backup.bat`, `icons\web.png` | Respecto a la carpeta de `StreamDeckVirtual.exe`. |
| **Absoluta** | `C:\\Tools\\app.exe` | Tal cual. |
| **Red (UNC)** | `\\\\servidor\\compartido\\app.exe` | Tal cual. |
| **Con variables** | `%USERPROFILE%\\Desktop`, `%APPDATA%\\app.exe` | Se sustituyen las variables y después se aplica lo anterior. |
| **URL** | `https://…`, `ftp://…` | Se abre con el programa predeterminado (en `open`). |
| **Protocolo** | `ms-settings:`, `mailto:`, `steam://…`, `spotify:` | Lo gestiona la aplicación registrada para ese protocolo. |

### Variables de entorno

Las variables de Windows se pueden usar en `path`, `target`, `workDir`, `args` e `icon`:

| Variable | Valor típico |
|:---|:---|
| `%USERPROFILE%` | `C:\Users\TuUsuario` |
| `%APPDATA%` | `C:\Users\TuUsuario\AppData\Roaming` |
| `%LOCALAPPDATA%` | `C:\Users\TuUsuario\AppData\Local` |
| `%TEMP%` | Carpeta temporal del usuario |
| `%WINDIR%` | `C:\Windows` |
| `%PROGRAMFILES%` | `C:\Program Files` |

- `config.json` guarda el texto con las variables; se sustituyen al ejecutar.
- Una variable que no existe se deja tal cual (y el botón saldrá en rojo si la ruta no existe).
- En las URLs no se sustituye nada (para no alterar secuencias como `%20`).

> Usa **rutas relativas** para tus recursos (`icons\`, `scripts\`) y **variables** para las carpetas del usuario: así tus perfiles funcionan en cualquier equipo y se pueden exportar con todo incluido.

---

## 25. Archivos `settings.json` y `streamdeck.log`

### 25.1 `settings.json`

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

### 25.2 `streamdeck.log`

Registro de texto con fecha, hora y nivel (`INFO`, `WARN`, `ERROR`):

```text
[2026-11-22 10:15:03] [INFO] === Iniciando Stream Deck Virtual v1.0 ===
[2026-11-22 10:15:03] [INFO] Configuracion cargada. Perfiles: 2, Botones totales: 11
[2026-11-22 10:15:03] [INFO] Hotkey registrado: Ctrl+Alt+T -> Terminal
[2026-11-22 10:15:40] [INFO] Cambio automatico de perfil a 'Dev & Code' por Code.exe
[2026-11-22 10:16:41] [ERROR] Fallo de accion: Paso 2: Win32 Error 2: El sistema no puede encontrar el archivo especificado.
```

Ábrelo con clic derecho → **Abrir streamdeck.log**. Es el primer lugar donde mirar cuando algo no funciona.

El log se **limita solo**: cuando supera 1 MB se renombra a `streamdeck.log.1` (sustituyendo al anterior) y empieza uno nuevo. Nunca ocupa más de unos 2 MB.

---

## 26. Recetas y ejemplos prácticos

### 26.1 Abrir un proyecto en Visual Studio Code

```json
{
  "id": "vscode-proyecto",
  "label": "Mi Proyecto",
  "subLabel": "VS Code",
  "badge": "CODE",
  "accent": "blue",
  "action": {
    "type": "exec",
    "path": "%LOCALAPPDATA%\\Programs\\Microsoft VS Code\\Code.exe",
    "args": "\"D:\\Proyectos\\mi-proyecto\"",
    "hidden": false
  }
}
```

> Las rutas con espacios dentro de `args` se encierran entre comillas escapadas: `\"…\"`.

### 26.2 Ejecutar un script de PowerShell

No hay un tipo específico para `.ps1`: ejecuta `powershell.exe` con `exec`.

```json
{
  "id": "ps-backup",
  "label": "Backup",
  "badge": "PS1",
  "accent": "cyan",
  "action": {
    "type": "exec",
    "path": "%WINDIR%\\System32\\WindowsPowerShell\\v1.0\\powershell.exe",
    "args": "-NoProfile -ExecutionPolicy Bypass -File scripts\\backup.ps1",
    "workDir": ".",
    "hidden": true
  }
}
```

> `"workDir": "."` hace que PowerShell arranque en la carpeta de la aplicación, de modo que la ruta relativa `scripts\backup.ps1` se encuentra.

### 26.3 Script por lotes silencioso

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
  "confirm": true,
  "action": { "type": "batch", "path": "scripts/vaciar_papelera.bat" }
}
```

### 26.4 Abrir ajustes de Windows

```json
{ "id": "pantalla", "label": "Pantalla", "icon": "🖥", "action": { "type": "open", "target": "ms-settings:display" } }
{ "id": "sonido",   "label": "Sonido",   "icon": "🔊", "action": { "type": "open", "target": "ms-settings:sound" } }
{ "id": "bt",       "label": "Bluetooth","icon": "📶", "action": { "type": "open", "target": "ms-settings:bluetooth" } }
```

Más direcciones en el [Apéndice B](#apéndice-b-direcciones-ms-settings-útiles).

### 26.5 Reuniones: micrófono, cámara y mano

```json
{ "id": "mic", "label": "Micrófono", "hotkey": "Ctrl+Alt+M", "action": { "type": "audio", "command": "micMute" } }
{ "id": "teams-cam", "label": "Cámara", "icon": "📷", "action": { "type": "keys", "keys": "Ctrl+Shift+O" } }
{ "id": "teams-mano", "label": "Mano", "icon": "✋", "action": { "type": "keys", "keys": "Ctrl+Shift+K" } }
```

> El botón de micrófono con `audio` funciona en cualquier aplicación y muestra el estado real; los de `keys` dependen de los atajos de la aplicación de reuniones.

### 26.6 Conmutador que inicia y detiene un programa

`scripts\obs_on.bat`:

```bat
@echo off
cd /d "C:\Program Files\obs-studio\bin\64bit"
start "" obs64.exe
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
    "onAction":  { "type": "batch", "path": "scripts/obs_on.bat" },
    "offAction": { "type": "batch", "path": "scripts/obs_off.bat" },
    "defaultState": "off"
  }
}
```

### 26.7 Macro "Empezar a trabajar"

```json
{
  "id": "empezar",
  "label": "Empezar",
  "icon": "☕",
  "hotkey": "Ctrl+Alt+W",
  "action": {
    "type": "multi",
    "steps": [
      { "type": "audio", "command": "volumeSet", "level": 30 },
      { "type": "exec", "path": "%LOCALAPPDATA%\\Programs\\Microsoft VS Code\\Code.exe", "hidden": false },
      { "type": "open", "target": "https://github.com", "delayMs": 2000 },
      { "type": "open", "target": "%USERPROFILE%\\Documents", "delayMs": 500 }
    ]
  }
}
```

### 26.8 Perfil que se activa solo con OBS

```json
{
  "id": "streaming",
  "name": "Streaming",
  "icon": "🎥",
  "autoSwitch": ["obs64.exe"],
  "buttons": [
    { "id": "escena-1", "label": "Escena 1", "action": { "type": "keys", "keys": "Ctrl+Alt+1" } },
    { "id": "escena-2", "label": "Escena 2", "action": { "type": "keys", "keys": "Ctrl+Alt+2" } },
    { "id": "mic-stream", "label": "Mic", "action": { "type": "audio", "command": "micMute" } }
  ]
}
```

> Configura en OBS (*Ajustes → Atajos*) las mismas combinaciones para cada escena.

### 26.9 Un perfil listo para compartir

1. Crea el perfil en el Editor Visual (pestaña 2 → **+ Nuevo**).
2. Arrastra sobre el panel los programas y carpetas que quieras como botones.
3. Guarda iconos en `icons\` y scripts en `scripts\`, y usa rutas relativas o variables (`%USERPROFILE%`).
4. Clic derecho → **Exportar perfil actual...** → `mi-perfil.sdprofile`.
5. Envía el archivo. Quien lo reciba solo tiene que usar **Importar perfil...**.

---

## 27. Solución de problemas

| Síntoma | Causa probable | Solución |
|:---|:---|:---|
| **Al arrancar aparece "Error de sintaxis JSON en config.json"** | Falta una coma, comilla o llave, o sobra una coma final. | Corrige la línea indicada y vuelve a abrir la aplicación. |
| **El pie dice "⚠ Error en config.json, se mantiene la anterior"** | Guardaste `config.json` con un error mientras la app estaba abierta. | Corrige la línea indicada y guarda de nuevo: se aplicará solo. |
| **Un botón tiene borde rojo** | La ruta no existe, falta `target`, la secuencia de teclas o el comando de audio no son válidos. | Púlsalo y lee el motivo en el pie, o revisa `streamdeck.log`. |
| **Un programa no se ve al ejecutarse** | Tiene `"hidden": true`. | Pon `"hidden": false` o desmarca *Ocultar ventana al ejecutar*. |
| **Las rutas con `\` dan error de JSON** | Barras simples en JSON. | Usa `\\` o `/`. |
| **Un botón de teclas no hace nada** | La aplicación de destino tiene otro atajo (o está en otro idioma), o se ejecuta como administrador. | Comprueba el atajo en esa aplicación. Si es una app elevada, ejecuta Stream Deck Virtual también como administrador. |
| **Las teclas llegan a la ventana equivocada** | Cambiaste de ventana justo antes de pulsar. | Haz clic primero en la aplicación de destino y luego en el botón, o usa un atajo global. |
| **Una macro se detiene a mitad** | Un paso falló y `stopOnError` está activo. | El pie y el log indican el paso (`Paso N: …`). Corrígelo o usa `"stopOnError": false`. |
| **Los botones de audio no muestran el volumen** | No hay dispositivo de audio o micrófono predeterminado. | Revisa *Configuración → Sonido*. |
| **El atajo no funciona** | Otro programa ya lo usa, o el botón está en otro perfil. | Mira si el botón tiene `⚠ HK`. Comprueba que su perfil esté activo. Prueba otra combinación. |
| **Aparece "⚠ N atajo(s) no se pudieron registrar"** | Conflictos de atajos. | Revisa `streamdeck.log`; cambia las combinaciones repetidas. |
| **El perfil cambia solo** | Una regla `autoSwitch` coincide con la aplicación activa. | Revisa *Apps que activan este perfil* o desactiva *Cambiar de perfil según la aplicación activa*. |
| **No encuentro el panel** | Está oculto en la bandeja. | Doble clic en el icono de la bandeja, usa el atajo del panel o vuelve a ejecutar el `.exe`. |
| **Faltan botones** | Están en otra página. | Mira el indicador `◀ 1/2 ▶` del pie o usa la rueda del ratón. |
| **El ✕ no cierra la aplicación** | `minimizeToTray` activado. | Usa **Salir** en el menú contextual o en el de la bandeja. |
| **No veo el icono en la bandeja** | Está en los iconos ocultos. | Pulsa la flecha **^** junto al reloj. Puedes arrastrarlo a la zona visible. |
| **"Iniciar con Windows" no arranca la app** | Se movió o borró la carpeta, o está desactivado en el Administrador de tareas. | Abre la app una vez desde su nueva ubicación. Revisa *Administrador de tareas → Inicio*. |
| **No puedo soltar archivos sobre el panel** | La app se ejecuta como administrador. | Ejecútala como usuario estándar. |
| **Error al importar un perfil** | Archivo dañado, no es un `.sdprofile` o contiene rutas no permitidas. | Pide que lo exporten de nuevo. |
| **Un perfil importado no encuentra un programa** | Los `.exe` y rutas absolutas no se incluyen en el paquete. | Instala el programa en la misma ruta o edita el botón (mejor con variables `%…%`). |
| **El LED del conmutador no coincide con la realidad** | El estado se cambió por fuera de la aplicación. | Pulsa el conmutador para resincronizarlo. |
| **El conmutador olvida su estado al reiniciar** | El botón no tiene `id`. | Añade un `id` único. |
| **Un icono no aparece** | Ruta incorrecta o formato no soportado. | Revisa el aviso en `streamdeck.log`; usa PNG. |
| **El panel se ve muy pequeño o muy grande** | Escalado de Windows o zoom propio. | Ajusta *Escala interfaz* en el Editor Visual (75 % – 200 %). |
| **Un script no hace lo esperado** | Errores ocultos con `hidden: true`. | Pon `hidden: false` y añade `pause` al final del script para ver los mensajes. |

---

## 28. Preguntas frecuentes

**¿Necesito permisos de administrador?**
No. La aplicación y el inicio automático funcionan con un usuario estándar. Si un botón lanza un programa que pide elevación, Windows mostrará su propio aviso de Control de cuentas de usuario.

**¿Puedo tener la aplicación en una memoria USB?**
Sí, es portátil. Usa rutas relativas para iconos y scripts, y variables (`%USERPROFILE%`) para las carpetas del usuario. Evita activar *Iniciar con Windows* desde una unidad extraíble.

**¿Se pierde mi configuración al actualizar?**
No, si conservas `config.json`, `settings.json`, `icons\` y `scripts\`. Haz una copia antes de sustituir el ejecutable, o exporta tus perfiles.

**¿Puedo usar el mismo atajo en dos perfiles?**
Sí. Solo están activos los atajos del perfil actual.

**¿Por qué el panel no aparece en la barra de tareas?**
Es una ventana de herramientas flotante, pensada para estar siempre a mano sin ocupar espacio en la barra. Usa la bandeja del sistema, el atajo del panel o vuelve a ejecutar el `.exe` para mostrarla.

**¿Cuántos botones puedo tener?**
Sin límite práctico: hasta 16 columnas × 12 filas por página, tantas páginas como necesites y tantos perfiles como quieras. Los atajos globales están limitados a 100 por perfil.

**¿Puedo editar `config.json` mientras la aplicación está abierta?**
Sí, y los cambios se aplican solos al guardar. No lo edites a mano mientras el Editor Visual está abierto, porque al guardar desde el editor se sobrescribirían tus cambios.

**¿Qué pasa si reordeno botones arrastrando o suelto archivos sobre el panel?**
El cambio se guarda en `config.json` al instante. Si tenías el archivo abierto en un editor de texto, recárgalo antes de seguir editándolo.

**¿Un botón de teclas puede escribir contraseñas?**
Técnicamente sí, pero no lo hagas: quedarían en texto plano en `config.json`. Usa un gestor de contraseñas.

---

## 29. Desinstalación

1. Si tienes activado *Iniciar con Windows*, **desactívalo primero** (clic derecho → *Iniciar con Windows*) para eliminar la entrada del registro.
2. Cierra la aplicación con **Salir**.
3. Borra la carpeta de la aplicación.

Si ya borraste la carpeta sin desactivar el inicio automático, elimina la entrada desde **Administrador de tareas → Inicio**, o borra el valor `StreamDeckVirtual` de `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run` con el Editor del Registro.

La aplicación no deja otros archivos fuera de su carpeta.

---

## 30. Apéndices

### Apéndice A: Resumen de controles

| Acción | Cómo |
|:---|:---|
| Ejecutar botón | Clic izquierdo |
| Ejecutar con teclado | Atajo global asignado |
| Mostrar / ocultar el panel | Atajo del panel (`toggleHotkey`) |
| Cambiar de perfil | Clic en la pestaña, clic derecho → *Cambiar Perfil*, o automático por aplicación |
| Cambiar de página | Clic en ◀ / ▶ del pie, o rueda del ratón |
| Mover el panel | Arrastrar desde una zona vacía de la cabecera |
| Reordenar botones | Arrastrar un botón sobre otro |
| Cancelar reordenación | **Esc** |
| Crear botones | Soltar archivos o carpetas sobre el panel |
| Editar un botón | Clic derecho sobre el botón → *✎ Editar* |
| Añadir un botón | Clic derecho sobre un hueco → *+ Añadir botón aquí* |
| Siempre visible | **📌** en la cabecera |
| Menú de opciones | Clic derecho en el panel |
| Ocultar en la bandeja | Menú → *Ocultar en la bandeja*, atajo del panel, o ✕ con `minimizeToTray` |
| Mostrar desde la bandeja | Doble clic en el icono, atajo del panel, o volver a ejecutar el `.exe` |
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

| Valor | Color | Color automático de… |
|:---|:---|:---|
| `blue` | Azul `#3B82F6` | — |
| `emerald` | Esmeralda `#10B981` | `batch` |
| `amber` | Ámbar `#F59E0B` | `toggle` |
| `rose` | Rosa `#F43F5E` | — |
| `cyan` | Cian `#06B6D4` | `audio` |
| `purple` | Púrpura `#A855F7` | `multi` |
| `orange` | Naranja `#F97316` | `keys` |

(`exec` usa índigo y `open` azul cielo cuando no se indica acento.)

### Apéndice D: Programas del sistema habituales

| Programa | Ruta |
|:---|:---|
| Símbolo del sistema | `%WINDIR%\\System32\\cmd.exe` |
| PowerShell | `%WINDIR%\\System32\\WindowsPowerShell\\v1.0\\powershell.exe` |
| Bloc de notas | `%WINDIR%\\System32\\notepad.exe` |
| Calculadora | `%WINDIR%\\System32\\calc.exe` |
| Administrador de tareas | `%WINDIR%\\System32\\Taskmgr.exe` |
| Paint | `%WINDIR%\\System32\\mspaint.exe` |
| Recortes | `%WINDIR%\\System32\\SnippingTool.exe` |
| Panel de control | `%WINDIR%\\System32\\control.exe` |
| Explorador | `%WINDIR%\\explorer.exe` |
| Editor del Registro | `%WINDIR%\\regedit.exe` |
| Apagar el equipo | `%WINDIR%\\System32\\shutdown.exe` con `args: "/s /t 0"` |

---

*Stream Deck Virtual v1.0 — Manual de usuario.*
