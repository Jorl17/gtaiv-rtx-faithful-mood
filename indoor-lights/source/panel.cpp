/* The panel, in which the player changes the strengths while playing.
 * Copyright (C) 2026 João Ricardo Lourenço. GNU General Public License, version 3, see the file LICENSE.
 *
 * The panel is a window above the game, drawn with Dear ImGui. It never has the keyboard focus, because the game stops when it
 * loses the focus. While the panel is open, the mouse does nothing in the game, and we take the keys that the panel uses with
 * a keyboard hook. */

#include "indoor_lights.h"
#include "imgui/imgui.h"
#include "imgui/imgui_impl_dx11.h"
#include "imgui/imgui_impl_win32.h"
#include <d3d11.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {

constexpr float WIDTH = 520, FONT_SIZE = 17; /* before scaling */
constexpr float LABELS = 165;     /* width of the names in front of the values */
constexpr float NARROW_LABELS = 60;
constexpr float BAR_END = 2.0f;   /* the strength of a light with a full bar. A typed number can go up to STRONGEST */
const ImVec4 ROOM = {0.36f, 0.72f, 1.00f, 1}, BUILDING = {0.72f, 0.56f, 1.00f, 1}, ELSEWHERE = {0.36f, 0.84f, 0.66f, 1}, PEOPLE = {1.00f, 0.56f, 0.66f, 1};
const ImVec4 FILL = {1.00f, 0.74f, 0.26f, 1}, LAMPS = {1.00f, 0.50f, 0.22f, 1}, FILTER = {0.86f, 0.62f, 0.38f, 1};
const ImVec4 ON = {0.38f, 0.82f, 0.44f, 1}, OFF = {0.94f, 0.38f, 0.36f, 1}, NEUTRAL = {0.62f, 0.66f, 0.73f, 1};
constexpr float HIGHEST = 0.95f;              /* of the window, as a part of the height of the screen */
constexpr float OUTSIDE_DISTANCE = 25;        /* metres. Further away from the indoor lights, the camera is outside */
constexpr UINT MESSAGE_OPEN = WM_APP, MESSAGE_CLOSE = WM_APP + 1;

Surroundings g_here;
bool g_unsaved, g_close, g_save;
float g_scale, g_wanted_scale;
HWND g_window;
HHOOK g_hook;
bool g_taken[256]; /* keys that we keep from the game until they are released */
#ifdef PANEL_TEST
DWORD g_thread;
#endif
ID3D11Device *g_device;
ID3D11DeviceContext *g_context;
IDXGISwapChain *g_chain;
ID3D11RenderTargetView *g_target;
SIZE g_size;
RECT g_old_clip;
#ifndef PANEL_TEST
constexpr bool CONTROL_POINTER = true;
#else
constexpr bool CONTROL_POINTER = false; /* the test must not move the pointer of the person at the PC */
#endif

#ifdef PANEL_TEST
struct Item { char name[40]; RECT area; };
Item g_items[128];
int g_item_count;
void mark(const char *name) {
    if (g_item_count == 128) return;
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    snprintf(g_items[g_item_count].name, sizeof g_items[0].name, "%s", name);
    g_items[g_item_count++].area = {(LONG)a.x, (LONG)a.y, (LONG)b.x, (LONG)b.y};
}
#else
void mark(const char *) {}
#endif

/* ----- The controls ----- */

/* One value. The bar ends at the pointer, as with the sliders of RTX Remix. A right click opens the number for typing, and a
 * typed number can be higher than the end of the bar. */
