// M-25: Tests unitarios del núcleo de Stream Deck Virtual (sin dependencias externas).
// Ejecutar: ctest --test-dir build --output-on-failure   (o directamente StreamDeckTests.exe)

#include "core/ButtonFactory.h"
#include "core/ConfigLoader.h"
#include "core/ConfigWriter.h"
#include "core/HotkeyManager.h"
#include "core/Logger.h"
#include "exec/AudioController.h"
#include "exec/KeySender.h"
#include "utils/StringUtils.h"

#include <windows.h>
#include <cstdio>
#include <fstream>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace {

int g_checks = 0;
int g_failures = 0;
const char* g_currentTest = "";

void Check(bool condition, const char* expr, const char* file, int line) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::printf("  FALLO [%s] %s:%d: %s\n", g_currentTest, file, line, expr);
    }
}

#define CHECK(expr) Check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)
#define CHECK_EQ(a, b) Check((a) == (b), #a " == " #b, __FILE__, __LINE__)

struct TestCase {
    const char* name;
    std::function<void()> fn;
};

std::vector<TestCase>& Registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Register {
    Register(const char* name, std::function<void()> fn) { Registry().push_back({ name, std::move(fn) }); }
};

#define TEST(name) \
    static void name(); \
    static Register reg_##name(#name, name); \
    static void name()

// Escribe `json` en un archivo temporal y lo carga con ConfigLoader
bool LoadJson(const std::string& json, sd::AppConfig& cfg, std::wstring& err, const wchar_t* file = L"test_config.json") {
    std::ofstream(file, std::ios::binary | std::ios::trunc) << json;
    return sd::ConfigLoader::LoadFromFile(file, L".", cfg, err);
}

const char* kNotepad = "C:\\\\Windows\\\\System32\\\\notepad.exe";

} // namespace

// ==========================================================
// M-03: HotkeyManager
// ==========================================================
TEST(Hotkey_ParseValidas) {
    UINT mods = 0, vk = 0;
    CHECK(sd::HotkeyManager::ParseHotkey(L"Ctrl+Alt+T", mods, vk));
    CHECK_EQ(mods, static_cast<UINT>(MOD_CONTROL | MOD_ALT));
    CHECK_EQ(vk, static_cast<UINT>('T'));

    CHECK(sd::HotkeyManager::ParseHotkey(L"ctrl + shift + f5", mods, vk));
    CHECK_EQ(mods, static_cast<UINT>(MOD_CONTROL | MOD_SHIFT));
    CHECK_EQ(vk, static_cast<UINT>(VK_F5));

    CHECK(sd::HotkeyManager::ParseHotkey(L"Win+Num5", mods, vk));
    CHECK_EQ(vk, static_cast<UINT>(VK_NUMPAD5));

    CHECK(sd::HotkeyManager::ParseHotkey(L"Alt+MediaPlayPause", mods, vk));
    CHECK_EQ(vk, static_cast<UINT>(VK_MEDIA_PLAY_PAUSE));

    CHECK(sd::HotkeyManager::ParseHotkey(L"F13", mods, vk)); // sin modificadores también es válido
    CHECK_EQ(mods, 0u);
}

TEST(Hotkey_ParseInvalidas) {
    UINT mods = 0, vk = 0;
    CHECK(!sd::HotkeyManager::ParseHotkey(L"", mods, vk));
    CHECK(!sd::HotkeyManager::ParseHotkey(L"Ctrl+", mods, vk));
    CHECK(!sd::HotkeyManager::ParseHotkey(L"Ctrl+Alt", mods, vk));
    CHECK(!sd::HotkeyManager::ParseHotkey(L"Ctrl+Nada", mods, vk));
    CHECK(!sd::HotkeyManager::ParseHotkey(L"Ctrl+A+B", mods, vk));
}

TEST(Hotkey_NormalizeYFormat) {
    CHECK(sd::HotkeyManager::Normalize(L"alt + ctrl + t") == L"Ctrl+Alt+T");
    CHECK(sd::HotkeyManager::Normalize(L"shift+pgdn") == L"Shift+PgDn");
    CHECK(sd::HotkeyManager::Normalize(L"basura") == L"");
    CHECK(sd::HotkeyManager::FormatHotkey(MOD_CONTROL | MOD_WIN, VK_F12) == L"Ctrl+Win+F12");
}

