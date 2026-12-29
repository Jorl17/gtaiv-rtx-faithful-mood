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
constexpr float NEAR_MIDDLE = 0.02f; /* a control this close to its middle moves to the middle */
constexpr float WHEEL = 150;      /* width of a colour wheel */
constexpr float LEAST_POPUP = 0.8f; /* the list for copying is at most this part of the height of the panel */
const ImVec4 ROOM = {0.36f, 0.72f, 1.00f, 1}, BUILDING = {0.72f, 0.56f, 1.00f, 1}, ELSEWHERE = {0.36f, 0.84f, 0.66f, 1}, CUTSCENE = {1.00f, 0.80f, 0.36f, 1}, PEOPLE = {1.00f, 0.56f, 0.66f, 1};
const ImVec4 FILL = {1.00f, 0.74f, 0.26f, 1}, LAMPS = {1.00f, 0.50f, 0.22f, 1}, FILTER = {0.86f, 0.62f, 0.38f, 1};
const ImVec4 ON = {0.38f, 0.82f, 0.44f, 1}, OFF = {0.94f, 0.38f, 0.36f, 1}, NEUTRAL = {0.62f, 0.66f, 0.73f, 1};
constexpr float HIGHEST = 0.95f;              /* of the window, as a part of the height of the screen */
constexpr float OUTSIDE_DISTANCE = 25;        /* metres. Further away from the indoor lights, the camera is outside */
constexpr UINT MESSAGE_OPEN = WM_APP, MESSAGE_CLOSE = WM_APP + 1, MESSAGE_KEY = WM_APP + 2, MESSAGE_HOOK = WM_APP + 3;

Surroundings g_here;
char g_cutscene[CUTSCENE_NAME_SIZE]; /* the one that is playing, or that was playing while the panel was open */
bool g_cutscene_plays, g_show_cutscene; /* g_show_cutscene: change to its tab */
bool g_unsaved, g_close, g_save;
bool g_presets_changed, g_save_presets; /* the player still types a name, or has finished */
float g_scale, g_wanted_scale;
HWND g_window;
DWORD g_keyboard_thread;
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

/* The position of a value on its bar. The usual value 1 is in the middle, so that small values are easy to set and the bar still
 * reaches the strongest value. A bar that ends at 1 is even. */
float curve(float strongest) { return strongest > 1 ? log2f(strongest) : 1; }
float to_bar(float value, float strongest) { return powf(fmaxf(0, fminf(1, value / strongest)), 1 / curve(strongest)); }
float from_bar(float position, float strongest) { return roundf(strongest * powf(position, curve(strongest)) * 1000) / 1000; }

/* One value from 0 to `strongest`. The bar ends at the pointer, as with the sliders of RTX Remix. With two colours, the bar goes
 * from -strongest in the first colour to strongest in the second one, and 0 in the middle changes nothing. A right click opens the
 * number for typing. */
void value_control(const char *label, const char *id, float &value, const ImVec4 &colour, float strongest, const ImVec4 *second = nullptr) {
    static ImGuiID typing;
    static bool start_typing;
    ImGui::PushID(id);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine(LABELS * g_scale);
    ImGui::SetNextItemWidth(-1);
    if (typing == ImGui::GetID("##value")) {
        if (start_typing) ImGui::SetKeyboardFocusHere();
        g_unsaved |= ImGui::InputFloat("##typed", &value, 0, 0, "%.3f", ImGuiInputTextFlags_AutoSelectAll);
        if (!start_typing && ImGui::IsItemDeactivated()) typing = 0;
        start_typing = false;
        mark(id);
    } else {
        const ImVec2 start = ImGui::GetCursorScreenPos(), size = {ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight()};
        const float rounding = ImGui::GetStyle().FrameRounding, grab = ImGui::GetStyle().GrabMinSize;
        float position = second ? (value / strongest + 1) / 2 : to_bar(value, strongest);
        char text[16];
        snprintf(text, sizeof text, second && value ? "%+.3f" : "%.3f", value);
        ImDrawList *list = ImGui::GetWindowDrawList();
        list->AddRectFilled(start, {start.x + size.x, start.y + size.y}, ImGui::GetColorU32(ImGuiCol_FrameBg), rounding);
        if (second) {
            const float middle = start.x + size.x / 2;
            const ImU32 left = ImGui::GetColorU32(ImVec4(colour.x, colour.y, colour.z, 0.6f)), right = ImGui::GetColorU32(ImVec4(second->x, second->y, second->z, 0.6f)), none = ImGui::GetColorU32(ImVec4(0.5f, 0.5f, 0.5f, 0.15f));
            list->AddRectFilledMultiColor(start, {middle, start.y + size.y}, left, none, none, left);
            list->AddRectFilledMultiColor({middle, start.y}, {start.x + size.x, start.y + size.y}, none, right, right, none);
            list->AddLine({middle, start.y}, {middle, start.y + size.y}, ImGui::GetColorU32(ImVec4(1, 1, 1, 0.5f)), g_scale);
        } else if (position > 0) list->AddRectFilled(start, {start.x + grab / 2 + (size.x - grab) * position, start.y + size.y}, ImGui::GetColorU32(ImVec4(colour.x, colour.y, colour.z, 0.45f)), rounding);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(1, 1, 1, 0.08f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(1, 1, 1, 0.14f));
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, second ? ImVec4(0.85f, 0.87f, 0.90f, 1) : colour);
        ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(1, 1, 1, 1));
        if (ImGui::SliderFloat("##value", &position, 0, 1, text, ImGuiSliderFlags_NoInput)) {
            const float moved = roundf((2 * position - 1) * strongest * 1000) / 1000;
            value = !second ? from_bar(position, strongest) : fabsf(moved) < NEAR_MIDDLE * strongest ? 0 : moved;
            g_unsaved = true;
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(1)) typing = ImGui::GetItemID(), start_typing = true;
        mark(id);
        ImGui::PopStyleColor(5);
    }
    value = isfinite(value) ? fmaxf(second ? -strongest : 0, fminf(strongest, value)) : second ? 0 : 1;
    ImGui::PopID();
}