void value_control(const char *label, const char *id, float &value, const ImVec4 &colour, float bar_end, float strongest) {
    static ImGuiID typing;
    ImGui::PushID(id);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine(LABELS * g_scale);
    const ImVec2 start = ImGui::GetCursorScreenPos(), size = {ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight()};
    const float part = fmaxf(0, fminf(1, value / bar_end)), rounding = ImGui::GetStyle().FrameRounding, grab = ImGui::GetStyle().GrabMinSize;
    ImDrawList *list = ImGui::GetWindowDrawList();
    list->AddRectFilled(start, {start.x + size.x, start.y + size.y}, ImGui::GetColorU32(ImGuiCol_FrameBg), rounding);
    if (part > 0) list->AddRectFilled(start, {start.x + grab / 2 + (size.x - grab) * part, start.y + size.y}, ImGui::GetColorU32(ImVec4(colour.x, colour.y, colour.z, 0.45f)), rounding);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(1, 1, 1, 0.08f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(1, 1, 1, 0.14f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, colour);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(1, 1, 1, 1));
    ImGui::SetNextItemWidth(-1);
    if (typing == ImGui::GetID("##value")) ImGui::SetKeyboardFocusHere(), typing = 0;
    g_unsaved |= ImGui::SliderFloat("##value", &value, 0, bar_end, "%.3f");
    if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(1)) typing = ImGui::GetItemID();
    mark(id);
    ImGui::PopStyleColor(5);
    value = isfinite(value) ? fmaxf(0, fminf(strongest, value)) : 1;
    ImGui::PopID();
}

void strength_control(const char *label, const char *id, float &value, const ImVec4 &colour) { value_control(label, id, value, colour, BAR_END, STRONGEST); }

void heading(const char *text, const ImVec4 &colour) {
    ImGui::Dummy({0, 3 * g_scale});
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRectFilled(at, {at.x + 4 * g_scale, at.y + ImGui::GetTextLineHeight()}, ImGui::GetColorU32(colour));
    ImGui::Indent(12 * g_scale);
    ImGui::TextColored(colour, "%s", text);
    ImGui::Unindent(12 * g_scale);
}

/* A button in full colour when it is the current choice. */
bool choice_button(const char *label, bool chosen, const ImVec4 &colour, ImVec2 size) {
    const ImVec4 off = {0.18f, 0.20f, 0.24f, 1}, over = {colour.x * 0.7f, colour.y * 0.7f, colour.z * 0.7f, 1};
    ImGui::PushStyleColor(ImGuiCol_Button, chosen ? colour : off);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, chosen ? colour : over);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, colour);
    ImGui::PushStyleColor(ImGuiCol_Text, chosen ? ImVec4(0.05f, 0.05f, 0.06f, 1) : ImVec4(0.80f, 0.83f, 0.88f, 1));
    const bool pressed = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return pressed;
}

void mood_control(const char *id, Mood &mood) {
    char name[40];
    for (int i = 0; i < MOOD_VALUES; i++) {
        const MoodValue &value = g_mood_values[i];
        snprintf(name, sizeof name, "%s.%s", id, value.key);
        value_control(value.label, name, mood.values[i], FILTER, value.strongest, value.strongest);
    }
}

void strengths_control(const char *id, Strengths &strengths) {
    char name[40];
    snprintf(name, sizeof name, "%s.fill", id);
    strength_control("Fill light", name, strengths.fill, FILL);
    snprintf(name, sizeof name, "%s.lamps", id);
    strength_control("Lamps", name, strengths.lamps, LAMPS);
    snprintf(name, sizeof name, "%s.people", id);
    strength_control("On people (cutscenes)", name, strengths.people, PEOPLE);
}

/* One row of buttons: like the rest, own values, or off. Returns whether the choice has changed. */
bool choice_control(const char *label, const char *id, const char *same, const char *off, Choice &choice) {
    const struct { Choice choice; const char *label, *id; ImVec4 colour; } buttons[] = {{CHOICE_SAME, same, "inherit", NEUTRAL}, {CHOICE_OWN, "Own values", "own", ON}, {CHOICE_OFF, off, "off", OFF}};
    const Choice before = choice;
    char name[40];
    ImGui::PushID(id);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine(NARROW_LABELS * g_scale);
    const ImVec2 size = {(ImGui::GetContentRegionAvail().x - 2 * ImGui::GetStyle().ItemSpacing.x) / 3, 0};
    for (const auto &button : buttons) {
        if (button.choice != CHOICE_SAME) ImGui::SameLine();
        if (choice_button(button.label, before == button.choice, button.colour, size)) choice = button.choice;
        snprintf(name, sizeof name, "%s.%s", id, button.id);
        mark(name);
    }
    ImGui::PopID();
    return choice != before;
}