// ==========================================================
// M-15: KeySender
// ==========================================================
TEST(Keys_ParseSecuencias) {
    std::vector<sd::KeySender::KeyCombo> combos;
    std::wstring bad;
    CHECK(sd::KeySender::ParseKeySequence(L"Ctrl+Shift+M", combos, &bad));
    CHECK_EQ(combos.size(), 1u);

    CHECK(sd::KeySender::ParseKeySequence(L"Ctrl+C, Alt+Tab , Ctrl+V", combos, &bad));
    CHECK_EQ(combos.size(), 3u);
    CHECK_EQ(combos[1].vk, static_cast<UINT>(VK_TAB));
    CHECK_EQ(combos[1].modifiers, static_cast<UINT>(MOD_ALT));

    CHECK(!sd::KeySender::ParseKeySequence(L"Ctrl+C, Ctrl+Nada", combos, &bad));
    CHECK(bad == L"Ctrl+Nada");
    CHECK(combos.empty());

    CHECK(!sd::KeySender::ParseKeySequence(L"Hola mundo", combos, &bad));
    CHECK(!sd::KeySender::ParseKeySequence(L"", combos, &bad));
}

// ==========================================================
// M-10: utilidades de rutas y cadenas
// ==========================================================
TEST(Utils_ExpandEnvVars) {
    wchar_t profile[MAX_PATH] = {};
    GetEnvironmentVariableW(L"USERPROFILE", profile, MAX_PATH);
    CHECK(sd::utils::ExpandEnvVars(L"%USERPROFILE%\\x") == std::wstring(profile) + L"\\x");
    CHECK(sd::utils::ExpandEnvVars(L"%NO_EXISTE_SD%\\a") == L"%NO_EXISTE_SD%\\a");
    CHECK(sd::utils::ExpandEnvVars(L"sin variables") == L"sin variables");
}

TEST(Utils_ResolvePath) {
    CHECK(sd::utils::ResolvePath(L"C:\\base", L"scripts\\a.bat") == L"C:\\base\\scripts\\a.bat");
    CHECK(sd::utils::ResolvePath(L"C:\\base", L"D:\\x\\y.exe") == L"D:\\x\\y.exe");
    CHECK(sd::utils::ResolvePath(L"C:\\base", L"\\\\srv\\share\\a.exe") == L"\\\\srv\\share\\a.exe");
    CHECK(sd::utils::ResolvePath(L"C:\\base", L"https://a.com/b%20c") == L"https://a.com/b%20c");
    CHECK(sd::utils::ResolvePath(L"C:\\base", L"ms-settings:display") == L"ms-settings:display");
    CHECK(sd::utils::ResolvePath(L"C:\\base", L"") == L"");
}

TEST(Utils_Utf8) {
    std::wstring w = L"Ñandú €💻";
    CHECK(sd::utils::Utf8ToWide(sd::utils::WideToUtf8(w)) == w);
    CHECK(sd::utils::IsUrlOrUri(L"https://github.com"));
    CHECK(sd::utils::IsUrlOrUri(L"ms-settings:"));
    CHECK(!sd::utils::IsUrlOrUri(L"C:\\Windows"));
}

// ==========================================================
// ConfigLoader: valores por defecto, límites y validación
// ==========================================================
TEST(Config_LimitesDeVentana) {
    sd::AppConfig cfg;
    std::wstring err;
    CHECK(LoadJson(R"({"window":{"columns":99,"rows":0,"buttonSize":5,"iconScale":250,"opacity":7,"uiScale":9},"profiles":[]})", cfg, err));
    CHECK_EQ(cfg.window.columns, 16);
    CHECK_EQ(cfg.window.rows, 1);
    CHECK_EQ(cfg.window.buttonSize, 48);
    CHECK_EQ(cfg.window.iconScale, 100);
    CHECK(cfg.window.opacity == 1.0);
    CHECK(cfg.window.uiScale == 2.0);
    CHECK_EQ(cfg.profiles.size(), 1u); // siempre al menos un perfil

    CHECK(LoadJson(R"({"window":{"buttonSize":128,"iconScale":5,"theme":"pearl"},"profiles":[]})", cfg, err));
    CHECK_EQ(cfg.window.buttonSize, 128);
    CHECK_EQ(cfg.window.iconScale, 25);
    CHECK(cfg.window.theme == "pearl");
    CHECK_EQ(sd::kThemeCount, 10);
}

TEST(Config_HiddenPorTipo) { // M-11
    sd::AppConfig cfg;
    std::wstring err;
    std::string json = std::string(R"({"profiles":[{"id":"p","name":"P","buttons":[
        {"id":"a","action":{"type":"exec","path":")") + kNotepad + R"("}},
        {"id":"b","action":{"type":"batch","path":")" + kNotepad + R"("}},
        {"id":"c","action":{"type":"exec","path":")" + kNotepad + R"(","hidden":true}}]}]})";
    CHECK(LoadJson(json, cfg, err));
    const auto& b = cfg.profiles[0].buttons;
    CHECK(!b[0].action.hidden);
    CHECK(b[1].action.hidden);
    CHECK(b[2].action.hidden);
}