void strength_control(const char *label, const char *id, float &value, const ImVec4 &colour) { value_control(label, id, value, colour, STRONGEST); }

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
        const PictureValue &value = g_mood_values[i];
        snprintf(name, sizeof name, "%s.%s", id, value.key);
        value_control(value.label, name, mood.values[i], FILTER, value.strongest);
    }
}

/* A colour wheel. The middle changes nothing. The player drags the point towards a colour, and a double click puts it back. */
void wheel_control(const char *label, const char *id, float &x, float &y) {
    constexpr int PARTS = 64;
    constexpr float CIRCLE = 6.2831853f;
    const float radius = WHEEL * g_scale / 2;
    ImGui::PushID(id);
    ImGui::BeginGroup();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + fmaxf(0, radius - ImGui::CalcTextSize(label).x / 2));
    ImGui::TextUnformatted(label);
    const ImVec2 start = ImGui::GetCursorScreenPos(), middle = {start.x + radius, start.y + radius};
    ImGui::InvisibleButton("##wheel", {2 * radius, 2 * radius});
    mark(id);
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) x = y = 0, g_unsaved = true;
    else if (ImGui::IsItemActive() && (ImGui::IsMouseDragging(0) || ImGui::IsMouseClicked(0))) {
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        float to_x = (mouse.x - middle.x) / radius, to_y = (middle.y - mouse.y) / radius;
        const float distance = sqrtf(to_x * to_x + to_y * to_y);
        if (distance > 1) to_x /= distance, to_y /= distance;
        if (distance < 2 * NEAR_MIDDLE) to_x = to_y = 0;
        x = roundf(to_x * 1000) / 1000, y = roundf(to_y * 1000) / 1000;
        g_unsaved = true;
    }
    ImDrawList *list = ImGui::GetWindowDrawList();
    const ImVec2 white = ImGui::GetFontTexUvWhitePixel();
    list->PrimReserve(PARTS * 3, PARTS + 1);
    const unsigned first = list->_VtxCurrentIdx;
    list->PrimWriteVtx(middle, white, ImGui::GetColorU32(ImVec4(0.62f, 0.62f, 0.62f, 1)));
    for (int i = 0; i < PARTS; i++) {
        ImVec4 colour = {0, 0, 0, 1};
        ImGui::ColorConvertHSVtoRGB((float)i / PARTS, 0.85f, 0.9f, colour.x, colour.y, colour.z);
        const float angle = CIRCLE * (float)i / PARTS;
        list->PrimWriteVtx({middle.x + cosf(angle) * radius, middle.y - sinf(angle) * radius}, white, ImGui::GetColorU32(colour));
    }
    for (int i = 0; i < PARTS; i++) {
        list->PrimWriteIdx((ImDrawIdx)first);
        list->PrimWriteIdx((ImDrawIdx)(first + 1 + (unsigned)i));
        list->PrimWriteIdx((ImDrawIdx)(first + 1 + (unsigned)(i + 1) % PARTS));
    }
    list->AddCircle(middle, radius, ImGui::GetColorU32(ImVec4(0.07f, 0.08f, 0.10f, 1)), PARTS, 2 * g_scale);
    const ImVec2 point = {middle.x + x * radius, middle.y - y * radius};
    list->AddCircle(point, 7 * g_scale, ImGui::GetColorU32(ImVec4(0, 0, 0, 1)), 0, 4 * g_scale);
    list->AddCircle(point, 7 * g_scale, ImGui::GetColorU32(ImVec4(1, 1, 1, 1)), 0, 2 * g_scale);
    ImGui::EndGroup();
    ImGui::PopID();
}