void place_control(const char *title, const char *id, const char *same, const char *same_filter, const ImVec4 &colour, int room, int fills, int lamps) {
    char name[40], text[80];
    snprintf(text, sizeof text, g_here.found ? "%s: %d fill lights, %d lamps" : "%s", title, fills, lamps);
    heading(text, colour);
    if (!g_here.found) {
        ImGui::TextDisabled("You are outside, with no indoor lights nearby.");
        return;
    }
    ImGui::PushID(id);
    Place *place = find_place(&g_here.building, room);
    Choice lights = place ? place->lights : CHOICE_SAME, filter = place ? place->filter : CHOICE_SAME;
    bool changed = choice_control("Lights", id, same, "Off: game lights", lights);
    if (lights == CHOICE_OWN && place && !changed) strengths_control(id, place->strengths);
    if (g_has_filter) {
        snprintf(name, sizeof name, "%s.filter", id);
        const bool filter_changed = choice_control("Filter", name, same_filter, "Off", filter);
        if (filter == CHOICE_OWN && place && !filter_changed) mood_control(name, place->mood);
        changed |= filter_changed;
    }
    if (changed) {
        g_unsaved = true;
        if (!place) place = add_place(&g_here.building, room);
        if (place) place->lights = lights, place->filter = filter;
        if (place && lights == CHOICE_SAME && filter == CHOICE_SAME) remove_place(place), place = nullptr;
    }
    if (place) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Name");
        ImGui::SameLine(LABELS * g_scale);
        ImGui::SetNextItemWidth(-1);
        g_unsaved |= ImGui::InputTextWithHint("##name", "for your own use", place->name, sizeof place->name);
        snprintf(name, sizeof name, "%s.name", id);
        mark(name);
    }
    ImGui::PopID();
}

void size_control() {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Window size");
    ImGui::SameLine(LABELS * g_scale);
    for (const float step : {-0.25f, 0.25f}) {
        if (ImGui::Button(step < 0 ? "-##size" : "+##size", {ImGui::GetFrameHeight(), 0})) {
            g_settings.panel_size = fmaxf(0.5f, fminf(4, g_settings.panel_size + step));
            g_unsaved = true;
        }
        mark(step < 0 ? "smaller" : "larger");
        ImGui::SameLine();
        if (step < 0) ImGui::Text("%.2fx", g_settings.panel_size), ImGui::SameLine();
    }
    ImGui::NewLine();
}

enum class Command { None, Save, Undo };