TEST(Config_Validacion) {
    sd::AppConfig cfg;
    std::wstring err;
    std::string json = std::string(R"({"profiles":[{"id":"p","name":"P","buttons":[
        {"id":"ok","action":{"type":"exec","path":")") + kNotepad + R"("}},
        {"id":"noexiste","action":{"type":"exec","path":"C:\\no\\existe.exe"}},
        {"id":"keysmal","action":{"type":"keys","keys":"Ctrl+Nada"}},
        {"id":"keystexto","action":{"type":"keys","text":"Hola"}},
        {"id":"audiomal","action":{"type":"audio","command":"subir"}},
        {"id":"multivacia","action":{"type":"multi","steps":[]}},
        {"id":"multimal","action":{"type":"multi","steps":[{"type":"open","target":"https://a.com"},{"type":"toggle"}]}},
        {"id":"tipo","action":{"type":"desconocido"}}]}]})";
    CHECK(LoadJson(json, cfg, err));
    const auto& b = cfg.profiles[0].buttons;
    CHECK(b[0].isValid);
    CHECK(!b[1].isValid);
    CHECK(!b[2].isValid);
    CHECK(b[3].isValid);
    CHECK(!b[4].isValid);
    CHECK(!b[5].isValid);
    CHECK(!b[6].isValid);
    CHECK(b[6].validationError.rfind(L"Paso 2:", 0) == 0);
    CHECK(!b[7].isValid);
}

TEST(Config_ErrorDeSintaxis) {
    sd::AppConfig cfg;
    std::wstring err;
    CHECK(!LoadJson(R"({"window": {"columns": 4, )", cfg, err));
    CHECK(err.find(L"sintaxis") != std::wstring::npos);
}

TEST(Config_Retrocompatibilidad) {
    sd::AppConfig cfg;
    std::wstring err;
    CHECK(LoadJson(R"({"buttons":[{"id":"x","label":"X","action":{"type":"open","target":"https://a.com"}}]})", cfg, err));
    CHECK_EQ(cfg.profiles.size(), 1u);
    CHECK(cfg.profiles[0].name == L"General");
    CHECK_EQ(cfg.profiles[0].buttons.size(), 1u);
}

// ==========================================================
// Ida y vuelta Loader -> Writer -> Loader con todas las funciones
// ==========================================================
TEST(Config_IdaYVuelta) {
    std::string json = std::string(R"({
      "window": {"columns": 3, "rows": 2, "buttonSize": 112, "iconScale": 100, "theme": "cyber", "minimizeToTray": true, "autoStart": false,
                 "uiScale": 1.25, "toggleHotkey": "Ctrl+Alt+S", "autoSwitchProfiles": false},
      "executingFeedbackMs": 600,
      "profiles": [
        {"id": "dev", "name": "Dev 💻", "icon": "💻", "autoSwitch": ["Code.exe", "WindowsTerminal.exe"], "buttons": [
          {"id": "e", "label": "Exec", "hotkey": "Ctrl+Alt+E", "confirm": true,
           "action": {"type": "exec", "path": ")") + kNotepad + R"(", "args": "/a", "workDir": "%TEMP%", "hidden": false}},
          {"id": "t", "label": "Toggle", "action": {"type": "toggle", "defaultState": "on",
             "onAction": {"type": "keys", "keys": "Ctrl+Shift+M"},
             "offAction": {"type": "open", "target": "ms-settings:"}}},
          {"id": "k", "label": "Keys", "action": {"type": "keys", "keys": "Win+Shift+S", "text": "hola\nmundo"}},
          {"id": "m", "label": "Macro", "action": {"type": "multi", "stopOnError": false, "steps": [
             {"type": "open", "target": "https://github.com"},
             {"type": "keys", "keys": "Win+Up", "delayMs": 1500},
             {"type": "audio", "command": "volumeSet", "level": 40}]}},
          {"id": "a1", "label": "Mute", "action": {"type": "audio", "command": "mute"}},
          {"id": "a2", "label": "Vol+", "action": {"type": "audio", "command": "volumeUp", "step": 10}}
        ]},
        {"id": "otro", "name": "Otro", "icon": "⚡", "buttons": []}
      ]})";

    sd::AppConfig first;
    std::wstring err;
    CHECK(LoadJson(json, first, err));
    std::string written1 = sd::ConfigWriter::ToJsonString(first);

    sd::AppConfig second;
    CHECK(LoadJson(written1, second, err, L"test_config2.json"));
    std::string written2 = sd::ConfigWriter::ToJsonString(second);
    CHECK(written1 == written2);

    // Comprobaciones puntuales tras la ida y vuelta
    CHECK_EQ(second.window.buttonSize, 112);
    CHECK_EQ(second.window.iconScale, 100);
    CHECK(second.window.theme == "cyber");
    CHECK(second.window.minimizeToTray);
    CHECK(second.window.uiScale == 1.25);
    CHECK(second.window.toggleHotkey == L"Ctrl+Alt+S");
    CHECK(!second.window.autoSwitchProfiles);
    CHECK_EQ(second.executingFeedbackMs, 600);
    const auto& p = second.profiles[0];
    CHECK(p.name == L"Dev 💻");
    CHECK_EQ(p.autoSwitch.size(), 2u);
    CHECK(p.buttons[0].confirm);
    CHECK(p.buttons[0].hotkey == L"Ctrl+Alt+E");
    CHECK(p.buttons[0].action.workDir == L"%TEMP%"); // se guarda sin expandir
    CHECK(p.buttons[1].action.type == sd::ActionType::Toggle);
    CHECK(p.buttons[1].toggleAction.defaultOn);
    CHECK(p.buttons[1].toggleAction.onAction.type == sd::ActionType::Keys);
    CHECK(p.buttons[2].action.text == L"hola\nmundo");
    CHECK(p.buttons[3].action.type == sd::ActionType::Multi);
    CHECK_EQ(p.buttons[3].steps.size(), 3u);
    CHECK_EQ(p.buttons[3].steps[1].delayMs, 1500);
    CHECK(!p.buttons[3].stopOnError);
    CHECK_EQ(p.buttons[3].steps[2].action.audioLevel, 40);
    CHECK_EQ(p.buttons[5].action.audioStep, 10);
    for (const auto& btn : p.buttons) CHECK(btn.isValid);
}

