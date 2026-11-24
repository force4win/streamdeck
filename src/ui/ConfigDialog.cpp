#include "ui/ConfigDialog.h"
#include "core/ConfigWriter.h"
#include "core/ConfigLoader.h"
#include "core/Logger.h"
#include "core/HotkeyManager.h"
#include "core/ProfileIO.h"
#include "exec/KeySender.h"
#include "exec/AudioController.h"
#include "utils/StringUtils.h"

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "ole32.lib")

namespace sd {

namespace {

// Control IDs
enum ControlIds : int {
    IDC_TAB_MAIN = 100,

    // Tab 1: Ventana
    IDC_SLIDER_COLS = 110,
    IDC_LABEL_COLS_VAL,
    IDC_SLIDER_ROWS,
    IDC_LABEL_ROWS_VAL,
    IDC_SLIDER_BTNSIZE,
    IDC_LABEL_BTNSIZE_VAL,
    IDC_SLIDER_SPACING,
    IDC_LABEL_SPACING_VAL,
    IDC_SLIDER_OPACITY,
    IDC_LABEL_OPACITY_VAL,
    IDC_COMBO_THEME,
    IDC_CHECK_TOPMOST,
    IDC_CHECK_STATS,
    IDC_SLIDER_FEEDBACK,
    IDC_LABEL_FEEDBACK_VAL,
    IDC_CHECK_TRAY,
    IDC_CHECK_AUTOSTART,
    IDC_CHECK_AUTOSWITCH,   // M-22
    IDC_SLIDER_UISCALE,     // M-14
    IDC_EDIT_PANEL_HOTKEY,  // M-17
    IDC_BTN_REC_PANEL_HOTKEY,
    IDC_BTN_CLEAR_PANEL_HOTKEY,
    IDC_LABEL_UISCALE_VAL,
    IDC_SLIDER_ICONSCALE,
    IDC_LABEL_ICONSCALE_VAL,

    // Tab 2: Perfiles
    IDC_LIST_PROFILES = 200,
    IDC_BTN_PROF_ADD,
    IDC_BTN_PROF_DUP,
    IDC_BTN_PROF_DEL,
    IDC_BTN_PROF_UP,
    IDC_BTN_PROF_DOWN,
    IDC_EDIT_PROF_NAME,
    IDC_EDIT_PROF_ICON,
    IDC_EDIT_PROF_ID,
    IDC_EDIT_PROF_APPS,     // M-22
    IDC_BTN_PROF_EXPORT,
    IDC_BTN_PROF_IMPORT,

    // Tab 3: Botones
    IDC_LIST_BUTTONS = 300,
    IDC_BTN_BTN_ADD,
    IDC_BTN_BTN_DUP,
    IDC_BTN_BTN_DEL,
    IDC_BTN_BTN_UP,
    IDC_BTN_BTN_DOWN,
    IDC_EDIT_BTN_LABEL,
    IDC_EDIT_BTN_SUBLABEL,
    IDC_EDIT_BTN_ICON,
    IDC_BTN_BROWSE_ICON,
    IDC_EDIT_BTN_BADGE,
    IDC_COMBO_BTN_ACCENT,
    IDC_COMBO_BTN_ACTIONTYPE,
    IDC_LABEL_BTN_PATH,
    IDC_EDIT_BTN_PATH,
    IDC_BTN_BROWSE_PATH,
    IDC_EDIT_BTN_ARGS,
    IDC_EDIT_BTN_WORKDIR,
    IDC_BTN_BROWSE_WORKDIR,
    IDC_CHECK_BTN_HIDDEN,
    IDC_EDIT_BTN_HOTKEY,
    IDC_BTN_REC_HOTKEY,
    IDC_BTN_CLEAR_HOTKEY,
    IDC_LABEL_BTN_OFFPATH,
    IDC_EDIT_BTN_OFFPATH,
    IDC_BTN_BROWSE_OFFPATH,
    IDC_CHECK_BTN_DEFAULTON,
    IDC_CHECK_BTN_CONFIRM,  // M-23
    IDC_COMBO_BTN_AUDIO,    // M-21

    // Bottom Bar
    IDC_BTN_PREVIEW = 400,
    IDC_BTN_SAVE,
    IDC_BTN_CANCEL,
    IDC_LABEL_STATUS
};

struct DialogState {
    HWND hDlg = nullptr;
    HWND hParent = nullptr;
    std::wstring configFilePath;
    std::wstring baseDir;

    AppConfig editConfig;
    int currentTab = 0;
    int initialTab = 0; // M-19
    int selectedProfile = 0;
    int selectedButton = -1;
    bool saved = false;

    HFONT hFontNormal = nullptr;
    HFONT hFontBold = nullptr;
    HFONT hFontStatus = nullptr;

    // Groups of controls per tab for showing/hiding
    std::vector<HWND> controlsTab0;
    std::vector<HWND> controlsTab1;
    std::vector<HWND> controlsTab2;

    // Handles to controls for fast access
    HWND hTab = nullptr;

    // Tab 0
    HWND hSliderCols = nullptr, hLabelColsVal = nullptr;
    HWND hSliderRows = nullptr, hLabelRowsVal = nullptr;
    HWND hSliderBtnSize = nullptr, hLabelBtnSizeVal = nullptr;
    HWND hSliderSpacing = nullptr, hLabelSpacingVal = nullptr;
    HWND hSliderOpacity = nullptr, hLabelOpacityVal = nullptr;
    HWND hComboTheme = nullptr;
    HWND hCheckTopmost = nullptr, hCheckStats = nullptr;
    HWND hCheckTray = nullptr; // M-04
    HWND hCheckAutoStart = nullptr; // M-07
    HWND hSliderFeedback = nullptr, hLabelFeedbackVal = nullptr;
    HWND hSliderUiScale = nullptr, hLabelUiScaleVal = nullptr; // M-14
    HWND hSliderIconScale = nullptr, hLabelIconScaleVal = nullptr;

    // Tab 1
    HWND hListProfiles = nullptr;
    HWND hEditProfName = nullptr;
    HWND hEditProfIcon = nullptr;
    HWND hEditProfId = nullptr;
    HWND hEditProfApps = nullptr;    // M-22
    HWND hCheckAutoSwitch = nullptr; // M-22

    // Tab 2
    HWND hListButtons = nullptr;
    HWND hEditBtnLabel = nullptr;
    HWND hEditBtnSubLabel = nullptr;
    HWND hEditBtnIcon = nullptr;
    HWND hEditBtnBadge = nullptr;
    HWND hComboBtnAccent = nullptr;
    HWND hComboBtnActionType = nullptr;
    HWND hLabelBtnPath = nullptr;
    HWND hEditBtnPath = nullptr;
    HWND hBtnBrowsePath = nullptr;
    HWND hEditBtnArgs = nullptr;
    HWND hEditBtnWorkDir = nullptr;
    HWND hBtnBrowseWorkDir = nullptr;
    HWND hCheckBtnHidden = nullptr;

    // M-03: captura de hotkey
    HWND hEditBtnHotkey = nullptr;
    HWND hBtnRecHotkey = nullptr;
    bool recordingHotkey = false;
    std::wstring hotkeyBeforeRecording;
    HWND recEdit = nullptr;    // M-17: campo que se está grabando (botón o panel)
    HWND recButton = nullptr;  // botón [Grabar] asociado
    HWND hEditPanelHotkey = nullptr;   // M-17
    HWND hBtnRecPanelHotkey = nullptr; // M-17

    // M-05: campos de conmutador
    HWND hLabelBtnOffPath = nullptr;
    HWND hEditBtnOffPath = nullptr;
    HWND hBtnBrowseOffPath = nullptr;
    HWND hCheckBtnDefaultOn = nullptr;
    HWND hCheckBtnConfirm = nullptr; // M-23
    HWND hComboBtnAudio = nullptr;   // M-21
    HWND hLabelBtnArgs = nullptr;    // M-21: "Argumentos:" / "Paso o nivel (%):"