/* The controls that scroll when they do not fit on the screen */
void value_controls() {
    const bool enabled = g_settings.enabled;
    if (choice_button(enabled ? "Our lights are ON" : "Our lights are OFF", true, enabled ? ON : OFF, {ImGui::GetContentRegionAvail().x, 34 * g_scale})) g_settings.enabled = !enabled, g_unsaved = true;
    mark("enabled");
    if (g_has_filter) {
        const bool paused = g_filter_paused;
        if (choice_button(paused ? "Mood filter is OFF everywhere###pause" : "Mood filter is ON###pause", true, paused ? OFF : ON, {ImGui::GetContentRegionAvail().x, 34 * g_scale})) InterlockedExchange(&g_filter_paused, !paused);
        mark("filter.pause");
    }
    ImGui::BeginDisabled(!enabled);
    place_control(g_here.inside ? "This room" : "Closest room", "room", "Same as building", "Same as building", ROOM, g_here.room, g_here.room_fills, g_here.room_lamps);
    place_control(g_here.inside ? "This building" : "Closest building", "building", "Same as elsewhere", "Same as all indoors", BUILDING, WHOLE_BUILDING, g_here.building_fills, g_here.building_lamps);
    heading("Everywhere else", ELSEWHERE);
    const ImVec2 half = {(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2, 0};
    if (choice_button("Our values##general", g_settings.general_enabled, ON, half) && !g_settings.general_enabled) g_settings.general_enabled = 1, g_unsaved = true;
    mark("general.own");
    ImGui::SameLine();
    if (choice_button("Off: game lights##general", !g_settings.general_enabled, OFF, half) && g_settings.general_enabled) g_settings.general_enabled = 0, g_unsaved = true;
    mark("general.off");
    if (g_settings.general_enabled) strengths_control("general", g_settings.general);
    if (g_has_filter) {
        heading("Mood filter: all indoors", FILTER);
        const bool chosen = choice_control("Filter", "indoors", "Same as outside", "Off", g_settings.indoor_filter);
        g_unsaved |= chosen;
        if (g_settings.indoor_filter == CHOICE_OWN && !chosen) mood_control("indoors", g_settings.indoor_mood);
        heading("Mood filter: outside", FILTER);
        if (choice_button("On##filter", g_settings.filter_enabled, ON, half) && !g_settings.filter_enabled) g_settings.filter_enabled = 1, g_unsaved = true;
        mark("filter.on");
        ImGui::SameLine();
        if (choice_button("Off##filter", !g_settings.filter_enabled, OFF, half) && g_settings.filter_enabled) g_settings.filter_enabled = 0, g_unsaved = true;
        mark("filter.off");
        if (g_settings.filter_enabled) mood_control("filter", g_settings.mood);
    }
    ImGui::EndDisabled();
    ImGui::Dummy({0, 3 * g_scale});
    ImGui::Separator();
    size_control();
}

/* Draws all controls. The caller has the lock, so saving and undoing happen afterwards. The buttons at the bottom are always visible. */
Command controls() {
    static float values_height = 400, buttons_height = 100; /* from the last picture */
    Command command = Command::None;
    ImGui::BeginChild("values", {0, fminf(values_height, HIGHEST * (float)GetSystemMetrics(SM_CYSCREEN) - buttons_height)});
    value_controls();
    values_height = ImGui::GetCursorPosY();
    ImGui::EndChild();
    const float top = ImGui::GetCursorPosY();

    const ImVec2 button = {110 * g_scale, 34 * g_scale};
    ImGui::BeginDisabled(!g_unsaved);
    if (choice_button("Save", g_unsaved, ON, button)) command = Command::Save;
    mark("save");
    ImGui::SameLine();
    if (choice_button("Undo", g_unsaved, FILL, button)) command = Command::Undo;
    mark("undo");
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Close", button)) g_close = true;
    mark("close");
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(g_unsaved ? FILL : ON, g_unsaved ? "Not saved" : "Saved");
    ImGui::TextDisabled("Drag a value, or right-click it and type. Enter saves, Esc closes.");
    buttons_height = ImGui::GetCursorPosY() - top + 2 * ImGui::GetStyle().WindowPadding.y;
    return command;
}

void set_style() {
    ImGuiStyle style;
    ImGui::StyleColorsDark(&style);
    style.WindowRounding = 0;
    style.FrameRounding = style.GrabRounding = 4;
    style.FramePadding = {8, 5};
    style.ItemSpacing = {8, 7};
    style.WindowPadding = {16, 14};
    style.GrabMinSize = 14;
    style.Colors[ImGuiCol_WindowBg] = {0.07f, 0.08f, 0.10f, 1};
    style.ScaleAllSizes(g_scale);
    ImGui::GetStyle() = style;
}

/* ----- Drawing ----- */

float screen_scale() {
    HDC screen = GetDC(nullptr);
    const float scale = (float)GetDeviceCaps(screen, LOGPIXELSY) / 96.0f;
    ReleaseDC(nullptr, screen);
    return scale;
}

void set_scale(float scale) {
    ImGuiIO &io = ImGui::GetIO();
    char font[MAX_PATH];
    g_scale = scale;
    io.Fonts->Clear();
    GetWindowsDirectoryA(font, sizeof font);
    strncat(font, "\\Fonts\\segoeui.ttf", sizeof font - strlen(font) - 1);
    if (GetFileAttributesA(font) == INVALID_FILE_ATTRIBUTES || !io.Fonts->AddFontFromFileTTF(font, roundf(FONT_SIZE * scale))) {
        ImFontConfig config;
        config.SizePixels = roundf(FONT_SIZE * scale);
        io.Fonts->AddFontDefault(&config);
    }
    ImGui_ImplDX11_InvalidateDeviceObjects();
    set_style();
}

bool make_target() {
    ID3D11Texture2D *texture = nullptr;
    if (FAILED(g_chain->GetBuffer(0, IID_PPV_ARGS(&texture)))) return false;
    const HRESULT result = g_device->CreateRenderTargetView(texture, nullptr, &g_target);
    texture->Release();
    return SUCCEEDED(result);
}

bool set_window_size(SIZE size) {
    if (size.cx == g_size.cx && size.cy == g_size.cy) return true;
    g_size = size;
    if (g_target) g_target->Release(), g_target = nullptr;
    SetWindowPos(g_window, nullptr, 0, 0, size.cx, size.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    return SUCCEEDED(g_chain->ResizeBuffers(0, (UINT)size.cx, (UINT)size.cy, DXGI_FORMAT_UNKNOWN, 0)) && make_target();
}

#ifdef PANEL_TEST
const char *volatile g_picture;
int write_picture(const char *path) {
    ID3D11Texture2D *source = nullptr, *copy = nullptr;
    D3D11_TEXTURE2D_DESC desc;
    D3D11_MAPPED_SUBRESOURCE map;
    if (FAILED(g_chain->GetBuffer(0, IID_PPV_ARGS(&source)))) return 0;
    source->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING, desc.BindFlags = 0, desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ, desc.MiscFlags = 0;
    if (FAILED(g_device->CreateTexture2D(&desc, nullptr, &copy))) return 0;
    g_context->CopyResource(copy, source);
    if (FAILED(g_context->Map(copy, 0, D3D11_MAP_READ, 0, &map))) return 0;
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6 %u %u 255\n", desc.Width, desc.Height);
    for (UINT y = 0; y < desc.Height; y++)
        for (UINT x = 0; x < desc.Width; x++) fwrite((const char *)map.pData + y * map.RowPitch + x * 4, 3, 1, f);
    fclose(f);
    g_context->Unmap(copy, 0);
    copy->Release(), source->Release();
    return 1;
}
#endif

void draw() {
    if (g_wanted_scale != g_scale) set_scale(g_wanted_scale);
#ifdef PANEL_TEST
    g_item_count = 0;
#endif
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    /* The panel has no keyboard focus, so we read these keys ourselves, for example for selecting text with Shift. */
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Shift, GetAsyncKeyState(VK_SHIFT) < 0);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, GetAsyncKeyState(VK_CONTROL) < 0);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Alt, GetAsyncKeyState(VK_MENU) < 0);
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize({(float)g_size.cx, (float)g_size.cy});
    ImGui::Begin("Indoor Lights", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings);
    AcquireSRWLockExclusive(&g_lock);
    Command command = controls();
    g_wanted_scale = screen_scale() * g_settings.panel_size;
    ReleaseSRWLockExclusive(&g_lock);
    /* The window is as high as its controls, so its height changes with the choices. */
    const ImVec2 wanted = {WIDTH * g_wanted_scale, ImGui::GetCursorPosY() + ImGui::GetStyle().WindowPadding.y};

    /* The player can move the window by dragging a part without controls. */
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && !ImGui::IsAnyItemHovered() && ImGui::IsMouseClicked(0)) {
        ReleaseCapture();
        if (CONTROL_POINTER) ClipCursor(nullptr);
        PostMessageA(g_window, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        ImGui::GetIO().AddMouseButtonEvent(0, false);
    }
    ImGui::End();
    ImGui::Render();
    if (g_save) command = Command::Save, g_save = false;
    if (command == Command::Save) save_settings();
    if (command == Command::Undo) undo_changes();
    if (command != Command::None) g_unsaved = false;

    const float back[4] = {0.07f, 0.08f, 0.10f, 1};
    g_context->OMSetRenderTargets(1, &g_target, nullptr);
    g_context->ClearRenderTargetView(g_target, back);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
#ifdef PANEL_TEST
    if (g_picture) write_picture(g_picture), g_picture = nullptr;
#endif
    g_chain->Present(1, 0);
    if (!set_window_size({(LONG)ceilf(wanted.x), (LONG)ceilf(wanted.y)})) g_close = true;
}