void colours_control(const char *id, Colours &colours) {
    static const struct { ImVec4 left, right; } ends[] = {{{0.20f, 0.45f, 1.00f, 1}, {1.00f, 0.55f, 0.10f, 1}}, {{0.20f, 0.80f, 0.30f, 1}, {1.00f, 0.35f, 0.75f, 1}}};
    float *values = colours.values;
    char name[48];
    for (const int i : {WARMTH, TINT, COLOUR_STRENGTH}) {
        const PictureValue &value = g_colour_values[i];
        snprintf(name, sizeof name, "%s.%s", id, value.key);
        if (value.weakest < 0) value_control(value.label, name, values[i], ends[i].left, value.strongest, &ends[i].right);
        else value_control(value.label, name, values[i], FILTER, value.strongest);
    }
    const float left = ImGui::GetCursorPosX(), space = (ImGui::GetContentRegionAvail().x - 2 * WHEEL * g_scale) / 3;
    ImGui::SetCursorPosX(left + space);
    snprintf(name, sizeof name, "%s.dark", id);
    wheel_control("Dark parts", name, values[DARK_X], values[DARK_Y]);
    ImGui::SameLine(left + 2 * space + WHEEL * g_scale);
    snprintf(name, sizeof name, "%s.bright", id);
    wheel_control("Bright parts", name, values[BRIGHT_X], values[BRIGHT_Y]);
    ImGui::TextDisabled("Drag the point towards a colour. Double-click puts it back.");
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

/* One row of buttons: like the rest, like the building (when `building` is its label), own values, or off. Returns whether the
 * choice has changed. */
bool choice_control(const char *label, const char *id, const char *same, const char *off, Choice &choice, const char *building = nullptr) {
    const struct { Choice choice; const char *label, *id; ImVec4 colour; } buttons[] = {{CHOICE_SAME, same, "inherit", NEUTRAL}, {CHOICE_BUILDING, building, "building", BUILDING}, {CHOICE_OWN, "Own values", "own", ON}, {CHOICE_OFF, off, "off", OFF}};
    const Choice before = choice;
    char name[40];
    ImGui::PushID(id);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine(NARROW_LABELS * g_scale);
    const int count = building ? 4 : 3;
    const float space = ImGui::GetContentRegionAvail().x - (float)(count - 1) * ImGui::GetStyle().ItemSpacing.x;
    float texts = 0;
    for (const auto &button : buttons) texts += button.label ? ImGui::CalcTextSize(button.label).x : 0;
    for (const auto &button : buttons) {
        if (!button.label) continue;
        if (button.choice != CHOICE_SAME) ImGui::SameLine();
        /* Four buttons fit only when a longer text gets a wider button */
        const float width = building ? ImGui::CalcTextSize(button.label).x + (space - texts) / (float)count : space / (float)count;
        if (choice_button(button.label, before == button.choice, button.colour, {width, 0})) choice = button.choice;
        snprintf(name, sizeof name, "%s.%s", id, button.id);
        mark(name);
    }
    ImGui::PopID();
    return choice != before;
}

/* ----- Copying values from another place ----- */

void place_label(const Place &place, char *text, size_t size) {
    char room[24] = "";
    if (!place.cutscene[0] && place.room != WHOLE_BUILDING) snprintf(room, sizeof room, ", room %d", place.room);
    if (place.name[0]) snprintf(text, size, "%s%s", place.name, room);
    else if (place.cutscene[0]) snprintf(text, size, "Cutscene %s", place.cutscene);
    else snprintf(text, size, "Unnamed building %d%s", place.section, room);
}

/* A button that opens the list of all other places with values of their own: first those around the player, then the rest. `Values`
 * is Strengths or Mood, and `of` returns the values of a place, or NULL. */
template <typename Values, typename Of> void copy_control(const char *id, Values &values, const Place *self, const Values *indoors, const Values *outside, Of of) {
    const struct { const char *label, *id; const Place *place; } near_places[] = {
        {"This cutscene", "cutscene", find_cutscene(g_cutscene)},
        {"This room", "room", g_here.found ? find_place(&g_here.building, g_here.room) : nullptr},
        {"This building", "building", g_here.found ? find_place(&g_here.building, WHOLE_BUILDING) : nullptr}};
    char name[64], label[96];
    const Values *chosen = nullptr;
    int count = 0;
    const auto entry = [&](const char *text, const char *item, const Values *from) {
        if (!from || from == &values) return;
        ImGui::PushID(count++);
        if (ImGui::Selectable(text)) chosen = from;
        snprintf(name, sizeof name, "%s.copy.%s", id, item);
        mark(name);
        ImGui::PopID();
    };
    ImGui::PushID(id);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + LABELS * g_scale);
    if (ImGui::Button("Copy from...", {ImGui::GetContentRegionAvail().x, 0})) ImGui::OpenPopup("copy");
    snprintf(name, sizeof name, "%s.copy", id);
    mark(name);
    ImGui::SetNextWindowSizeConstraints({0, 0}, {(float)g_size.cx, (float)g_size.cy * LEAST_POPUP});
    if (ImGui::BeginPopup("copy")) {
        for (const auto &near_place : near_places)
            if (near_place.place && near_place.place != self) entry(near_place.label, near_place.id, of(*near_place.place));
        entry("All indoors", "indoors", indoors);
        entry("Outside", "outside", outside);
        if (count) ImGui::Separator();
        for (int i = 0; i < g_place_count; i++) {
            const Place &place = g_places[i];
            bool listed = &place == self;
            for (const auto &near_place : near_places) listed |= near_place.place == &place;
            if (listed) continue;
            place_label(place, label, sizeof label);
            snprintf(name, sizeof name, "place%d", place.section);
            char item[16];
            snprintf(item, sizeof item, "%s", name);
            entry(label, item, of(place));
        }
        if (!count) ImGui::TextDisabled("No other place has values yet.");
        ImGui::EndPopup();
    }
    ImGui::PopID();
    if (chosen) values = *chosen, g_unsaved = true;
}