TEST(Config_PerfilSdprofile) {
    sd::Profile prof;
    std::wstring err;
    CHECK(sd::ConfigLoader::ParseProfileJson(R"({"format":"sdprofile","version":1,"profile":{"id":"x","name":"X","buttons":[]}})", prof, err));
    CHECK(prof.name == L"X");
    std::string out = sd::ConfigWriter::ProfileToJsonString(prof);
    CHECK(out.find("\"sdprofile\"") != std::string::npos);
}

// ==========================================================
// M-20: ButtonFactory
// ==========================================================
TEST(Factory_Tipos) {
    std::set<std::string> used = { "drop_1" };
    sd::ButtonItem exe = sd::ButtonFactory::FromPath(L"C:\\Windows\\System32\\notepad.exe", used);
    CHECK(exe.action.type == sd::ActionType::Exec);
    CHECK(!exe.action.hidden);
    CHECK(exe.label == L"notepad");
    CHECK(exe.id == "drop_2"); // drop_1 ya estaba en uso

    sd::ButtonItem bat = sd::ButtonFactory::FromPath(L"C:\\x\\limpiar.CMD", used);
    CHECK(bat.action.type == sd::ActionType::Batch);
    CHECK(bat.badge == L"CMD");

    sd::ButtonItem dir = sd::ButtonFactory::FromPath(L"C:\\Windows\\", used);
    CHECK(dir.action.type == sd::ActionType::Open);
    CHECK(dir.badge == L"DIR");
    CHECK(dir.label == L"Windows");
    CHECK(used.size() == 4u);
}

// ==========================================================
// M-21: AudioController (solo validación, sin tocar el sistema)
// ==========================================================
TEST(Audio_Comandos) {
    CHECK(sd::AudioController::IsValidCommand(L"mute"));
    CHECK(sd::AudioController::IsValidCommand(L"volumeSet"));
    CHECK(!sd::AudioController::IsValidCommand(L"Mute"));
    CHECK(!sd::AudioController::IsValidCommand(L""));
}

// ==========================================================
int main() {
    sd::Logger::Instance().Init(L"StreamDeckTests.log");
    std::printf("Stream Deck Virtual - tests unitarios\n");
    for (const auto& t : Registry()) {
        g_currentTest = t.name;
        int before = g_failures;
        t.fn();
        std::printf("[%s] %s\n", g_failures == before ? " OK " : "FAIL", t.name);
    }
    DeleteFileW(L"test_config.json");
    DeleteFileW(L"test_config2.json");
    std::printf("\n%d comprobaciones, %d fallos, %zu tests\n", g_checks, g_failures, Registry().size());
    return g_failures == 0 ? 0 : 1;
}