/* ----- The window ----- */

bool game_has_focus() {
#ifdef PANEL_TEST
    return true;
#else
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
#endif
}

ImGuiKey panel_key(DWORD key) {
    switch (key) {
    case VK_BACK: return ImGuiKey_Backspace;
    case VK_DELETE: return ImGuiKey_Delete;
    case VK_LEFT: return ImGuiKey_LeftArrow;
    case VK_RIGHT: return ImGuiKey_RightArrow;
    case VK_HOME: return ImGuiKey_Home;
    case VK_END: return ImGuiKey_End;
    case VK_RETURN: return ImGuiKey_Enter;
    case VK_TAB: return ImGuiKey_Tab;
    default: return ImGuiKey_None;
    }
}

/* Returns whether we keep the key from the game. That is every key, because Enter for example skips a cutscene. The exceptions are
 * Shift, Ctrl, Alt, Windows and combinations with Alt, and F1 to F12, with which other mods for example pause the game. */
bool key_down(const KBDLLHOOKSTRUCT &event) {
    ImGuiIO &io = ImGui::GetIO();
    const DWORD key = event.vkCode;
    if ((key >= VK_LSHIFT && key <= VK_RMENU) || key == VK_LWIN || key == VK_RWIN || GetAsyncKeyState(VK_MENU) < 0) return false;
    if (key == VK_ESCAPE || key == (DWORD)g_settings.menu_key) {
        g_close = true;
        return true;
    }
    if (key >= VK_F1 && key <= VK_F12) return false;
    if ((key == VK_RETURN && !io.WantTextInput) || (key == 'S' && GetAsyncKeyState(VK_CONTROL) < 0)) {
        g_save = true;
        return true;
    }
    if (!io.WantTextInput) return true;
    if (panel_key(key) != ImGuiKey_None) {
        io.AddKeyEvent(panel_key(key), true);
        return true;
    }
    BYTE state[256] = {};
    WCHAR text[8];
    if (GetAsyncKeyState(VK_SHIFT) < 0) state[VK_SHIFT] = 0x80;
    if (GetKeyState(VK_CAPITAL) & 1) state[VK_CAPITAL] = 1;
    const int count = ToUnicodeEx(key, event.scanCode, state, text, 8, 4, GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), nullptr)));
    for (int i = 0; i < count; i++)
        if (text[i] >= 32 && text[i] < 127) io.AddInputCharacterUTF16(text[i]); /* the .ini file is not Unicode */
    return true;
}