const Strengths *strengths_of(const Place &place) { return place.has_strengths ? &place.strengths : nullptr; }
const Mood *mood_of(const Place &place) { return place.has_mood ? &place.mood : nullptr; }
const Colours *colours_of(const Place &place) { return place.has_colours ? &place.colours : nullptr; }

void copy_strengths(const char *id, Strengths &strengths, const Place *self) { copy_control(id, strengths, self, &g_settings.general, (const Strengths *)nullptr, strengths_of); }
void copy_mood(const char *id, Mood &mood, const Place *self) { copy_control(id, mood, self, g_settings.has_indoor_mood ? &g_settings.indoor_mood : nullptr, &g_settings.mood, mood_of); }

void copy_colours(const char *id, Colours &colours, const Place *self) { copy_control(id, colours, self, (const Colours *)nullptr, (const Colours *)nullptr, colours_of); }

/* ----- Presets ----- */

void finish_presets() { g_presets_changed = true, g_save_presets = true; }

/* The list of presets. Returns the one that the player wants to rename, otherwise -1. */
int preset_list(const char *id, Colours &colours) {
    static int asked = -1; /* the first click on Delete only asks */
    int rename = -1;
    char name[64];
    if (ImGui::IsWindowAppearing()) asked = -1;
    if (!g_preset_count) ImGui::TextDisabled("No presets yet.");
    const float buttons = ImGui::CalcTextSize("Rename").x + ImGui::CalcTextSize("Really?").x + 4 * ImGui::GetStyle().FramePadding.x + 2 * ImGui::GetStyle().ItemSpacing.x;
    const float width = (WIDTH - LABELS) * g_scale - buttons;
    for (int i = 0; i < g_preset_count; i++) {
        ImGui::PushID(i);
        ImGui::AlignTextToFramePadding();
        if (ImGui::Selectable(g_presets[i].name[0] ? g_presets[i].name : "(no name)", false, 0, {width, 0})) colours = g_presets[i].colours, g_unsaved = true;
        snprintf(name, sizeof name, "%s.preset%d", id, i + 1);
        mark(name);
        ImGui::SameLine();
        if (ImGui::Button("Rename")) rename = i, ImGui::CloseCurrentPopup();
        snprintf(name, sizeof name, "%s.preset%d.rename", id, i + 1);
        mark(name);
        ImGui::SameLine();
        if (ImGui::Button(asked == i ? "Really?###delete" : "Delete###delete", {ImGui::CalcTextSize("Really?").x + 2 * ImGui::GetStyle().FramePadding.x, 0})) {
            if (asked == i) remove_preset(i), finish_presets(), asked = -1;
            else asked = i;
        }
        snprintf(name, sizeof name, "%s.preset%d.delete", id, i + 1);
        mark(name);
        ImGui::PopID();
    }
    return rename;
}