    // Status label
    HWND hLabelStatus = nullptr;
};

std::wstring GetWindowTextString(HWND hWnd) {
    int len = GetWindowTextLengthW(hWnd);
    if (len <= 0) return L"";
    std::wstring buf(len + 1, 0);
    GetWindowTextW(hWnd, &buf[0], len + 1);
    buf.resize(len);
    return buf;
}

std::wstring BrowseForFile(HWND parent, const wchar_t* filter, const wchar_t* title) {
    wchar_t filename[MAX_PATH] = { 0 };
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = parent;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameW(&ofn)) {
        return std::wstring(filename);
    }
    return L"";
}

std::wstring BrowseForFolder(HWND parent, const wchar_t* title) {
    BROWSEINFOW bi{};
    bi.hwndOwner = parent;
    bi.lpszTitle = title;
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (pidl) {
        wchar_t path[MAX_PATH] = { 0 };
        if (SHGetPathFromIDListW(pidl, path)) {
            CoTaskMemFree(pidl);
            return std::wstring(path);
        }
        CoTaskMemFree(pidl);
    }
    return L"";
}

// Botón por defecto al pulsar "+ Añadir" (o "Añadir botón aquí" desde el panel, M-19)
ButtonItem MakeNewButton() {
    ButtonItem btn;
    btn.id = "btn_" + std::to_string(GetTickCount64() % 100000);
    btn.label = L"Nuevo Botón";
    btn.action.type = ActionType::Exec;
    btn.action.path = L"%WINDIR%\\System32\\notepad.exe"; // ruta válida en cualquier equipo (M-10)
    btn.action.hidden = false;
    return btn;
}

// M-22: "Code.exe, obs64.exe" <-> lista
std::vector<std::wstring> ParseAppList(const std::wstring& text) {
    std::vector<std::wstring> apps;
    size_t start = 0;
    while (start <= text.size()) {
        size_t comma = text.find_first_of(L",;", start);
        std::wstring part = text.substr(start, comma == std::wstring::npos ? std::wstring::npos : comma - start);
        size_t b = part.find_first_not_of(L" \t");
        size_t e = part.find_last_not_of(L" \t");
        if (b != std::wstring::npos) apps.push_back(part.substr(b, e - b + 1));
        if (comma == std::wstring::npos) break;
        start = comma + 1;
    }
    return apps;
}

std::wstring JoinAppList(const std::vector<std::wstring>& apps) {
    std::wstring out;
    for (size_t i = 0; i < apps.size(); ++i) out += (i ? L", " : L"") + apps[i];
    return out;
}

void SetControlFont(HWND hWnd, HFONT hFont) {
    SendMessageW(hWnd, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
}

// Actualizar textos dinámicos de sliders
void UpdateSliderLabels(DialogState& state) {
    int cols = static_cast<int>(SendMessageW(state.hSliderCols, TBM_GETPOS, 0, 0));
    int rows = static_cast<int>(SendMessageW(state.hSliderRows, TBM_GETPOS, 0, 0));
    int bSize = static_cast<int>(SendMessageW(state.hSliderBtnSize, TBM_GETPOS, 0, 0));
    int spc = static_cast<int>(SendMessageW(state.hSliderSpacing, TBM_GETPOS, 0, 0));
    int opc = static_cast<int>(SendMessageW(state.hSliderOpacity, TBM_GETPOS, 0, 0));
    int fdbk = static_cast<int>(SendMessageW(state.hSliderFeedback, TBM_GETPOS, 0, 0));

    SetWindowTextW(state.hLabelColsVal, std::to_wstring(cols).c_str());
    SetWindowTextW(state.hLabelRowsVal, std::to_wstring(rows).c_str());
    SetWindowTextW(state.hLabelBtnSizeVal, (std::to_wstring(bSize) + L" px").c_str());
    SetWindowTextW(state.hLabelSpacingVal, (std::to_wstring(spc) + L" px").c_str());
    SetWindowTextW(state.hLabelOpacityVal, (std::to_wstring(opc) + L" %").c_str());
    SetWindowTextW(state.hLabelFeedbackVal, (std::to_wstring(fdbk) + L" ms").c_str());
    if (state.hSliderUiScale) {
        int scalePct = static_cast<int>(SendMessageW(state.hSliderUiScale, TBM_GETPOS, 0, 0));
        SetWindowTextW(state.hLabelUiScaleVal, (std::to_wstring(scalePct) + L" %").c_str());
    }
    if (state.hSliderIconScale) {
        int iconPct = static_cast<int>(SendMessageW(state.hSliderIconScale, TBM_GETPOS, 0, 0));
        SetWindowTextW(state.hLabelIconScaleVal, (std::to_wstring(iconPct) + L" %").c_str());
    }
}

void SwitchTab(DialogState& state, int newTab) {
    state.currentTab = newTab;
    for (HWND h : state.controlsTab0) ShowWindow(h, newTab == 0 ? SW_SHOW : SW_HIDE);
    for (HWND h : state.controlsTab1) ShowWindow(h, newTab == 1 ? SW_SHOW : SW_HIDE);
    for (HWND h : state.controlsTab2) ShowWindow(h, newTab == 2 ? SW_SHOW : SW_HIDE);
}

void RefreshProfilesList(DialogState& state) {
    SendMessageW(state.hListProfiles, LB_RESETCONTENT, 0, 0);
    for (size_t i = 0; i < state.editConfig.profiles.size(); ++i) {
        const auto& p = state.editConfig.profiles[i];
        std::wstring display = (p.icon.empty() ? L"" : (p.icon + L" ")) + p.name;
        SendMessageW(state.hListProfiles, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(display.c_str()));
    }

    if (state.selectedProfile >= static_cast<int>(state.editConfig.profiles.size())) {
        state.selectedProfile = static_cast<int>(state.editConfig.profiles.size()) - 1;
    }
    if (state.selectedProfile < 0 && !state.editConfig.profiles.empty()) {
        state.selectedProfile = 0;
    }

    if (state.selectedProfile >= 0) {
        SendMessageW(state.hListProfiles, LB_SETCURSEL, state.selectedProfile, 0);
        const auto& prof = state.editConfig.profiles[state.selectedProfile];
        SetWindowTextW(state.hEditProfName, prof.name.c_str());
        SetWindowTextW(state.hEditProfIcon, prof.icon.c_str());
        SetWindowTextW(state.hEditProfId, utils::Utf8ToWide(prof.id).c_str());
        SetWindowTextW(state.hEditProfApps, JoinAppList(prof.autoSwitch).c_str()); // M-22
    } else {
        SetWindowTextW(state.hEditProfName, L"");
        SetWindowTextW(state.hEditProfIcon, L"");
        SetWindowTextW(state.hEditProfId, L"");
        SetWindowTextW(state.hEditProfApps, L"");
    }
}

// =========================
// M-03: Grabación de hotkeys
// =========================
void StopHotkeyRecording(DialogState& state, bool restorePrevious) {
    if (!state.recordingHotkey) return;
    state.recordingHotkey = false;
    if (restorePrevious && state.recEdit) {
        SetWindowTextW(state.recEdit, state.hotkeyBeforeRecording.c_str());
    }
    if (state.recButton) SetWindowTextW(state.recButton, L"Grabar");
    if (state.hLabelStatus) SetWindowTextW(state.hLabelStatus, L"✓ Listo para editar");
}

void StartHotkeyRecording(DialogState& state, HWND edit, HWND button) {
    if (state.recordingHotkey) {
        bool same = (state.recEdit == edit);
        StopHotkeyRecording(state, true);
        if (same) return; // segundo clic en [Cancelar]
    }
    state.recEdit = edit;
    state.recButton = button;
    state.hotkeyBeforeRecording = GetWindowTextString(edit);
    state.recordingHotkey = true;
    SetWindowTextW(edit, L"Pulsa la combinación...");
    SetWindowTextW(button, L"Cancelar");
    SetWindowTextW(state.hLabelStatus, L"⌨ Pulsa la combinación de teclas (Esc para cancelar)");
    SetFocus(edit);
}

bool IsModifierVk(UINT vk) {
    return vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL ||
           vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT ||
           vk == VK_MENU || vk == VK_LMENU || vk == VK_RMENU ||
           vk == VK_LWIN || vk == VK_RWIN;
}

UINT CurrentModifiers() {
    UINT mods = 0;
    if (GetKeyState(VK_CONTROL) & 0x8000) mods |= MOD_CONTROL;
    if (GetKeyState(VK_MENU) & 0x8000) mods |= MOD_ALT;
    if (GetKeyState(VK_SHIFT) & 0x8000) mods |= MOD_SHIFT;
    if ((GetKeyState(VK_LWIN) & 0x8000) || (GetKeyState(VK_RWIN) & 0x8000)) mods |= MOD_WIN;
    return mods;
}

LRESULT CALLBACK HotkeyEditSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                        UINT_PTR uIdSubclass, DWORD_PTR dwRefData) {
    auto* state = reinterpret_cast<DialogState*>(dwRefData);
    if (state && state->recordingHotkey && hWnd == state->recEdit) {
        switch (uMsg) {
            case WM_GETDLGCODE:
                return DLGC_WANTALLKEYS | DLGC_WANTCHARS;

            case WM_KEYDOWN:
            case WM_SYSKEYDOWN: {
                UINT vk = static_cast<UINT>(wParam);
                UINT mods = CurrentModifiers();

                if (IsModifierVk(vk)) {
                    // Vista previa parcial de los modificadores pulsados
                    std::wstring partial;
                    if (mods & MOD_CONTROL) partial += L"Ctrl+";
                    if (mods & MOD_ALT) partial += L"Alt+";
                    if (mods & MOD_SHIFT) partial += L"Shift+";
                    if (mods & MOD_WIN) partial += L"Win+";
                    SetWindowTextW(hWnd, (partial + L"...").c_str());
                    return 0;
                }

                if (vk == VK_ESCAPE && mods == 0) {
                    StopHotkeyRecording(*state, true);
                    return 0;
                }

                std::wstring combo = HotkeyManager::FormatHotkey(mods, vk);
                if (combo.empty()) {
                    SetWindowTextW(state->hLabelStatus, L"⚠ Tecla no soportada para atajos globales, prueba otra");
                    return 0;
                }
                if (mods == 0) {
                    SetWindowTextW(state->hLabelStatus, L"⚠ Aviso: un atajo sin modificadores bloquea esa tecla en todo el sistema");
                } else {
                    SetWindowTextW(state->hLabelStatus, (L"✓ Atajo capturado: " + combo).c_str());
                }
                state->recordingHotkey = false;
                SetWindowTextW(hWnd, combo.c_str());
                if (state->recButton) SetWindowTextW(state->recButton, L"Grabar");
                return 0;
            }

            case WM_CHAR:
            case WM_SYSCHAR:
            case WM_KEYUP:
            case WM_SYSKEYUP:
            case WM_DEADCHAR:
            case WM_SYSDEADCHAR:
                return 0;

            case WM_KILLFOCUS:
                StopHotkeyRecording(*state, true);
                break;
        }
    }

    if (uMsg == WM_NCDESTROY) {
        RemoveWindowSubclass(hWnd, HotkeyEditSubclassProc, uIdSubclass);
    }
    return DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

// =========================
// M-05: Conmutadores
// =========================
constexpr int kActionTypeToggleIndex = 3;
constexpr int kActionTypeKeysIndex = 4;   // M-15
constexpr int kActionTypeMultiIndex = 5;  // M-16
constexpr int kActionTypeAudioIndex = 6;  // M-21
const wchar_t* const kAudioCommands[] = { L"mute", L"micMute", L"volumeUp", L"volumeDown", L"volumeSet" };

void UpdateActionTypeFields(DialogState& state, int typeIndex) {
    bool isToggle = (typeIndex == kActionTypeToggleIndex);
    bool isKeys = (typeIndex == kActionTypeKeysIndex);
    bool isMulti = (typeIndex == kActionTypeMultiIndex);
    bool isAudio = (typeIndex == kActionTypeAudioIndex);
    // M-21: el comando de audio se elige en un desplegable que ocupa el lugar de la ruta
    const bool onButtonsTab = (state.currentTab == 2);
    ShowWindow(state.hComboBtnAudio, (onButtonsTab && isAudio) ? SW_SHOW : SW_HIDE);
    ShowWindow(state.hEditBtnPath, (onButtonsTab && !isAudio) ? SW_SHOW : SW_HIDE);
    SetWindowTextW(state.hLabelBtnArgs, isAudio ? L"Paso o nivel (%):" : L"Argumentos:");
    // M-16: los pasos de una macro se editan en config.json; aquí solo se muestra un resumen
    SendMessageW(state.hEditBtnPath, EM_SETREADONLY, isMulti ? TRUE : FALSE, 0);
    if (isAudio) {
        SetWindowTextW(state.hLabelBtnPath, L"Comando de audio:");
    } else if (isMulti) {
        SetWindowTextW(state.hLabelBtnPath, L"Pasos de la macro (se editan en config.json):");
    } else if (typeIndex == 2) {
        SetWindowTextW(state.hLabelBtnPath, L"Destino (URL/Carpeta):");
    } else if (isKeys) {
        SetWindowTextW(state.hLabelBtnPath, L"Teclas (ej. Ctrl+Shift+M, Alt+Tab) o texto a escribir:");
    } else if (isToggle) {
        SetWindowTextW(state.hLabelBtnPath, L"Acción ON (programa, script, URL o carpeta):");
    } else {
        SetWindowTextW(state.hLabelBtnPath, L"Ruta ejecutable / script:");
    }
    EnableWindow(state.hLabelBtnOffPath, isToggle);
    EnableWindow(state.hEditBtnOffPath, isToggle);
    EnableWindow(state.hBtnBrowseOffPath, isToggle);
    EnableWindow(state.hCheckBtnDefaultOn, isToggle);
    // M-15: las acciones de teclado no usan ruta, argumentos, carpeta ni ventana
    const bool noProcessFields = isKeys || isMulti || isAudio;
    EnableWindow(state.hBtnBrowsePath, !noProcessFields);
    EnableWindow(state.hEditBtnArgs, !(isKeys || isMulti)); // audio: paso o nivel
    EnableWindow(state.hEditBtnWorkDir, !noProcessFields);
    if (state.hBtnBrowseWorkDir) EnableWindow(state.hBtnBrowseWorkDir, !noProcessFields);
    EnableWindow(state.hCheckBtnHidden, !noProcessFields);
}

// M-15: "Ctrl+Shift+M" -> keys ; cualquier otro texto -> text
ButtonAction MakeKeysAction(const std::wstring& input) {
    ButtonAction a;
    a.type = ActionType::Keys;
    std::vector<KeySender::KeyCombo> combos;
    if (KeySender::ParseKeySequence(input, combos)) a.keys = input;
    else a.text = input;
    return a;
}

// Deduce el tipo de sub-acción a partir del texto introducido (exe -> exec, bat/cmd -> batch, URL/carpeta/otros -> open)
ButtonAction InferSimpleAction(const std::wstring& text) {
    ButtonAction a;
    std::wstring lower = text;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::towlower);
    auto endsWith = [&](const wchar_t* ext) {
        size_t n = wcslen(ext);
        return lower.size() >= n && lower.compare(lower.size() - n, n, ext) == 0;
    };

    std::vector<KeySender::KeyCombo> combos;
    if (text.empty()) {
        a.type = ActionType::Exec; // quedará marcado como inválido por la validación
    } else if (text.find_first_of(L".\\/:") == std::wstring::npos && KeySender::ParseKeySequence(text, combos)) {
        return MakeKeysAction(text); // M-15: "Ctrl+Shift+M" en un conmutador
    } else if (utils::IsUrlOrUri(text)) {
        a.type = ActionType::Open;
    } else if (endsWith(L".bat") || endsWith(L".cmd")) {
        a.type = ActionType::Batch;
    } else if (endsWith(L".exe") || endsWith(L".com")) {
        a.type = ActionType::Exec;
    } else {
        a.type = ActionType::Open; // carpeta, documento o protocolo
    }

    if (a.type == ActionType::Open) a.target = text;
    else a.path = text;
    return a;
}

// M-16: "3 pasos: exec Code.exe → open https://github.com → keys Win+Up"
std::wstring MultiSummary(const ButtonItem& btn) {
    std::wstring out = std::to_wstring(btn.steps.size()) + (btn.steps.size() == 1 ? L" paso: " : L" pasos: ");
    for (size_t i = 0; i < btn.steps.size(); ++i) {
        const ButtonAction& a = btn.steps[i].action;
        const wchar_t* t = a.type == ActionType::Exec ? L"exec" : a.type == ActionType::Batch ? L"batch"
                         : a.type == ActionType::Open ? L"open" : a.type == ActionType::Keys ? L"keys"
                         : a.type == ActionType::Audio ? L"audio" : L"?";
        std::wstring target = a.type == ActionType::Open ? a.target
                            : a.type == ActionType::Keys ? (a.keys.empty() ? a.text : a.keys)
                            : a.type == ActionType::Audio ? a.audioCommand : a.path;
        size_t slash = target.find_last_of(L"\\/");
        if (a.type != ActionType::Open && a.type != ActionType::Keys && slash != std::wstring::npos) target = target.substr(slash + 1);
        if (i > 0) out += L" → ";
        if (btn.steps[i].delayMs > 0) out += L"(" + std::to_wstring(btn.steps[i].delayMs) + L" ms) ";
        out += std::wstring(t) + L" " + target;
    }
    return out;
}

std::wstring SimpleActionText(const ButtonAction& a) {
    if (a.type == ActionType::Keys) return a.keys.empty() ? a.text : a.keys; // M-15
    if (a.type == ActionType::Audio) return a.audioCommand;                  // M-21
    return a.type == ActionType::Open ? a.target : a.path;
}

void SaveCurrentButtonDetail(DialogState& state) {
    StopHotkeyRecording(state, true);
    if (state.selectedProfile < 0 || state.selectedProfile >= static_cast<int>(state.editConfig.profiles.size())) return;
    auto& prof = state.editConfig.profiles[state.selectedProfile];
    if (state.selectedButton < 0 || state.selectedButton >= static_cast<int>(prof.buttons.size())) return;

    auto& btn = prof.buttons[state.selectedButton];
    btn.label = GetWindowTextString(state.hEditBtnLabel);
    btn.subLabel = GetWindowTextString(state.hEditBtnSubLabel);
    btn.iconPath = GetWindowTextString(state.hEditBtnIcon);
    btn.badge = GetWindowTextString(state.hEditBtnBadge);

    // Accent
    int selAccent = static_cast<int>(SendMessageW(state.hComboBtnAccent, CB_GETCURSEL, 0, 0));
    const wchar_t* accents[] = { L"", L"blue", L"emerald", L"amber", L"rose", L"cyan", L"purple", L"orange" };
    if (selAccent >= 0 && selAccent < 8) {
        btn.accentColor = accents[selAccent];
    }

    // Action type
    int selType = static_cast<int>(SendMessageW(state.hComboBtnActionType, CB_GETCURSEL, 0, 0));
    std::wstring pathOrTarget = GetWindowTextString(state.hEditBtnPath);
    if (selType == 0) { // Exec
        btn.action.type = ActionType::Exec;
        btn.action.path = pathOrTarget;
        btn.action.target.clear();
    } else if (selType == 1) { // Batch
        btn.action.type = ActionType::Batch;
        btn.action.path = pathOrTarget;
        btn.action.target.clear();
    } else if (selType == 2) { // Open
        btn.action.type = ActionType::Open;
        btn.action.target = pathOrTarget;
        btn.action.path.clear();
    } else if (selType == kActionTypeKeysIndex) { // M-15
        btn.action = MakeKeysAction(pathOrTarget);
    } else if (selType == kActionTypeAudioIndex) { // M-21
        btn.action = ButtonAction{};
        btn.action.type = ActionType::Audio;
        int sel = static_cast<int>(SendMessageW(state.hComboBtnAudio, CB_GETCURSEL, 0, 0));
        btn.action.audioCommand = kAudioCommands[(sel >= 0 && sel < 5) ? sel : 0];
        int number = _wtoi(GetWindowTextString(state.hEditBtnArgs).c_str());
        if (btn.action.audioCommand == L"volumeSet") btn.action.audioLevel = std::clamp(number, 0, 100);
        else btn.action.audioStep = number > 0 ? std::clamp(number, 1, 50) : 5;
    } else if (selType == kActionTypeMultiIndex) { // M-16
        if (btn.action.type != ActionType::Multi) {
            // Convertir el botón en macro: su acción actual pasa a ser el primer paso
            ButtonAction first = btn.action;
            if (first.type == ActionType::Toggle) first = btn.toggleAction.onAction;
            btn.steps.clear();
            if (first.type != ActionType::Invalid) btn.steps.push_back(MultiStep{ first, 0 });
            btn.action = ButtonAction{};
            btn.action.type = ActionType::Multi;
        }
    } else { // M-05: Toggle
        btn.action = ButtonAction{};
        btn.action.type = ActionType::Toggle;
        btn.toggleAction.onAction = InferSimpleAction(pathOrTarget);
        btn.toggleAction.offAction = InferSimpleAction(GetWindowTextString(state.hEditBtnOffPath));
        btn.toggleAction.defaultOn = (SendMessageW(state.hCheckBtnDefaultOn, BM_GETCHECK, 0, 0) == BST_CHECKED);
    }

    std::wstring args = GetWindowTextString(state.hEditBtnArgs);
    std::wstring workDir = GetWindowTextString(state.hEditBtnWorkDir);
    bool hidden = (SendMessageW(state.hCheckBtnHidden, BM_GETCHECK, 0, 0) == BST_CHECKED);
    if (btn.action.type == ActionType::Toggle) {
        // En el editor visual, argumentos / carpeta / ocultar se comparten entre ON y OFF
        for (ButtonAction* sub : { &btn.toggleAction.onAction, &btn.toggleAction.offAction }) {
            sub->args = args;
            sub->workDir = workDir;
            sub->hidden = hidden;
        }
    } else if (btn.action.type != ActionType::Keys && btn.action.type != ActionType::Multi &&
               btn.action.type != ActionType::Audio) {
        btn.action.args = args;
        btn.action.workDir = workDir;
        btn.action.hidden = hidden;
    }

    // M-03: Hotkey (normalizado; vacío si no es válido)
    btn.hotkey = HotkeyManager::Normalize(GetWindowTextString(state.hEditBtnHotkey));
    btn.confirm = (SendMessageW(state.hCheckBtnConfirm, BM_GETCHECK, 0, 0) == BST_CHECKED); // M-23
}

void RefreshButtonsList(DialogState& state) {
    SendMessageW(state.hListButtons, LB_RESETCONTENT, 0, 0);
    if (state.selectedProfile < 0 || state.selectedProfile >= static_cast<int>(state.editConfig.profiles.size())) {
        return;
    }

    const auto& prof = state.editConfig.profiles[state.selectedProfile];
    for (size_t i = 0; i < prof.buttons.size(); ++i) {
        const auto& btn = prof.buttons[i];
        std::wstring typeStr = L"[exec]";
        if (btn.action.type == ActionType::Batch) typeStr = L"[batch]";
        else if (btn.action.type == ActionType::Open) typeStr = L"[open]";
        else if (btn.action.type == ActionType::Toggle) typeStr = L"[toggle]";
        else if (btn.action.type == ActionType::Keys) typeStr = L"[keys]";
        else if (btn.action.type == ActionType::Multi) typeStr = L"[multi]";
        else if (btn.action.type == ActionType::Audio) typeStr = L"[audio]";

        std::wstring itemStr = std::to_wstring(i + 1) + L". " + typeStr + L" " +
                               (btn.label.empty() ? L"(Sin título)" : btn.label);
        SendMessageW(state.hListButtons, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(itemStr.c_str()));
    }

    if (state.selectedButton >= static_cast<int>(prof.buttons.size())) {
        state.selectedButton = static_cast<int>(prof.buttons.size()) - 1;
    }
    if (state.selectedButton < 0 && !prof.buttons.empty()) {
        state.selectedButton = 0;
    }

    if (state.selectedButton >= 0) {
        SendMessageW(state.hListButtons, LB_SETCURSEL, state.selectedButton, 0);
        const auto& btn = prof.buttons[state.selectedButton];

        SetWindowTextW(state.hEditBtnLabel, btn.label.c_str());
        SetWindowTextW(state.hEditBtnSubLabel, btn.subLabel.c_str());
        SetWindowTextW(state.hEditBtnIcon, btn.iconPath.c_str());
        SetWindowTextW(state.hEditBtnBadge, btn.badge.c_str());

        // ComboBox Accent
        const wchar_t* accents[] = { L"", L"blue", L"emerald", L"amber", L"rose", L"cyan", L"purple", L"orange" };
        int accentIndex = 0;
        for (int a = 1; a < 8; ++a) {
            if (btn.accentColor == accents[a]) { accentIndex = a; break; }
        }
        SendMessageW(state.hComboBtnAccent, CB_SETCURSEL, accentIndex, 0);

        // Action Type
        int typeIndex = 0;
        if (btn.action.type == ActionType::Batch) typeIndex = 1;
        else if (btn.action.type == ActionType::Open) typeIndex = 2;
        else if (btn.action.type == ActionType::Toggle) typeIndex = kActionTypeToggleIndex;
        else if (btn.action.type == ActionType::Keys) typeIndex = kActionTypeKeysIndex;
        else if (btn.action.type == ActionType::Multi) typeIndex = kActionTypeMultiIndex;
        else if (btn.action.type == ActionType::Audio) typeIndex = kActionTypeAudioIndex;
        SendMessageW(state.hComboBtnActionType, CB_SETCURSEL, typeIndex, 0);
        UpdateActionTypeFields(state, typeIndex);

        // Path or Target (en conmutadores: acción ON / OFF)
        const bool isToggle = (typeIndex == kActionTypeToggleIndex);
        const ButtonAction& mainAction = isToggle ? btn.toggleAction.onAction : btn.action;
        if (isToggle) {
            SetWindowTextW(state.hEditBtnPath, SimpleActionText(btn.toggleAction.onAction).c_str());
            SetWindowTextW(state.hEditBtnOffPath, SimpleActionText(btn.toggleAction.offAction).c_str());
        } else if (typeIndex == kActionTypeMultiIndex) {
            SetWindowTextW(state.hEditBtnPath, MultiSummary(btn).c_str()); // M-16
            SetWindowTextW(state.hEditBtnOffPath, L"");
        } else {
            SetWindowTextW(state.hEditBtnPath, SimpleActionText(btn.action).c_str());
            SetWindowTextW(state.hEditBtnOffPath, L"");
        }
        SendMessageW(state.hCheckBtnDefaultOn, BM_SETCHECK, (isToggle && btn.toggleAction.defaultOn) ? BST_CHECKED : BST_UNCHECKED, 0);

        SetWindowTextW(state.hEditBtnArgs, mainAction.args.c_str());
        if (typeIndex == kActionTypeAudioIndex) { // M-21
            int cmdIndex = 0;
            for (int c = 0; c < 5; ++c) if (btn.action.audioCommand == kAudioCommands[c]) cmdIndex = c;
            SendMessageW(state.hComboBtnAudio, CB_SETCURSEL, cmdIndex, 0);
            int number = (btn.action.audioCommand == L"volumeSet") ? btn.action.audioLevel : btn.action.audioStep;
            SetWindowTextW(state.hEditBtnArgs, std::to_wstring(number).c_str());
        }
        SetWindowTextW(state.hEditBtnWorkDir, mainAction.workDir.c_str());
        SendMessageW(state.hCheckBtnHidden, BM_SETCHECK, mainAction.hidden ? BST_CHECKED : BST_UNCHECKED, 0);
        SetWindowTextW(state.hEditBtnHotkey, btn.hotkey.c_str());
        SendMessageW(state.hCheckBtnConfirm, BM_SETCHECK, btn.confirm ? BST_CHECKED : BST_UNCHECKED, 0); // M-23
    } else {
        SetWindowTextW(state.hEditBtnLabel, L"");
        SetWindowTextW(state.hEditBtnSubLabel, L"");
        SetWindowTextW(state.hEditBtnIcon, L"");
        SetWindowTextW(state.hEditBtnBadge, L"");
        SendMessageW(state.hComboBtnAccent, CB_SETCURSEL, 0, 0);
        SendMessageW(state.hComboBtnActionType, CB_SETCURSEL, 0, 0);
        SetWindowTextW(state.hLabelBtnPath, L"Ruta ejecutable:");
        SetWindowTextW(state.hEditBtnPath, L"");
        SetWindowTextW(state.hEditBtnArgs, L"");
        SetWindowTextW(state.hEditBtnWorkDir, L"");
        SendMessageW(state.hCheckBtnHidden, BM_SETCHECK, BST_CHECKED, 0);
        SetWindowTextW(state.hEditBtnHotkey, L"");
        SendMessageW(state.hCheckBtnConfirm, BM_SETCHECK, BST_UNCHECKED, 0);
        SetWindowTextW(state.hEditBtnOffPath, L"");
        SendMessageW(state.hCheckBtnDefaultOn, BM_SETCHECK, BST_UNCHECKED, 0);
        UpdateActionTypeFields(state, 0);
    }
}

void ReadAllData(DialogState& state) {
    // 1. Tab Ventana
    state.editConfig.window.columns = static_cast<int>(SendMessageW(state.hSliderCols, TBM_GETPOS, 0, 0));
    state.editConfig.window.rows = static_cast<int>(SendMessageW(state.hSliderRows, TBM_GETPOS, 0, 0));
    state.editConfig.window.buttonSize = static_cast<int>(SendMessageW(state.hSliderBtnSize, TBM_GETPOS, 0, 0));
    state.editConfig.window.spacing = static_cast<int>(SendMessageW(state.hSliderSpacing, TBM_GETPOS, 0, 0));
    int opcInt = static_cast<int>(SendMessageW(state.hSliderOpacity, TBM_GETPOS, 0, 0));
    state.editConfig.window.opacity = opcInt / 100.0;

    int themeSel = static_cast<int>(SendMessageW(state.hComboTheme, CB_GETCURSEL, 0, 0));
    state.editConfig.window.theme = (themeSel >= 0 && themeSel < kThemeCount) ? kThemes[themeSel].id : kThemes[0].id;

    state.editConfig.window.alwaysOnTop = (SendMessageW(state.hCheckTopmost, BM_GETCHECK, 0, 0) == BST_CHECKED);
    state.editConfig.window.showSystemStats = (SendMessageW(state.hCheckStats, BM_GETCHECK, 0, 0) == BST_CHECKED);
    state.editConfig.window.minimizeToTray = (SendMessageW(state.hCheckTray, BM_GETCHECK, 0, 0) == BST_CHECKED);
    state.editConfig.window.autoStart = (SendMessageW(state.hCheckAutoStart, BM_GETCHECK, 0, 0) == BST_CHECKED);
    state.editConfig.window.autoSwitchProfiles = (SendMessageW(state.hCheckAutoSwitch, BM_GETCHECK, 0, 0) == BST_CHECKED); // M-22
    state.editConfig.executingFeedbackMs = static_cast<int>(SendMessageW(state.hSliderFeedback, TBM_GETPOS, 0, 0));
    state.editConfig.window.uiScale = static_cast<int>(SendMessageW(state.hSliderUiScale, TBM_GETPOS, 0, 0)) / 100.0; // M-14
    state.editConfig.window.iconScale = static_cast<int>(SendMessageW(state.hSliderIconScale, TBM_GETPOS, 0, 0));
    if (state.recordingHotkey && state.recEdit == state.hEditPanelHotkey) StopHotkeyRecording(state, true);
    state.editConfig.window.toggleHotkey = HotkeyManager::Normalize(GetWindowTextString(state.hEditPanelHotkey)); // M-17

    // 2. Tab Perfiles (guardar perfil seleccionado)
    if (state.selectedProfile >= 0 && state.selectedProfile < static_cast<int>(state.editConfig.profiles.size())) {
        auto& p = state.editConfig.profiles[state.selectedProfile];
        p.name = GetWindowTextString(state.hEditProfName);
        p.icon = GetWindowTextString(state.hEditProfIcon);
        std::wstring idW = GetWindowTextString(state.hEditProfId);
        if (!idW.empty()) {
            p.id = utils::WideToUtf8(idW);
        }
        p.autoSwitch = ParseAppList(GetWindowTextString(state.hEditProfApps)); // M-22
    }

    // 3. Tab Botones (guardar botón seleccionado)
    SaveCurrentButtonDetail(state);
}

LRESULT CALLBACK DialogWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    DialogState* pState = reinterpret_cast<DialogState*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));

    switch (uMsg) {
        case WM_CREATE: {
            CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            pState = static_cast<DialogState*>(cs->lpCreateParams);
            pState->hDlg = hWnd;
            SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pState));

            // Fuentes Segoe UI
            pState->hFontNormal = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

            pState->hFontBold = CreateFontW(-13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

            pState->hFontStatus = CreateFontW(-12, 0, 0, 0, FW_NORMAL, TRUE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

            // Crear Tab Control
            pState->hTab = CreateWindowExW(0, WC_TABCONTROL, L"",
                WS_CHILD | WS_CLIPSIBLINGS | WS_VISIBLE,
                10, 10, 700, 480, hWnd, reinterpret_cast<HMENU>(IDC_TAB_MAIN), cs->hInstance, nullptr);
            SetControlFont(pState->hTab, pState->hFontBold);

            TCITEMW tie{};
            tie.mask = TCIF_TEXT;
            tie.pszText = const_cast<wchar_t*>(L"1. Apariencia de Ventana");
            SendMessageW(pState->hTab, TCM_INSERTITEM, 0, reinterpret_cast<LPARAM>(&tie));
            tie.pszText = const_cast<wchar_t*>(L"2. Perfiles");
            SendMessageW(pState->hTab, TCM_INSERTITEM, 1, reinterpret_cast<LPARAM>(&tie));
            tie.pszText = const_cast<wchar_t*>(L"3. Botones y Acciones");
            SendMessageW(pState->hTab, TCM_INSERTITEM, 2, reinterpret_cast<LPARAM>(&tie));

            // ==========================================
            // PESTAÑA 1: APARIENCIA
            // ==========================================
            auto AddTab0 = [&](HWND h) { pState->controlsTab0.push_back(h); SetControlFont(h, pState->hFontNormal); return h; };

            int yOff = 50;
            AddTab0(CreateWindowExW(0, L"STATIC", L"Columnas:", WS_CHILD, 30, yOff, 120, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hSliderCols = AddTab0(CreateWindowExW(0, TRACKBAR_CLASS, L"", WS_CHILD | TBS_AUTOTICKS, 160, yOff, 200, 24, hWnd, reinterpret_cast<HMENU>(IDC_SLIDER_COLS), cs->hInstance, nullptr));
            pState->hLabelColsVal = AddTab0(CreateWindowExW(0, L"STATIC", L"4", WS_CHILD, 370, yOff, 50, 20, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_COLS_VAL), cs->hInstance, nullptr));
            SendMessageW(pState->hSliderCols, TBM_SETRANGE, TRUE, MAKELPARAM(1, 16));
            SendMessageW(pState->hSliderCols, TBM_SETPOS, TRUE, pState->editConfig.window.columns);

            yOff += 35;
            AddTab0(CreateWindowExW(0, L"STATIC", L"Filas:", WS_CHILD, 30, yOff, 120, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hSliderRows = AddTab0(CreateWindowExW(0, TRACKBAR_CLASS, L"", WS_CHILD | TBS_AUTOTICKS, 160, yOff, 200, 24, hWnd, reinterpret_cast<HMENU>(IDC_SLIDER_ROWS), cs->hInstance, nullptr));
            pState->hLabelRowsVal = AddTab0(CreateWindowExW(0, L"STATIC", L"3", WS_CHILD, 370, yOff, 50, 20, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_ROWS_VAL), cs->hInstance, nullptr));
            SendMessageW(pState->hSliderRows, TBM_SETRANGE, TRUE, MAKELPARAM(1, 12));
            SendMessageW(pState->hSliderRows, TBM_SETPOS, TRUE, pState->editConfig.window.rows);

            yOff += 35;
            AddTab0(CreateWindowExW(0, L"STATIC", L"Tamaño Botón (px):", WS_CHILD, 30, yOff, 120, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hSliderBtnSize = AddTab0(CreateWindowExW(0, TRACKBAR_CLASS, L"", WS_CHILD, 160, yOff, 200, 24, hWnd, reinterpret_cast<HMENU>(IDC_SLIDER_BTNSIZE), cs->hInstance, nullptr));
            pState->hLabelBtnSizeVal = AddTab0(CreateWindowExW(0, L"STATIC", L"96 px", WS_CHILD, 370, yOff, 60, 20, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_BTNSIZE_VAL), cs->hInstance, nullptr));
            SendMessageW(pState->hSliderBtnSize, TBM_SETRANGE, TRUE, MAKELPARAM(48, 256));
            SendMessageW(pState->hSliderBtnSize, TBM_SETPOS, TRUE, pState->editConfig.window.buttonSize);

            yOff += 35;
            AddTab0(CreateWindowExW(0, L"STATIC", L"Espaciado (px):", WS_CHILD, 30, yOff, 120, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hSliderSpacing = AddTab0(CreateWindowExW(0, TRACKBAR_CLASS, L"", WS_CHILD, 160, yOff, 200, 24, hWnd, reinterpret_cast<HMENU>(IDC_SLIDER_SPACING), cs->hInstance, nullptr));
            pState->hLabelSpacingVal = AddTab0(CreateWindowExW(0, L"STATIC", L"8 px", WS_CHILD, 370, yOff, 60, 20, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_SPACING_VAL), cs->hInstance, nullptr));
            SendMessageW(pState->hSliderSpacing, TBM_SETRANGE, TRUE, MAKELPARAM(0, 48));
            SendMessageW(pState->hSliderSpacing, TBM_SETPOS, TRUE, pState->editConfig.window.spacing);

            yOff += 35;
            AddTab0(CreateWindowExW(0, L"STATIC", L"Opacidad Ventana:", WS_CHILD, 30, yOff, 120, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hSliderOpacity = AddTab0(CreateWindowExW(0, TRACKBAR_CLASS, L"", WS_CHILD, 160, yOff, 200, 24, hWnd, reinterpret_cast<HMENU>(IDC_SLIDER_OPACITY), cs->hInstance, nullptr));
            pState->hLabelOpacityVal = AddTab0(CreateWindowExW(0, L"STATIC", L"95 %", WS_CHILD, 370, yOff, 60, 20, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_OPACITY_VAL), cs->hInstance, nullptr));
            SendMessageW(pState->hSliderOpacity, TBM_SETRANGE, TRUE, MAKELPARAM(20, 100));
            SendMessageW(pState->hSliderOpacity, TBM_SETPOS, TRUE, static_cast<int>(pState->editConfig.window.opacity * 100));

            yOff += 35;
            AddTab0(CreateWindowExW(0, L"STATIC", L"Tema Visual:", WS_CHILD, 30, yOff + 3, 120, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hComboTheme = AddTab0(CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL, 160, yOff, 255, 260, hWnd, reinterpret_cast<HMENU>(IDC_COMBO_THEME), cs->hInstance, nullptr));
            int selectedThemeIdx = 0;
            for (int t = 0; t < kThemeCount; ++t) {
                SendMessageW(pState->hComboTheme, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(kThemes[t].displayName));
                if (pState->editConfig.window.theme == kThemes[t].id) selectedThemeIdx = t;
            }
            SendMessageW(pState->hComboTheme, CB_SETCURSEL, selectedThemeIdx, 0);

            yOff += 35;
            AddTab0(CreateWindowExW(0, L"STATIC", L"Animación Clic (ms):", WS_CHILD, 30, yOff, 120, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hSliderFeedback = AddTab0(CreateWindowExW(0, TRACKBAR_CLASS, L"", WS_CHILD, 160, yOff, 200, 24, hWnd, reinterpret_cast<HMENU>(IDC_SLIDER_FEEDBACK), cs->hInstance, nullptr));
            pState->hLabelFeedbackVal = AddTab0(CreateWindowExW(0, L"STATIC", L"800 ms", WS_CHILD, 370, yOff, 60, 20, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_FEEDBACK_VAL), cs->hInstance, nullptr));
            SendMessageW(pState->hSliderFeedback, TBM_SETRANGE, TRUE, MAKELPARAM(100, 3000));
            SendMessageW(pState->hSliderFeedback, TBM_SETPOS, TRUE, pState->editConfig.executingFeedbackMs);

            yOff += 35;
            pState->hCheckTopmost = AddTab0(CreateWindowExW(0, L"BUTTON", L"Siempre al Frente (Always on Top)", WS_CHILD | BS_AUTOCHECKBOX, 160, yOff, 280, 22, hWnd, reinterpret_cast<HMENU>(IDC_CHECK_TOPMOST), cs->hInstance, nullptr));
            SendMessageW(pState->hCheckTopmost, BM_SETCHECK, pState->editConfig.window.alwaysOnTop ? BST_CHECKED : BST_UNCHECKED, 0);

            yOff += 28;
            pState->hCheckStats = AddTab0(CreateWindowExW(0, L"BUTTON", L"Mostrar Telemetría CPU / RAM en el panel", WS_CHILD | BS_AUTOCHECKBOX, 160, yOff, 300, 22, hWnd, reinterpret_cast<HMENU>(IDC_CHECK_STATS), cs->hInstance, nullptr));
            SendMessageW(pState->hCheckStats, BM_SETCHECK, pState->editConfig.window.showSystemStats ? BST_CHECKED : BST_UNCHECKED, 0);

            // M-04: Minimizar a la bandeja
            yOff += 28;
            pState->hCheckTray = AddTab0(CreateWindowExW(0, L"BUTTON", L"Minimizar a la bandeja del sistema al cerrar (✕ / Alt+F4)", WS_CHILD | BS_AUTOCHECKBOX, 160, yOff, 380, 22, hWnd, reinterpret_cast<HMENU>(IDC_CHECK_TRAY), cs->hInstance, nullptr));
            SendMessageW(pState->hCheckTray, BM_SETCHECK, pState->editConfig.window.minimizeToTray ? BST_CHECKED : BST_UNCHECKED, 0);

            // M-07: Auto-inicio con Windows
            yOff += 28;
            pState->hCheckAutoStart = AddTab0(CreateWindowExW(0, L"BUTTON", L"Iniciar con Windows (arranca oculto en la bandeja)", WS_CHILD | BS_AUTOCHECKBOX, 160, yOff, 380, 22, hWnd, reinterpret_cast<HMENU>(IDC_CHECK_AUTOSTART), cs->hInstance, nullptr));
            SendMessageW(pState->hCheckAutoStart, BM_SETCHECK, pState->editConfig.window.autoStart ? BST_CHECKED : BST_UNCHECKED, 0);

            // M-22: cambio automático de perfil
            yOff += 28;
            pState->hCheckAutoSwitch = AddTab0(CreateWindowExW(0, L"BUTTON", L"Cambiar de perfil según la aplicación activa", WS_CHILD | BS_AUTOCHECKBOX, 160, yOff, 380, 22, hWnd, reinterpret_cast<HMENU>(IDC_CHECK_AUTOSWITCH), cs->hInstance, nullptr));
            SendMessageW(pState->hCheckAutoSwitch, BM_SETCHECK, pState->editConfig.window.autoSwitchProfiles ? BST_CHECKED : BST_UNCHECKED, 0);

            // M-14: escala de la interfaz (columna derecha)
            AddTab0(CreateWindowExW(0, L"STATIC", L"Escala interfaz:", WS_CHILD, 450, 50, 110, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hSliderUiScale = AddTab0(CreateWindowExW(0, TRACKBAR_CLASS, L"", WS_CHILD, 450, 72, 170, 24, hWnd, reinterpret_cast<HMENU>(IDC_SLIDER_UISCALE), cs->hInstance, nullptr));
            pState->hLabelUiScaleVal = AddTab0(CreateWindowExW(0, L"STATIC", L"100 %", WS_CHILD, 625, 74, 60, 20, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_UISCALE_VAL), cs->hInstance, nullptr));
            SendMessageW(pState->hSliderUiScale, TBM_SETRANGE, TRUE, MAKELPARAM(75, 200));
            SendMessageW(pState->hSliderUiScale, TBM_SETPAGESIZE, 0, 25);
            SendMessageW(pState->hSliderUiScale, TBM_SETPOS, TRUE, static_cast<int>(pState->editConfig.window.uiScale * 100.0 + 0.5));
            AddTab0(CreateWindowExW(0, L"STATIC", L"Se suma al escalado de Windows (100 % = tamaño normal).", WS_CHILD, 450, 100, 240, 36, hWnd, nullptr, cs->hInstance, nullptr));

            // M-17: atajo global para mostrar / ocultar el panel
            AddTab0(CreateWindowExW(0, L"STATIC", L"Atajo mostrar / ocultar panel:", WS_CHILD, 450, 150, 240, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditPanelHotkey = AddTab0(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", pState->editConfig.window.toggleHotkey.c_str(), WS_CHILD | ES_AUTOHSCROLL | ES_READONLY, 450, 172, 110, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_PANEL_HOTKEY), cs->hInstance, nullptr));
            SetWindowSubclass(pState->hEditPanelHotkey, HotkeyEditSubclassProc, 2, reinterpret_cast<DWORD_PTR>(pState));
            pState->hBtnRecPanelHotkey = AddTab0(CreateWindowExW(0, L"BUTTON", L"Grabar", WS_CHILD, 565, 172, 58, 22, hWnd, reinterpret_cast<HMENU>(IDC_BTN_REC_PANEL_HOTKEY), cs->hInstance, nullptr));
            AddTab0(CreateWindowExW(0, L"BUTTON", L"Quitar", WS_CHILD, 627, 172, 55, 22, hWnd, reinterpret_cast<HMENU>(IDC_BTN_CLEAR_PANEL_HOTKEY), cs->hInstance, nullptr));
            AddTab0(CreateWindowExW(0, L"STATIC", L"Muestra el panel desde cualquier aplicación; si ya está al frente, lo oculta en la bandeja.", WS_CHILD, 450, 200, 240, 50, hWnd, nullptr, cs->hInstance, nullptr));

            // Tamaño relativo del ícono respecto al botón (independiente de buttonSize)
            AddTab0(CreateWindowExW(0, L"STATIC", L"Tamaño icono (%):", WS_CHILD, 450, 265, 140, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hSliderIconScale = AddTab0(CreateWindowExW(0, TRACKBAR_CLASS, L"", WS_CHILD, 450, 287, 170, 24, hWnd, reinterpret_cast<HMENU>(IDC_SLIDER_ICONSCALE), cs->hInstance, nullptr));
            pState->hLabelIconScaleVal = AddTab0(CreateWindowExW(0, L"STATIC", L"45 %", WS_CHILD, 625, 289, 60, 20, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_ICONSCALE_VAL), cs->hInstance, nullptr));
            SendMessageW(pState->hSliderIconScale, TBM_SETRANGE, TRUE, MAKELPARAM(25, 100));
            SendMessageW(pState->hSliderIconScale, TBM_SETPAGESIZE, 0, 10);
            SendMessageW(pState->hSliderIconScale, TBM_SETPOS, TRUE, std::clamp(pState->editConfig.window.iconScale, 25, 100));
            AddTab0(CreateWindowExW(0, L"STATIC", L"Proporción del icono dentro del botón (100 % ocupa casi todo el botón, sin alterar su tamaño).", WS_CHILD, 450, 315, 240, 48, hWnd, nullptr, cs->hInstance, nullptr));

            UpdateSliderLabels(*pState);

            // ==========================================
            // PESTAÑA 2: PERFILES
            // ==========================================
            auto AddTab1 = [&](HWND h) { pState->controlsTab1.push_back(h); SetControlFont(h, pState->hFontNormal); return h; };

            AddTab1(CreateWindowExW(0, L"STATIC", L"Lista de Perfiles:", WS_CHILD, 30, 50, 150, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hListProfiles = AddTab1(CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | LBS_NOTIFY | WS_VSCROLL, 30, 75, 200, 330, hWnd, reinterpret_cast<HMENU>(IDC_LIST_PROFILES), cs->hInstance, nullptr));

            AddTab1(CreateWindowExW(0, L"BUTTON", L"+ Nuevo", WS_CHILD, 240, 75, 80, 26, hWnd, reinterpret_cast<HMENU>(IDC_BTN_PROF_ADD), cs->hInstance, nullptr));
            AddTab1(CreateWindowExW(0, L"BUTTON", L"Duplicar", WS_CHILD, 240, 107, 80, 26, hWnd, reinterpret_cast<HMENU>(IDC_BTN_PROF_DUP), cs->hInstance, nullptr));
            AddTab1(CreateWindowExW(0, L"BUTTON", L"Eliminar", WS_CHILD, 240, 139, 80, 26, hWnd, reinterpret_cast<HMENU>(IDC_BTN_PROF_DEL), cs->hInstance, nullptr));
            AddTab1(CreateWindowExW(0, L"BUTTON", L"▲ Subir", WS_CHILD, 240, 180, 80, 26, hWnd, reinterpret_cast<HMENU>(IDC_BTN_PROF_UP), cs->hInstance, nullptr));
            AddTab1(CreateWindowExW(0, L"BUTTON", L"▼ Bajar", WS_CHILD, 240, 212, 80, 26, hWnd, reinterpret_cast<HMENU>(IDC_BTN_PROF_DOWN), cs->hInstance, nullptr));
            // M-06: Importar / Exportar .sdprofile
            AddTab1(CreateWindowExW(0, L"BUTTON", L"Exportar...", WS_CHILD, 240, 253, 80, 26, hWnd, reinterpret_cast<HMENU>(IDC_BTN_PROF_EXPORT), cs->hInstance, nullptr));
            AddTab1(CreateWindowExW(0, L"BUTTON", L"Importar...", WS_CHILD, 240, 285, 80, 26, hWnd, reinterpret_cast<HMENU>(IDC_BTN_PROF_IMPORT), cs->hInstance, nullptr));

            // Panel Detalle Perfil
            AddTab1(CreateWindowExW(0, L"BUTTON", L"Detalle del Perfil Seleccionado", WS_CHILD | BS_GROUPBOX, 340, 65, 350, 340, hWnd, nullptr, cs->hInstance, nullptr));

            AddTab1(CreateWindowExW(0, L"STATIC", L"Nombre del Perfil:", WS_CHILD, 360, 100, 150, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditProfName = AddTab1(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 360, 122, 310, 24, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_PROF_NAME), cs->hInstance, nullptr));

            AddTab1(CreateWindowExW(0, L"STATIC", L"Icono o Emoji (ej: 💻, 🎧, ⚡):", WS_CHILD, 360, 160, 250, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditProfIcon = AddTab1(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 360, 182, 100, 24, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_PROF_ICON), cs->hInstance, nullptr));

            AddTab1(CreateWindowExW(0, L"STATIC", L"Identificador interno (ID):", WS_CHILD, 360, 220, 250, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditProfId = AddTab1(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 360, 242, 310, 24, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_PROF_ID), cs->hInstance, nullptr));

            // M-22: aplicaciones que activan el perfil automáticamente
            AddTab1(CreateWindowExW(0, L"STATIC", L"Apps que activan este perfil (separadas por comas):", WS_CHILD, 360, 280, 310, 20, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditProfApps = AddTab1(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 360, 302, 310, 24, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_PROF_APPS), cs->hInstance, nullptr));

            AddTab1(CreateWindowExW(0, L"STATIC", L"Ej.: Code.exe, obs64.exe. Tip: cada perfil agrupa una rejilla completa de botones que puedes alternar con un clic en la pestaña superior.",
                WS_CHILD, 360, 334, 310, 60, hWnd, nullptr, cs->hInstance, nullptr));

            RefreshProfilesList(*pState);

            // ==========================================
            // PESTAÑA 3: BOTONES
            // ==========================================
            auto AddTab2 = [&](HWND h) { pState->controlsTab2.push_back(h); SetControlFont(h, pState->hFontNormal); return h; };

            AddTab2(CreateWindowExW(0, L"STATIC", L"Botones del Perfil Activo:", WS_CHILD, 25, 45, 200, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hListButtons = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | LBS_NOTIFY | WS_VSCROLL, 25, 65, 210, 380, hWnd, reinterpret_cast<HMENU>(IDC_LIST_BUTTONS), cs->hInstance, nullptr));

            AddTab2(CreateWindowExW(0, L"BUTTON", L"+ Añadir", WS_CHILD, 245, 65, 75, 25, hWnd, reinterpret_cast<HMENU>(IDC_BTN_BTN_ADD), cs->hInstance, nullptr));
            AddTab2(CreateWindowExW(0, L"BUTTON", L"Duplicar", WS_CHILD, 245, 95, 75, 25, hWnd, reinterpret_cast<HMENU>(IDC_BTN_BTN_DUP), cs->hInstance, nullptr));
            AddTab2(CreateWindowExW(0, L"BUTTON", L"Eliminar", WS_CHILD, 245, 125, 75, 25, hWnd, reinterpret_cast<HMENU>(IDC_BTN_BTN_DEL), cs->hInstance, nullptr));
            AddTab2(CreateWindowExW(0, L"BUTTON", L"▲ Subir", WS_CHILD, 245, 165, 75, 25, hWnd, reinterpret_cast<HMENU>(IDC_BTN_BTN_UP), cs->hInstance, nullptr));
            AddTab2(CreateWindowExW(0, L"BUTTON", L"▼ Bajar", WS_CHILD, 245, 195, 75, 25, hWnd, reinterpret_cast<HMENU>(IDC_BTN_BTN_DOWN), cs->hInstance, nullptr));

            // GroupBox Detalle de Botón
            AddTab2(CreateWindowExW(0, L"BUTTON", L"Propiedades del Botón", WS_CHILD | BS_GROUPBOX, 330, 50, 370, 420, hWnd, nullptr, cs->hInstance, nullptr));

            int by = 75;
            AddTab2(CreateWindowExW(0, L"STATIC", L"Etiqueta (Label):", WS_CHILD, 345, by + 3, 110, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditBtnLabel = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 460, by, 225, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_BTN_LABEL), cs->hInstance, nullptr));

            by += 28;
            AddTab2(CreateWindowExW(0, L"STATIC", L"Sub-etiqueta:", WS_CHILD, 345, by + 3, 110, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditBtnSubLabel = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 460, by, 225, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_BTN_SUBLABEL), cs->hInstance, nullptr));

            by += 28;
            AddTab2(CreateWindowExW(0, L"STATIC", L"Icono / Emoji:", WS_CHILD, 345, by + 3, 110, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditBtnIcon = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 460, by, 140, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_BTN_ICON), cs->hInstance, nullptr));
            AddTab2(CreateWindowExW(0, L"BUTTON", L"Examinar...", WS_CHILD, 605, by, 80, 22, hWnd, reinterpret_cast<HMENU>(IDC_BTN_BROWSE_ICON), cs->hInstance, nullptr));

            by += 28;
            AddTab2(CreateWindowExW(0, L"STATIC", L"Insignia (Badge):", WS_CHILD, 345, by + 3, 110, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditBtnBadge = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 460, by, 80, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_BTN_BADGE), cs->hInstance, nullptr));

            by += 28;
            AddTab2(CreateWindowExW(0, L"STATIC", L"Color Acento:", WS_CHILD, 345, by + 3, 110, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hComboBtnAccent = AddTab2(CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL, 460, by, 150, 160, hWnd, reinterpret_cast<HMENU>(IDC_COMBO_BTN_ACCENT), cs->hInstance, nullptr));
            const wchar_t* accentNames[] = { L"(Automático)", L"Azul (Blue)", L"Esmeralda (Emerald)", L"Ámbar (Amber)", L"Rosa (Rose)", L"Cian (Cyan)", L"Púrpura (Purple)", L"Naranja (Orange)" };
            for (const auto* a : accentNames) SendMessageW(pState->hComboBtnAccent, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(a));

            by += 32;
            AddTab2(CreateWindowExW(0, L"STATIC", L"Tipo de Acción:", WS_CHILD, 345, by + 3, 110, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hComboBtnActionType = AddTab2(CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL, 460, by, 225, 120, hWnd, reinterpret_cast<HMENU>(IDC_COMBO_BTN_ACTIONTYPE), cs->hInstance, nullptr));
            SendMessageW(pState->hComboBtnActionType, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Ejecutar Programa (exec)"));
            SendMessageW(pState->hComboBtnActionType, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Script por Lotes (batch)"));
            SendMessageW(pState->hComboBtnActionType, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Abrir URL / Carpeta (open)"));
            SendMessageW(pState->hComboBtnActionType, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Conmutador On/Off (toggle)"));
            SendMessageW(pState->hComboBtnActionType, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Enviar teclas (keys)"));
            SendMessageW(pState->hComboBtnActionType, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Multi-acción / macro (multi)"));
            SendMessageW(pState->hComboBtnActionType, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Control de audio (audio)"));

            by += 30;
            pState->hLabelBtnPath = AddTab2(CreateWindowExW(0, L"STATIC", L"Ruta ejecutable:", WS_CHILD, 345, by, 330, 16, hWnd, nullptr, cs->hInstance, nullptr));
            by += 18;
            pState->hEditBtnPath = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 345, by, 255, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_BTN_PATH), cs->hInstance, nullptr));
            // M-21: desplegable de comandos de audio (mismo lugar que la ruta)
            pState->hComboBtnAudio = AddTab2(CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL, 345, by, 255, 160, hWnd, reinterpret_cast<HMENU>(IDC_COMBO_BTN_AUDIO), cs->hInstance, nullptr));
            {
                const wchar_t* audioNames[] = { L"Silenciar / activar sonido (mute)", L"Silenciar / activar micrófono (micMute)",
                                                L"Subir volumen (volumeUp)", L"Bajar volumen (volumeDown)", L"Fijar volumen (volumeSet)" };
                for (const auto* a : audioNames) SendMessageW(pState->hComboBtnAudio, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(a));
                SendMessageW(pState->hComboBtnAudio, CB_SETCURSEL, 0, 0);
            }
            pState->hBtnBrowsePath = AddTab2(CreateWindowExW(0, L"BUTTON", L"Examinar...", WS_CHILD, 605, by, 80, 22, hWnd, reinterpret_cast<HMENU>(IDC_BTN_BROWSE_PATH), cs->hInstance, nullptr));

            by += 28;
            pState->hLabelBtnArgs = AddTab2(CreateWindowExW(0, L"STATIC", L"Argumentos:", WS_CHILD, 345, by + 3, 110, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditBtnArgs = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 460, by, 225, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_BTN_ARGS), cs->hInstance, nullptr));

            by += 28;
            AddTab2(CreateWindowExW(0, L"STATIC", L"Carpeta Trabajo:", WS_CHILD, 345, by + 3, 110, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditBtnWorkDir = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 460, by, 140, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_BTN_WORKDIR), cs->hInstance, nullptr));
            pState->hBtnBrowseWorkDir = AddTab2(CreateWindowExW(0, L"BUTTON", L"Examinar...", WS_CHILD, 605, by, 80, 22, hWnd, reinterpret_cast<HMENU>(IDC_BTN_BROWSE_WORKDIR), cs->hInstance, nullptr));

            by += 28;
            pState->hCheckBtnHidden = AddTab2(CreateWindowExW(0, L"BUTTON", L"Ocultar ventana al ejecutar", WS_CHILD | BS_AUTOCHECKBOX, 345, by, 205, 20, hWnd, reinterpret_cast<HMENU>(IDC_CHECK_BTN_HIDDEN), cs->hInstance, nullptr));
            // M-23: confirmación antes de ejecutar
            pState->hCheckBtnConfirm = AddTab2(CreateWindowExW(0, L"BUTTON", L"Pedir confirmación", WS_CHILD | BS_AUTOCHECKBOX, 555, by, 135, 20, hWnd, reinterpret_cast<HMENU>(IDC_CHECK_BTN_CONFIRM), cs->hInstance, nullptr));

            // M-03: Atajo de teclado global
            by += 28;
            AddTab2(CreateWindowExW(0, L"STATIC", L"Atajo global:", WS_CHILD, 345, by + 3, 110, 18, hWnd, nullptr, cs->hInstance, nullptr));
            pState->hEditBtnHotkey = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL | ES_READONLY, 460, by, 105, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_BTN_HOTKEY), cs->hInstance, nullptr));
            SetWindowSubclass(pState->hEditBtnHotkey, HotkeyEditSubclassProc, 1, reinterpret_cast<DWORD_PTR>(pState));
            pState->hBtnRecHotkey = AddTab2(CreateWindowExW(0, L"BUTTON", L"Grabar", WS_CHILD, 570, by, 58, 22, hWnd, reinterpret_cast<HMENU>(IDC_BTN_REC_HOTKEY), cs->hInstance, nullptr));
            AddTab2(CreateWindowExW(0, L"BUTTON", L"Quitar", WS_CHILD, 632, by, 53, 22, hWnd, reinterpret_cast<HMENU>(IDC_BTN_CLEAR_HOTKEY), cs->hInstance, nullptr));

            // M-05: Acción OFF y estado inicial (solo conmutadores)
            by += 28;
            pState->hLabelBtnOffPath = AddTab2(CreateWindowExW(0, L"STATIC", L"Acción OFF:", WS_CHILD, 345, by + 3, 110, 18, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_BTN_OFFPATH), cs->hInstance, nullptr));
            pState->hEditBtnOffPath = AddTab2(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 460, by, 140, 22, hWnd, reinterpret_cast<HMENU>(IDC_EDIT_BTN_OFFPATH), cs->hInstance, nullptr));
            pState->hBtnBrowseOffPath = AddTab2(CreateWindowExW(0, L"BUTTON", L"Examinar...", WS_CHILD, 605, by, 80, 22, hWnd, reinterpret_cast<HMENU>(IDC_BTN_BROWSE_OFFPATH), cs->hInstance, nullptr));

            by += 28;
            pState->hCheckBtnDefaultOn = AddTab2(CreateWindowExW(0, L"BUTTON", L"Estado inicial: encendido (ON)", WS_CHILD | BS_AUTOCHECKBOX, 345, by, 300, 20, hWnd, reinterpret_cast<HMENU>(IDC_CHECK_BTN_DEFAULTON), cs->hInstance, nullptr));

            RefreshButtonsList(*pState);

            // ==========================================
            // BARRA INFERIOR
            // ==========================================
            pState->hLabelStatus = CreateWindowExW(0, L"STATIC", L"✓ Listo para editar", WS_CHILD | WS_VISIBLE, 20, 510, 380, 25, hWnd, reinterpret_cast<HMENU>(IDC_LABEL_STATUS), cs->hInstance, nullptr);
            SetControlFont(pState->hLabelStatus, pState->hFontStatus);

            HWND hBtnSave = CreateWindowExW(0, L"BUTTON", L"Guardar Cambios", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 480, 505, 120, 30, hWnd, reinterpret_cast<HMENU>(IDC_BTN_SAVE), cs->hInstance, nullptr);
            SetControlFont(hBtnSave, pState->hFontBold);

            HWND hBtnCancel = CreateWindowExW(0, L"BUTTON", L"Cancelar", WS_CHILD | WS_VISIBLE, 610, 505, 90, 30, hWnd, reinterpret_cast<HMENU>(IDC_BTN_CANCEL), cs->hInstance, nullptr);
            SetControlFont(hBtnCancel, pState->hFontNormal);

            // Mostrar la pestaña inicial (M-19: puede abrirse directamente en Botones)
            SendMessageW(pState->hTab, TCM_SETCURSEL, pState->initialTab, 0);
            SwitchTab(*pState, pState->initialTab);
            UpdateActionTypeFields(*pState, static_cast<int>(SendMessageW(pState->hComboBtnActionType, CB_GETCURSEL, 0, 0)));
            if (pState->initialTab == 2) {
                SetFocus(pState->hEditBtnLabel);
                SendMessageW(pState->hEditBtnLabel, EM_SETSEL, 0, -1);
            }
            return 0;
        }

        case WM_NOTIFY: {
            NMHDR* pnm = reinterpret_cast<NMHDR*>(lParam);
            if (pnm->idFrom == IDC_TAB_MAIN && pnm->code == TCN_SELCHANGE) {
                // Guardar datos de la pestaña anterior antes de cambiar
                if (pState->currentTab == 1) {
                    if (pState->selectedProfile >= 0 && pState->selectedProfile < static_cast<int>(pState->editConfig.profiles.size())) {
                        auto& p = pState->editConfig.profiles[pState->selectedProfile];
                        p.name = GetWindowTextString(pState->hEditProfName);
                        p.icon = GetWindowTextString(pState->hEditProfIcon);
                        std::wstring idW = GetWindowTextString(pState->hEditProfId);
                        if (!idW.empty()) p.id = utils::WideToUtf8(idW);
                    p.autoSwitch = ParseAppList(GetWindowTextString(pState->hEditProfApps)); // M-22
                    }
                } else if (pState->currentTab == 2) {
                    SaveCurrentButtonDetail(*pState);
                }

                int newTab = static_cast<int>(SendMessageW(pState->hTab, TCM_GETCURSEL, 0, 0));
                SwitchTab(*pState, newTab);

                if (newTab == 1) {
                    RefreshProfilesList(*pState);
                } else if (newTab == 2) {
                    RefreshButtonsList(*pState);
                }
            }
            return 0;
        }

        case WM_HSCROLL: {
            UpdateSliderLabels(*pState);
            return 0;
        }

        case WM_COMMAND: {
            WORD cId = LOWORD(wParam);
            WORD code = HIWORD(wParam);

            // =========================
            // TAB 1: PERFILES COMANDOS
            // =========================
            if (cId == IDC_LIST_PROFILES && code == LBN_SELCHANGE) {
                // Guardar anterior
                if (pState->selectedProfile >= 0 && pState->selectedProfile < static_cast<int>(pState->editConfig.profiles.size())) {
                    auto& p = pState->editConfig.profiles[pState->selectedProfile];
                    p.name = GetWindowTextString(pState->hEditProfName);
                    p.icon = GetWindowTextString(pState->hEditProfIcon);
                    std::wstring idW = GetWindowTextString(pState->hEditProfId);
                    if (!idW.empty()) p.id = utils::WideToUtf8(idW);
                    p.autoSwitch = ParseAppList(GetWindowTextString(pState->hEditProfApps)); // M-22
                }

                int sel = static_cast<int>(SendMessageW(pState->hListProfiles, LB_GETCURSEL, 0, 0));
                pState->selectedProfile = sel;
                if (sel >= 0 && sel < static_cast<int>(pState->editConfig.profiles.size())) {
                    const auto& p = pState->editConfig.profiles[sel];
                    SetWindowTextW(pState->hEditProfName, p.name.c_str());
                    SetWindowTextW(pState->hEditProfIcon, p.icon.c_str());
                    SetWindowTextW(pState->hEditProfId, utils::Utf8ToWide(p.id).c_str());
                    SetWindowTextW(pState->hEditProfApps, JoinAppList(p.autoSwitch).c_str()); // M-22
                }
            } else if (cId == IDC_EDIT_PROF_NAME && code == EN_CHANGE) {
                if (pState->selectedProfile >= 0 && pState->selectedProfile < static_cast<int>(pState->editConfig.profiles.size())) {
                    pState->editConfig.profiles[pState->selectedProfile].name = GetWindowTextString(pState->hEditProfName);
                }
            } else if (cId == IDC_BTN_PROF_ADD) {
                Profile newProf;
                newProf.id = "perfil_" + std::to_string(pState->editConfig.profiles.size() + 1);
                newProf.name = L"Nuevo Perfil";
                newProf.icon = L"📁";
                pState->editConfig.profiles.push_back(std::move(newProf));
                pState->selectedProfile = static_cast<int>(pState->editConfig.profiles.size()) - 1;
                RefreshProfilesList(*pState);
            } else if (cId == IDC_BTN_PROF_DUP) {
                if (pState->selectedProfile >= 0 && pState->selectedProfile < static_cast<int>(pState->editConfig.profiles.size())) {
                    Profile dup = pState->editConfig.profiles[pState->selectedProfile];
                    dup.id = dup.id + "_copia";
                    dup.name = dup.name + L" (Copia)";
                    pState->editConfig.profiles.insert(pState->editConfig.profiles.begin() + pState->selectedProfile + 1, std::move(dup));
                    pState->selectedProfile++;
                    RefreshProfilesList(*pState);
                }
            } else if (cId == IDC_BTN_PROF_DEL) {
                if (pState->editConfig.profiles.size() > 1 && pState->selectedProfile >= 0) {
                    pState->editConfig.profiles.erase(pState->editConfig.profiles.begin() + pState->selectedProfile);
                    if (pState->selectedProfile >= static_cast<int>(pState->editConfig.profiles.size())) {
                        pState->selectedProfile = static_cast<int>(pState->editConfig.profiles.size()) - 1;
                    }
                    RefreshProfilesList(*pState);
                } else {
                    MessageBoxW(hWnd, L"Debe existir al menos un perfil en la aplicación.", L"Aviso", MB_ICONWARNING | MB_OK);
                }
            } else if (cId == IDC_BTN_PROF_EXPORT) {
                // M-06: exportar el perfil seleccionado (con los cambios aún no guardados)
                if (pState->selectedProfile >= 0 && pState->selectedProfile < static_cast<int>(pState->editConfig.profiles.size())) {
                    auto& p = pState->editConfig.profiles[pState->selectedProfile];
                    p.name = GetWindowTextString(pState->hEditProfName);
                    p.icon = GetWindowTextString(pState->hEditProfIcon);
                    std::wstring idW = GetWindowTextString(pState->hEditProfId);
                    if (!idW.empty()) p.id = utils::WideToUtf8(idW);
                    p.autoSwitch = ParseAppList(GetWindowTextString(pState->hEditProfApps)); // M-22

                    std::wstring dest = ProfileIO::PromptExportPath(hWnd, p.name);
                    if (!dest.empty()) {
                        std::wstring err;
                        if (ProfileIO::ExportProfile(p, pState->baseDir, dest, err)) {
                            SetWindowTextW(pState->hLabelStatus, (L"✓ Perfil exportado: " + p.name).c_str());
                        } else {
                            MessageBoxW(hWnd, err.c_str(), L"Exportar perfil", MB_ICONERROR | MB_OK);
                        }
                    }
                }
            } else if (cId == IDC_BTN_PROF_IMPORT) {
                // M-06: importar un .sdprofile como nuevo perfil de la copia de trabajo
                std::wstring src = ProfileIO::PromptImportPath(hWnd);
                if (!src.empty()) {
                    Profile imported;
                    std::wstring err;
                    if (ProfileIO::ImportProfile(hWnd, src, pState->baseDir, pState->editConfig.profiles, imported, err)) {
                        std::wstring name = imported.name;
                        pState->editConfig.profiles.push_back(std::move(imported));
                        pState->selectedProfile = static_cast<int>(pState->editConfig.profiles.size()) - 1;
                        pState->selectedButton = -1;
                        RefreshProfilesList(*pState);
                        SetWindowTextW(pState->hLabelStatus, (L"✓ Perfil importado: " + name + L" (pulsa Guardar para conservarlo)").c_str());
                    } else if (!err.empty()) {
                        MessageBoxW(hWnd, err.c_str(), L"Importar perfil", MB_ICONERROR | MB_OK);
                    }
                }
            } else if (cId == IDC_BTN_PROF_UP) {
                if (pState->selectedProfile > 0) {
                    std::swap(pState->editConfig.profiles[pState->selectedProfile], pState->editConfig.profiles[pState->selectedProfile - 1]);
                    pState->selectedProfile--;
                    RefreshProfilesList(*pState);
                }
            } else if (cId == IDC_BTN_PROF_DOWN) {
                if (pState->selectedProfile >= 0 && pState->selectedProfile < static_cast<int>(pState->editConfig.profiles.size()) - 1) {
                    std::swap(pState->editConfig.profiles[pState->selectedProfile], pState->editConfig.profiles[pState->selectedProfile + 1]);
                    pState->selectedProfile++;
                    RefreshProfilesList(*pState);
                }
            }

            // =========================
            // TAB 2: BOTONES COMANDOS
            // =========================
            else if (cId == IDC_LIST_BUTTONS && code == LBN_SELCHANGE) {
                SaveCurrentButtonDetail(*pState);
                pState->selectedButton = static_cast<int>(SendMessageW(pState->hListButtons, LB_GETCURSEL, 0, 0));
                RefreshButtonsList(*pState);
            } else if (cId == IDC_COMBO_BTN_ACTIONTYPE && code == CBN_SELCHANGE) {
                int sel = static_cast<int>(SendMessageW(pState->hComboBtnActionType, CB_GETCURSEL, 0, 0));
                UpdateActionTypeFields(*pState, sel);
                // M-11: valor sugerido de "ocultar ventana" según el tipo elegido (programa visible, script oculto)
                if (sel == 0 || sel == 1) {
                    SendMessageW(pState->hCheckBtnHidden, BM_SETCHECK, sel == 1 ? BST_CHECKED : BST_UNCHECKED, 0);
                }
            } else if (cId == IDC_BTN_BTN_ADD) {
                if (pState->selectedProfile >= 0 && pState->selectedProfile < static_cast<int>(pState->editConfig.profiles.size())) {
                    SaveCurrentButtonDetail(*pState);
                    ButtonItem btn = MakeNewButton();
                    auto& prof = pState->editConfig.profiles[pState->selectedProfile];
                    prof.buttons.push_back(std::move(btn));
                    pState->selectedButton = static_cast<int>(prof.buttons.size()) - 1;
                    RefreshButtonsList(*pState);
                }
            } else if (cId == IDC_BTN_BTN_DUP) {
                if (pState->selectedProfile >= 0 && pState->selectedProfile < static_cast<int>(pState->editConfig.profiles.size())) {
                    SaveCurrentButtonDetail(*pState);
                    auto& prof = pState->editConfig.profiles[pState->selectedProfile];
                    if (pState->selectedButton >= 0 && pState->selectedButton < static_cast<int>(prof.buttons.size())) {
                        ButtonItem dup = prof.buttons[pState->selectedButton];
                        dup.id = dup.id + "_copy";
                        dup.label = dup.label + L" (Copia)";
                        prof.buttons.insert(prof.buttons.begin() + pState->selectedButton + 1, std::move(dup));
                        pState->selectedButton++;
                        RefreshButtonsList(*pState);
                    }
                }
            } else if (cId == IDC_BTN_BTN_DEL) {
                if (pState->selectedProfile >= 0 && pState->selectedProfile < static_cast<int>(pState->editConfig.profiles.size())) {
                    auto& prof = pState->editConfig.profiles[pState->selectedProfile];
                    if (pState->selectedButton >= 0 && pState->selectedButton < static_cast<int>(prof.buttons.size())) {
                        prof.buttons.erase(prof.buttons.begin() + pState->selectedButton);
                        if (pState->selectedButton >= static_cast<int>(prof.buttons.size())) {
                            pState->selectedButton = static_cast<int>(prof.buttons.size()) - 1;
                        }
                        RefreshButtonsList(*pState);
                    }
                }
            } else if (cId == IDC_BTN_BTN_UP) {
                if (pState->selectedProfile >= 0 && pState->selectedButton > 0) {
                    SaveCurrentButtonDetail(*pState);
                    auto& prof = pState->editConfig.profiles[pState->selectedProfile];
                    std::swap(prof.buttons[pState->selectedButton], prof.buttons[pState->selectedButton - 1]);
                    pState->selectedButton--;
                    RefreshButtonsList(*pState);
                }
            } else if (cId == IDC_BTN_BTN_DOWN) {
                if (pState->selectedProfile >= 0) {
                    auto& prof = pState->editConfig.profiles[pState->selectedProfile];
                    if (pState->selectedButton >= 0 && pState->selectedButton < static_cast<int>(prof.buttons.size()) - 1) {
                        SaveCurrentButtonDetail(*pState);
                        std::swap(prof.buttons[pState->selectedButton], prof.buttons[pState->selectedButton + 1]);
                        pState->selectedButton++;
                        RefreshButtonsList(*pState);
                    }
                }
            } else if (cId == IDC_BTN_BROWSE_ICON) {
                std::wstring file = BrowseForFile(hWnd, L"Archivos de Icono (*.png;*.ico;*.exe)\0*.png;*.ico;*.exe\0Todos los archivos (*.*)\0*.*\0", L"Seleccionar Icono o Ejecutable");
                if (!file.empty()) {
                    SetWindowTextW(pState->hEditBtnIcon, file.c_str());
                }
            } else if (cId == IDC_BTN_BROWSE_PATH) {
                int sel = static_cast<int>(SendMessageW(pState->hComboBtnActionType, CB_GETCURSEL, 0, 0));
                if (sel == 2) {
                    // Open (carpeta o archivo)
                    std::wstring folder = BrowseForFolder(hWnd, L"Seleccionar Carpeta para Abrir");
                    if (!folder.empty()) {
                        SetWindowTextW(pState->hEditBtnPath, folder.c_str());
                    }
                } else {
                    // Exec o batch
                    std::wstring file = BrowseForFile(hWnd, L"Ejecutables o Scripts (*.exe;*.bat;*.cmd)\0*.exe;*.bat;*.cmd\0Todos los archivos (*.*)\0*.*\0", L"Seleccionar Programa o Script");
                    if (!file.empty()) {
                        SetWindowTextW(pState->hEditBtnPath, file.c_str());
                    }
                }
            } else if (cId == IDC_BTN_BROWSE_OFFPATH) {
                std::wstring file = BrowseForFile(hWnd, L"Ejecutables o Scripts (*.exe;*.bat;*.cmd)\0*.exe;*.bat;*.cmd\0Todos los archivos (*.*)\0*.*\0", L"Seleccionar Acción OFF");
                if (!file.empty()) {
                    SetWindowTextW(pState->hEditBtnOffPath, file.c_str());
                }
            } else if (cId == IDC_BTN_REC_HOTKEY) {
                StartHotkeyRecording(*pState, pState->hEditBtnHotkey, pState->hBtnRecHotkey);
            } else if (cId == IDC_BTN_CLEAR_HOTKEY) {
                if (pState->recEdit == pState->hEditBtnHotkey) StopHotkeyRecording(*pState, false);
                SetWindowTextW(pState->hEditBtnHotkey, L"");
            } else if (cId == IDC_BTN_REC_PANEL_HOTKEY) { // M-17
                StartHotkeyRecording(*pState, pState->hEditPanelHotkey, pState->hBtnRecPanelHotkey);
            } else if (cId == IDC_BTN_CLEAR_PANEL_HOTKEY) {
                if (pState->recEdit == pState->hEditPanelHotkey) StopHotkeyRecording(*pState, false);
                SetWindowTextW(pState->hEditPanelHotkey, L"");
            } else if (cId == IDC_BTN_BROWSE_WORKDIR) {
                std::wstring folder = BrowseForFolder(hWnd, L"Seleccionar Carpeta de Trabajo");
                if (!folder.empty()) {
                    SetWindowTextW(pState->hEditBtnWorkDir, folder.c_str());
                }
            }

            // =========================
            // BOTONES DE ACCIÓN GENERAL
            // =========================
            else if (cId == IDC_BTN_CANCEL) {
                DestroyWindow(hWnd);
            } else if (cId == IDC_BTN_SAVE) {
                ReadAllData(*pState);
                if (ConfigWriter::WriteToFile(pState->configFilePath, pState->editConfig)) {
                    pState->saved = true;
                    DestroyWindow(hWnd);
                } else {
                    MessageBoxW(hWnd, L"Error al escribir en el archivo config.json.", L"Error de Guardado", MB_ICONERROR | MB_OK);
                }
            }
            return 0;
        }

        case WM_CLOSE:
            DestroyWindow(hWnd);
            return 0;

        case WM_DESTROY: {
            if (pState->hFontNormal) DeleteObject(pState->hFontNormal);
            if (pState->hFontBold) DeleteObject(pState->hFontBold);
            if (pState->hFontStatus) DeleteObject(pState->hFontStatus);
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProcW(hWnd, uMsg, wParam, lParam);
}

} // namespace

bool ConfigDialog::Show(HWND parentHwnd, const std::wstring& configFilePath,
                        const std::wstring& baseDir, AppConfig& outConfig,
                        const ConfigDialogOptions& options) {
    INITCOMMONCONTROLSEX icex{};
    icex.dwSize = sizeof(icex);
    icex.dwICC = ICC_TAB_CLASSES | ICC_BAR_CLASSES;
    InitCommonControlsEx(&icex);

    DialogState state;
    state.hParent = parentHwnd;
    state.configFilePath = configFilePath;
    state.baseDir = baseDir;
    state.editConfig = outConfig; // Clonar configuración
    state.selectedProfile = outConfig.activeProfileIndex;

    // M-19: preselección de pestaña / perfil / botón
    state.initialTab = std::clamp(options.initialTab, 0, 2);
    if (options.profileIndex >= 0 && options.profileIndex < static_cast<int>(state.editConfig.profiles.size())) {
        state.selectedProfile = options.profileIndex;
    }
    if (state.selectedProfile >= 0 && state.selectedProfile < static_cast<int>(state.editConfig.profiles.size())) {
        auto& prof = state.editConfig.profiles[state.selectedProfile];
        if (options.addNewButton) {
            prof.buttons.push_back(MakeNewButton());
            state.selectedButton = static_cast<int>(prof.buttons.size()) - 1;
        } else if (options.buttonIndex >= 0 && options.buttonIndex < static_cast<int>(prof.buttons.size())) {
            state.selectedButton = options.buttonIndex;
        }
    }

    const wchar_t* className = L"StreamDeckConfigEditorClass";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = DialogWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = className;
    RegisterClassExW(&wc);

    // Calcular posición centrada respecto al padre o a la pantalla
    int winW = 736;
    int winH = 590;
    int posX = 100, posY = 100;
    RECT rcParent{};
    if (parentHwnd && GetWindowRect(parentHwnd, &rcParent)) {
        posX = rcParent.left + (rcParent.right - rcParent.left - winW) / 2;
        posY = rcParent.top + (rcParent.bottom - rcParent.top - winH) / 2;
    } else {
        posX = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
        posY = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;
    }

    // Deshabilitar la ventana padre (comportamiento modal)
    if (parentHwnd) {
        EnableWindow(parentHwnd, FALSE);
    }

    HWND hWnd = CreateWindowExW(
        WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT,
        className,
        L"Configuración de Stream Deck Virtual — Editor Visual",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        posX, posY, winW, winH,
        parentHwnd,
        nullptr,
        GetModuleHandleW(nullptr),
        &state
    );

    if (!hWnd) {
        if (parentHwnd) EnableWindow(parentHwnd, TRUE);
        return false;
    }

    // Modal message loop
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hWnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    // Rehabilitar ventana padre
    if (parentHwnd) {
        EnableWindow(parentHwnd, TRUE);
        SetForegroundWindow(parentHwnd);
    }

    UnregisterClassW(className, GetModuleHandleW(nullptr));

    if (state.saved) {
        outConfig = std::move(state.editConfig);
        return true;
    }

    return false;
}

} // namespace sd