LRESULT CALLBACK keyboard(int code, WPARAM message, LPARAM data) {
    const KBDLLHOOKSTRUCT &event = *(const KBDLLHOOKSTRUCT *)data;
    if (code == HC_ACTION && event.vkCode < 256) {
        if (message == WM_KEYUP || message == WM_SYSKEYUP) {
            if (g_taken[event.vkCode]) {
                g_taken[event.vkCode] = false;
                if (panel_key(event.vkCode) != ImGuiKey_None) ImGui::GetIO().AddKeyEvent(panel_key(event.vkCode), false);
                return 1;
            }
        } else if (g_panel_open && event.scanCode && game_has_focus() && key_down(event)) {
            g_taken[event.vkCode] = true;
            return 1;
        }
    }
    return CallNextHookEx(nullptr, code, message, data);
}

LRESULT CALLBACK window_message(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    /* On the desktop of the test, the real pointer is never above the panel. */
    if (!CONTROL_POINTER && message == WM_MOUSELEAVE) return 0;
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(window, message, wparam, lparam)) return 1;
    if (message == WM_SETCURSOR) {
        SetCursor(LoadCursorA(nullptr, (LPCSTR)IDC_ARROW));
        return 1;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

bool make_window() {
    if (g_window) return true;
    WNDCLASSA type = {};
    type.lpfnWndProc = window_message;
    type.hInstance = GetModuleHandleA(nullptr);
    type.lpszClassName = "AppRecipes.IndoorLights";
    type.hCursor = LoadCursorA(nullptr, (LPCSTR)IDC_ARROW);
    RegisterClassA(&type);
    g_size = {(LONG)(WIDTH * g_wanted_scale), (LONG)(600 * g_wanted_scale)};
    g_window = CreateWindowExA(WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, type.lpszClassName, "Indoor Lights", WS_POPUP, 0, 0, g_size.cx, g_size.cy, nullptr, nullptr, type.hInstance, nullptr);
    if (!g_window) return false;
    DXGI_SWAP_CHAIN_DESC chain = {};
    chain.BufferCount = 2;
    chain.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    chain.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    chain.OutputWindow = g_window;
    chain.SampleDesc.Count = 1;
    chain.Windowed = TRUE;
    chain.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    HRESULT result = E_FAIL;
    for (const D3D_DRIVER_TYPE driver : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP})
        if (FAILED(result)) result = D3D11CreateDeviceAndSwapChain(nullptr, driver, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &chain, &g_chain, &g_device, nullptr, &g_context);
    if (FAILED(result) || !make_target()) return false;
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().ConfigDragClickToInputText = true;
    ImGui_ImplWin32_Init(g_window);
    ImGui_ImplDX11_Init(g_device, g_context);
    return true;
}