/* Loads and stores presets. A preset is saved at once, because it does not belong to the place that the player is changing. */
void presets_control(const char *id, Colours &colours) {
    static int naming = -1;
    static bool start_naming, named;
    char name[64];
    ImGui::PushID("presets");
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Presets");
    ImGui::SameLine(LABELS * g_scale);
    const ImVec2 half = {(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2, 0};
    if (ImGui::Button("Load...", half)) ImGui::OpenPopup("load");
    snprintf(name, sizeof name, "%s.load", id);
    mark(name);
    ImGui::SameLine();
    ImGui::BeginDisabled(g_preset_count == MAX_PRESETS);
    if (ImGui::Button("Save as preset", half) && add_preset(&colours)) naming = g_preset_count - 1, start_naming = true, finish_presets();
    snprintf(name, sizeof name, "%s.store", id);
    mark(name);
    ImGui::EndDisabled();
    ImGui::SetNextWindowSizeConstraints({0, 0}, {(float)g_size.cx, (float)g_size.cy * LEAST_POPUP});
    if (ImGui::BeginPopup("load")) {
        const int rename = preset_list(id, colours);
        if (rename >= 0) naming = rename, start_naming = true;
        ImGui::EndPopup();
    } else if (naming >= 0 && naming < g_preset_count) {
        Preset &preset = g_presets[naming];
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Name of the preset");
        ImGui::SameLine(LABELS * g_scale);
        ImGui::SetNextItemWidth(-1);
        if (start_naming) ImGui::SetKeyboardFocusHere();
        g_presets_changed |= ImGui::InputText("##preset", preset.name, sizeof preset.name, ImGuiInputTextFlags_AutoSelectAll);
        if (!start_naming && ImGui::IsItemDeactivated()) named = true, finish_presets();
        /* When a click ends the typing, the box stays until its end, because the buttons below would move away from the pointer. */
        if (named && !ImGui::IsMouseDown(0)) naming = -1, named = false;
        start_naming = false;
        snprintf(name, sizeof name, "%s.presetname", id);
        mark(name);
    }
    ImGui::PopID();
}

/* ----- The tabs ----- */

/* Two buttons for something that is on or off. Returns whether the choice has changed. */
bool switch_control(const char *label, const char *id, const char *on_label, const char *off_label, int &on) {
    const int before = on;
    char name[40];
    ImGui::PushID(id);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine(NARROW_LABELS * g_scale);
    const ImVec2 half = {(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2, 0};
    if (choice_button(on_label, before, ON, half)) on = 1;
    snprintf(name, sizeof name, "%s.on", id);
    mark(name);
    ImGui::SameLine();
    if (choice_button(off_label, !before, OFF, half)) on = 0;
    snprintf(name, sizeof name, "%s.off", id);
    mark(name);
    ImGui::PopID();
    if (on != before) g_unsaved = true;
    return on != before;
}

enum class Kind { Cutscene, Room, Building };

/* The first time, the own values of a cutscene start as those that are on the screen. */
void use_own_scene_mood(Place *place) {
    int on;
    if (!place->has_mood) place->mood = mood_in_use(place->cutscene, &on);
    place->has_mood = 1;
    place->choices[PART_FILTER] = CHOICE_OWN;
}

/* A place keeps its values when the player changes to another choice and back. */
void place_control(Kind kind, const char *title, const char *id, const char *same, const ImVec4 &colour) {
    char name[40];
    const Building *building = g_here.found ? &g_here.building : nullptr;
    const int room = kind == Kind::Room ? g_here.room : WHOLE_BUILDING;
    heading(title, colour);
    if (kind != Kind::Cutscene && !building) {
        ImGui::TextDisabled("You are outside, with no indoor lights nearby.");
        return;
    }
    ImGui::PushID(id);
    Place *place = kind == Kind::Cutscene ? find_cutscene(g_cutscene) : find_place(building, room);
    const auto need_place = [&] {
        if (!place) place = kind == Kind::Cutscene ? add_cutscene(g_cutscene) : add_place(building, room);
        return place != nullptr;
    };
    const auto choice_of = [&](Part part) { return place ? place->choices[part] : CHOICE_SAME; };
    const Building *picture_building = kind == Kind::Cutscene && !g_here.inside ? nullptr : building; /* the picture has no room when the player is outside */
    Choice lights = choice_of(PART_LIGHTS), filter = choice_of(PART_FILTER), colours = choice_of(PART_COLOURS);
    if (choice_control("Lights", id, same, "Off: game lights", lights) && need_place()) {
        g_unsaved = true;
        if (lights == CHOICE_OWN) use_own_strengths(place, building, g_here.room);
        else place->choices[PART_LIGHTS] = lights;
    } else if (lights == CHOICE_OWN && place) {
        strengths_control(id, place->strengths);
        copy_strengths(id, place->strengths, place);
    }
    if (g_has_filter) {
        ImGui::Dummy({0, 3 * g_scale});
        const Place *scene = g_cutscene_plays ? find_cutscene(g_cutscene) : nullptr;
        if (kind != Kind::Cutscene && !g_here.inside) ImGui::TextDisabled("You are outside. You see these changes when you go in.");
        else if (kind != Kind::Cutscene && g_cutscene_plays && !(scene && scene->choices[PART_FILTER] == CHOICE_BUILDING))
            ImGui::TextDisabled("This cutscene does not use this filter, see the Cutscene tab.");
        snprintf(name, sizeof name, "%s.filter", id);
        const bool changed = kind == Kind::Cutscene ? choice_control("Filter", name, "Default", "Off", filter, "Same as building") : choice_control("Filter", name, same, "Off", filter);
        if (changed && need_place()) {
            g_unsaved = true;
            if (filter == CHOICE_OWN && kind == Kind::Cutscene) use_own_scene_mood(place);
            else if (filter == CHOICE_OWN) use_own_mood(place, building, g_here.room);
            else place->choices[PART_FILTER] = filter;
        } else if (filter == CHOICE_OWN && place) {
            mood_control(name, place->mood);
            copy_mood(name, place->mood, place);
        }
    }
    if (g_has_colours) {
        ImGui::Dummy({0, 3 * g_scale});
        snprintf(name, sizeof name, "%s.colours", id);
        bool changed;
        if (kind == Kind::Building) { /* all indoors have no colours that a building could take over */
            int on = colours == CHOICE_OWN;
            changed = switch_control("Colours", name, "Own values", "Off", on);
            if (changed) colours = on ? CHOICE_OWN : CHOICE_SAME;
        } else changed = choice_control("Colours", name, same, "Off", colours);
        if (changed && need_place()) {
            g_unsaved = true;
            if (colours == CHOICE_OWN) use_own_colours(place, picture_building, g_here.room);
            else place->choices[PART_COLOURS] = colours;
        } else if (colours == CHOICE_OWN && place) {
            colours_control(name, place->colours);
            copy_colours(name, place->colours, place);
            presets_control(name, place->colours);
        }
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

void indoors_control() {
    heading("Every room and building without a choice of its own", ELSEWHERE);
    switch_control("Lights", "general", "Our values", "Off: game lights", g_settings.general_enabled);
    if (g_settings.general_enabled) {
        strengths_control("general", g_settings.general);
        copy_strengths("general", g_settings.general, nullptr);
    }
    if (!g_has_filter) return;
    ImGui::Dummy({0, 3 * g_scale});
    Choice filter = g_settings.indoor_filter;
    if (choice_control("Filter", "indoors", "Same as outside", "Off", filter)) {
        g_unsaved = true;
        if (filter == CHOICE_OWN) use_own_indoor_mood();
        else g_settings.indoor_filter = filter;
    } else if (filter == CHOICE_OWN) {
        mood_control("indoors", g_settings.indoor_mood);
        copy_mood("indoors", g_settings.indoor_mood, nullptr);
    }
}

void outside_control() {
    heading("Outside", FILTER);
    switch_control("Filter", "filter", "On", "Off", g_settings.filter_enabled);
    if (!g_settings.filter_enabled) return;
    mood_control("filter", g_settings.mood);
    copy_mood("filter", g_settings.mood, nullptr);
}

const char *kind_of(const Place *place, const char *otherwise) { return !place ? otherwise : place->cutscene[0] ? "this cutscene" : place->room == WHOLE_BUILDING ? "this building" : "this room"; }

/* Says which tab has the values that are in use now. */
void in_use() {
    const char *cutscene = g_cutscene_plays ? g_cutscene : "";
    const Building *building = g_here.found && (g_here.inside || g_here.distance < OUTSIDE_DISTANCE) ? &g_here.building : nullptr;
    const Building *filter_building = g_here.inside ? &g_here.building : nullptr;
    const char *lights = kind_of(place_for(PART_LIGHTS, cutscene, building, g_here.room), "all indoors");
    if (!g_has_filter) ImGui::TextDisabled("In use here: the lights of %s", lights);
    else {
        int inside;
        const Place *filter = filter_in_use(cutscene, &inside);
        const char *otherwise = inside && g_settings.indoor_filter != CHOICE_SAME ? "all indoors" : "outside";
        ImGui::TextDisabled("In use here: the lights of %s, the filter of %s", lights, kind_of(filter, otherwise));
        const Place *colours = place_for(PART_COLOURS, cutscene, filter_building, g_here.room);
        if (colours && colours->choices[PART_COLOURS] == CHOICE_OWN) ImGui::TextDisabled("and the colours of %s", kind_of(colours, ""));
    }
}

void tabs() {
    char title[96];
    if (!ImGui::BeginTabBar("tabs")) return;
    const auto tab = [](const char *label, const char *id, bool select, auto content) {
        const bool open = ImGui::BeginTabItem(label, nullptr, select ? ImGuiTabItemFlags_SetSelected : 0);
        mark(id);
        if (!open) return;
        in_use();
        content();
        ImGui::EndTabItem();
    };
    const bool show_cutscene = g_show_cutscene;
    g_show_cutscene = false;
    if (g_cutscene[0]) {
        tab("Cutscene", "tab.cutscene", show_cutscene, [&] {
            snprintf(title, sizeof title, g_cutscene_plays ? "Cutscene %s" : "Cutscene %s, which has ended", g_cutscene);
            place_control(Kind::Cutscene, title, "cutscene", "Same as the place", CUTSCENE);
        });
    }
    tab("Room", "tab.room", false, [&] {
        snprintf(title, sizeof title, g_here.found ? "%s: %d fill lights, %d lamps" : "%s", g_here.inside ? "This room" : "Closest room", g_here.room_fills, g_here.room_lamps);
        place_control(Kind::Room, title, "room", "Same as building", ROOM);
    });
    tab("Building", "tab.building", false, [&] {
        snprintf(title, sizeof title, g_here.found ? "%s: %d fill lights, %d lamps" : "%s", g_here.inside ? "This building" : "Closest building", g_here.building_fills, g_here.building_lamps);
        place_control(Kind::Building, title, "building", "Same as all indoors", BUILDING);
    });
    tab("All indoors", "tab.indoors", false, indoors_control);
    if (g_has_filter) tab("Outside", "tab.outside", false, outside_control);
    ImGui::EndTabBar();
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

enum class Command { None, Save, Cancel };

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
    tabs();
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
    if (choice_button("Cancel", g_unsaved, OFF, button)) command = Command::Cancel;
    mark("cancel");
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Close", button)) g_close = true;
    mark("close");
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(g_unsaved ? FILL : ON, g_unsaved ? "Not saved yet" : "Saved");
    ImGui::TextDisabled("Drag a value, or right-click it and type. Enter saves, Esc closes.\nCancel goes back to what you saved last.");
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
    style.Colors[ImGuiCol_Tab] = {0.18f, 0.20f, 0.24f, 1};
    style.Colors[ImGuiCol_TabSelected] = {0.26f, 0.52f, 0.90f, 1};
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
    if (g_save_presets) save_presets(), g_presets_changed = g_save_presets = false;
    if (command == Command::Save) save_settings();
    if (command == Command::Cancel) undo_changes();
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

/* Whether we keep the key from the game. That is every key, because Enter for example skips a cutscene. The exceptions are
 * Shift, Ctrl, Alt, Windows and combinations with Alt, and F1 to F12, with which other mods for example pause the game. */
bool is_kept(DWORD key) {
    if ((key >= VK_LSHIFT && key <= VK_RMENU) || key == VK_LWIN || key == VK_RWIN || GetAsyncKeyState(VK_MENU) < 0) return false;
    return key == (DWORD)g_settings.menu_key || key < VK_F1 || key > VK_F12;
}

/* What a key does in the panel */
void press_key(DWORD key, DWORD scan_code, bool shift) {
    ImGuiIO &io = ImGui::GetIO();
    if (key == VK_ESCAPE || key == (DWORD)g_settings.menu_key) {
        g_close = true;
        return;
    }
    if ((key == VK_RETURN && !io.WantTextInput) || (key == 'S' && GetAsyncKeyState(VK_CONTROL) < 0)) {
        g_save = true;
        return;
    }
    if (!io.WantTextInput) return;
    if (panel_key(key) != ImGuiKey_None) {
        io.AddKeyEvent(panel_key(key), true);
        return;
    }
    BYTE state[256] = {};
    WCHAR text[8];
    if (shift) state[VK_SHIFT] = 0x80;
    if (GetKeyState(VK_CAPITAL) & 1) state[VK_CAPITAL] = 1;
    const int count = ToUnicodeEx(key, scan_code, state, text, 8, 4, GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), nullptr)));
    for (int i = 0; i < count; i++)
        if (text[i] >= 32 && text[i] < 127) io.AddInputCharacterUTF16(text[i]); /* the .ini file is not Unicode */
}

/* The keyboard hook has a thread of its own, which does nothing else. Windows passes a key to the game when a hook does not answer
 * in time, and later removes the hook without a message. Drawing or saving can take too long for that. So the hook only decides
 * whether we keep a key, and sends it to the window of the panel. */
bool g_taken[256]; /* keys that we keep from the game until they are released. Only the thread of the keyboard uses this */

LRESULT CALLBACK keyboard(int code, WPARAM message, LPARAM data) {
    const KBDLLHOOKSTRUCT &event = *(const KBDLLHOOKSTRUCT *)data;
    if (code == HC_ACTION && event.vkCode < 256) {
        const bool up = message == WM_KEYUP || message == WM_SYSKEYUP, open = g_panel_open && game_has_focus();
        bool &taken = g_taken[event.vkCode];
        const bool keep = taken || (!up && open && event.scanCode && is_kept(event.vkCode)); /* a key that is still down after closing stays ours */
        taken = keep && !up;
        if (keep) {
            if (open || up) PostMessageA(g_window, MESSAGE_KEY, event.vkCode, (LPARAM)(event.scanCode << 2 | (GetAsyncKeyState(VK_SHIFT) < 0) << 1 | up));
            return 1;
        }
    }
    return CallNextHookEx(nullptr, code, message, data);
}

DWORD WINAPI keyboard_thread(void *) {
    HHOOK hook = nullptr;
    MSG message;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); /* the game can use all processors */
    SetTimer(nullptr, 0, 100, nullptr);
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        bool any_taken = false;
        for (const bool taken : g_taken) any_taken |= taken;
        if (message.message == MESSAGE_HOOK && hook) UnhookWindowsHookEx(hook), hook = nullptr;
        if (g_panel_open && !hook) hook = SetWindowsHookExA(WH_KEYBOARD_LL, keyboard, GetModuleHandleA(nullptr), 0);
        if (!g_panel_open && !any_taken && hook) UnhookWindowsHookEx(hook), hook = nullptr;
    }
    return 0;
}