RECT game_area() {
    RECT area = {0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    if (GetForegroundWindow() && GetForegroundWindow() != g_window) GetWindowRect(GetForegroundWindow(), &area);
    return area;
}

void look_around() {
    const Surroundings here = take_surroundings();
    AcquireSRWLockShared(&g_lock);
    const Place *place = here.found && here.distance < OUTSIDE_DISTANCE ? lights_for(&here.building, here.room) : nullptr;
    const bool on = place ? place->lights == CHOICE_OWN : g_settings.general_enabled;
    g_people_here = !on ? 1.0f : place ? place->strengths.people : g_settings.general.people;
    /* Typing or dragging belongs to the place in which it started. */
    /* When the game adds no lights, for example in its own menu, we keep the last place. */
    if (here.found && (!g_panel_open || !ImGui::IsAnyItemActive())) g_here = here;
    ReleaseSRWLockShared(&g_lock);
}

void open_panel() {
    static bool placed;
    if (g_panel_open) return;
    g_wanted_scale = screen_scale() * g_settings.panel_size;
    if (!make_window()) {
        log_line("The panel could not be opened, because Direct3D 11 did not start.");
        return;
    }
    const RECT game = game_area();
    if (!placed) SetWindowPos(g_window, nullptr, game.left + 60, game.top + 60, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    placed = true;
    g_close = false;
    InterlockedExchange(&g_panel_open, 1);
    release_mouse();
    g_hook = SetWindowsHookExA(WH_KEYBOARD_LL, keyboard, GetModuleHandleA(nullptr), 0);
    draw();
    SetWindowPos(g_window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    if (CONTROL_POINTER) {
        RECT area;
        GetClipCursor(&g_old_clip);
        GetWindowRect(g_window, &area);
        ClipCursor(nullptr);
        SetCursorPos((area.left + area.right) / 2, (area.top + area.bottom) / 2);
    }
}

void close_panel() {
    if (!g_panel_open) return;
    ShowWindow(g_window, SW_HIDE);
    if (CONTROL_POINTER) ClipCursor(&g_old_clip);
    if (g_hook) UnhookWindowsHookEx(g_hook);
    g_hook = nullptr;
    memset(g_taken, 0, sizeof g_taken);
    ImGui::GetIO().ClearInputKeys();
    ImGui::GetIO().ClearInputMouse();
    InterlockedExchange(&g_panel_open, 0);
}

void tick() {
    static bool was_down;
    static DWORD looked;
    const bool down = game_has_focus() && GetAsyncKeyState(g_settings.menu_key) < 0;
    if (down && !was_down && !g_panel_open) open_panel();
    was_down = down;
    static bool filter_was_down;
    const bool filter_down = g_settings.filter_key && game_has_focus() && GetAsyncKeyState(g_settings.filter_key) < 0;
    if (filter_down && !filter_was_down && g_has_filter) InterlockedExchange(&g_filter_paused, !g_filter_paused);
    filter_was_down = filter_down;
    if (g_panel_open && (g_close || !game_has_focus())) close_panel();
    /* The lights on people have no room, so we need the room around the camera. */
    if (GetTickCount() - looked > 250) {
        looked = GetTickCount();
        if (InterlockedExchange(&g_watch, 1)) look_around();
    }
    if (!g_panel_open) return;
    draw();
    /* The game hides the pointer above its own window, so we keep it inside the panel. */
    RECT area;
    if (CONTROL_POINTER && GetWindowRect(g_window, &area)) ClipCursor(&area);
}

} // namespace

#ifdef PANEL_TEST
extern "C" __declspec(dllexport) void panel_open(int open) { PostThreadMessageA(g_thread, open ? MESSAGE_OPEN : MESSAGE_CLOSE, 0, 0); }
extern "C" __declspec(dllexport) int panel_item(const char *name, RECT *area) {
    for (int tries = 0; tries < 50; tries++, Sleep(4)) /* the panel can be in the middle of drawing */
        for (int i = 0; i < g_item_count; i++)
            if (!strcmp(g_items[i].name, name)) return *area = g_items[i].area, 1;
    return 0;
}
extern "C" __declspec(dllexport) void panel_type(const char *text) { while (*text) ImGui::GetIO().AddInputCharacter((unsigned char)*text++); }
extern "C" __declspec(dllexport) void panel_picture(const char *path) {
    g_picture = path;
    for (int i = 0; i < 100 && g_picture; i++) Sleep(20);
}
extern "C" __declspec(dllexport) int panel_press(int key) {
    KBDLLHOOKSTRUCT event = {(DWORD)key, 1, 0, 0, 0};
    return key_down(event);
}
#endif

extern "C" DWORD WINAPI panel_thread(void *) {
    typedef HANDLE(WINAPI * SetAwareness)(HANDLE);
    MSG message;
#ifdef PANEL_TEST
    g_thread = GetCurrentThreadId();
#endif
    /* Without this, Windows enlarges the panel as a picture on a screen with scaling, and the text is blurred. */
    const SetAwareness set_awareness = (SetAwareness)(void *)GetProcAddress(GetModuleHandleA("user32.dll"), "SetThreadDpiAwarenessContext");
    if (set_awareness) set_awareness((HANDLE)-4);
    SetTimer(nullptr, 0, 15, nullptr);
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        if (message.message == WM_TIMER && !message.hwnd) tick();
        else if (message.message == MESSAGE_OPEN) open_panel();
        else if (message.message == MESSAGE_CLOSE) close_panel();
        else TranslateMessage(&message), DispatchMessageA(&message);
    }
    return 0;
}