/* While the hook works, Windows does not know that a key is down which we keep. When it does, the hook is gone, so we set it again,
 * and Escape closes the panel in any case. */
void check_keyboard() {
    static DWORD last;
    if (!CONTROL_POINTER || !game_has_focus()) return;
    if (GetAsyncKeyState(VK_ESCAPE) < 0) g_close = true;
    if (GetTickCount() - last < 1000) return;
    for (int key = VK_BACK; key <= 'Z'; key++) {
        if (key == VK_SHIFT || key == VK_CONTROL || key == VK_MENU || key == VK_CAPITAL || GetAsyncKeyState(key) >= 0 || !is_kept((DWORD)key)) continue;
        last = GetTickCount();
        PostThreadMessageA(g_keyboard_thread, MESSAGE_HOOK, 0, 0);
        log_line("The game received a key while the panel was open. We set the keyboard hook again.");
        return;
    }
}

LRESULT CALLBACK window_message(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    /* On the desktop of the test, the real pointer is never above the panel. */
    if (!CONTROL_POINTER && message == WM_MOUSELEAVE) return 0;
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(window, message, wparam, lparam)) return 1;
    if (message == MESSAGE_KEY) {
        const DWORD key = (DWORD)wparam;
        if (!(lparam & 1)) press_key(key, (DWORD)lparam >> 2, lparam & 2);
        else if (panel_key(key) != ImGuiKey_None) ImGui::GetIO().AddKeyEvent(panel_key(key), false);
        return 0;
    }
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
    const Place *place = here.found && here.distance < OUTSIDE_DISTANCE ? place_for(PART_LIGHTS, "", &here.building, here.room) : nullptr;
    const bool on = place ? place->choices[PART_LIGHTS] == CHOICE_OWN : g_settings.general_enabled;
    g_people_here = !on ? 1.0f : place ? place->strengths.people : g_settings.general.people;
    /* Typing or dragging belongs to the place in which it started. */
    /* When the game adds no lights, for example in its own menu, we keep the last place. */
    const bool busy = g_panel_open && ImGui::IsAnyItemActive();
    if (here.found && !busy) g_here = here;
    /* The tab of a cutscene stays while the panel is open, so that the player can finish the changes after its end. */
    g_cutscene_plays = here.cutscene[0] && (!busy || !strcmp(here.cutscene, g_cutscene));
    if (g_cutscene_plays && strcmp(here.cutscene, g_cutscene)) strcpy(g_cutscene, here.cutscene), g_show_cutscene = true;
    if (!here.cutscene[0] && !g_panel_open) g_cutscene[0] = 0;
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
    if (!g_keyboard_thread) CloseHandle(CreateThread(nullptr, 0, keyboard_thread, nullptr, 0, &g_keyboard_thread));
    else PostThreadMessageA(g_keyboard_thread, MESSAGE_HOOK, 0, 0);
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
    if (g_presets_changed) save_presets(), g_presets_changed = false;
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
    check_keyboard();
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
    if (!is_kept((DWORD)key)) return 0;
    PostMessageA(g_window, MESSAGE_KEY, (WPARAM)key, (LPARAM)(MapVirtualKeyA((UINT)key, MAPVK_VK_TO_VSC) << 2));
    PostMessageA(g_window, MESSAGE_KEY, (WPARAM)key, 1);
    return 1;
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
