/* Loads the add-on into a stand-in for GTAIV.exe and checks the strength of the lights that arrive.
 * Copyright (C) 2026 João Ricardo Lourenço. GNU General Public License, version 3, see the file LICENSE. */
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INI "build/test_panel.ini"
#define CAMERA_POSITION 0x80
__attribute__((section(".game"), used)) static uint8_t g_space[0x1800000];
static int g_failures;
static float g_arrived;
typedef void *(__cdecl *AddLight)(int, int, int, const float *, const float *, const float *, const float *, float, int, int, float, float, float, float, float, int, int, int);
static AddLight g_add;

static void check(const char *name, int ok) { printf("%s %s\n", ok ? "ok  " : "FAIL", name); g_failures += !ok; }
static void *__cdecl arrived(int a, int type, int c, const float *d, const float *e, const float *f, const float *g, float intensity, int i, int j, float radius, float l, float m, float n, float o, int interior, int room, int r) {
    (void)c, (void)d, (void)e, (void)f, (void)g, (void)i, (void)j, (void)l, (void)m, (void)n, (void)o, (void)interior, (void)room;
    g_arrived = a == 11 && r == 77 && radius == 5.0f && type >= 0 ? intensity : -1; /* the other values must arrive unchanged */
    return (void *)0x1234;
}
static int light(int type, int interior, int room, float wanted) {
    static const float zero[4];
    g_arrived = -2;
    void *result = g_add(11, type, 0x21, zero, zero, zero, zero, 10.0f, 1, 2, 5.0f, 0, 0, 0, 0, interior, room, 77);
    return result == (void *)0x1234 && fabsf(g_arrived - wanted) < 1e-3f;
}
static int g_mouse;
static void read_mouse(uint8_t *base, int ignore) {
    void *function = base + 0x29F0C7;
    __asm__ volatile("movb %b0, %%cl; calll *%1" : : "q"(ignore), "r"(function) : "ecx", "memory", "cc");
}

/* The keyboard of the game: two states, and the number of the newest one */
static uint8_t g_keys[256];
static void read_keys(void) {
    int32_t *newest = (void *)((uint8_t *)GetModuleHandleA(NULL) + 0x14B7DA0);
    *newest ^= 1;
    memcpy((uint8_t *)GetModuleHandleA(NULL) + 0x14B7A90 + *newest * 256, g_keys, 256);
}
static int game_sees(int key) {
    uint8_t *base = (uint8_t *)GetModuleHandleA(NULL);
    ((void (*)(void))(void *)(base + 0x29F0D1))();
    return base[0x14B7A90 + *(int32_t *)(void *)(base + 0x14B7DA0) * 256 + key] == 0x80;
}

static HWND g_window;
static void (*panel_open)(int);
static int (*panel_item)(const char *, RECT *);
static void (*panel_type)(const char *);
static void drag(const char *item, int distance);
/* Changes to the tab that contains the control, when another one is open. */
static void show_tab(const char *item) {
    static const struct { const char *start, *tab; } tabs[] = {{"cutscene.", "tab.cutscene"}, {"room.", "tab.room"}, {"building.", "tab.building"}, {"general.", "tab.indoors"}, {"indoors.", "tab.indoors"}, {"filter.", "tab.outside"}};
    RECT area;
    if (panel_item(item, &area)) return;
    for (int i = 0; i < 6; i++)
        if (!strncmp(item, tabs[i].start, strlen(tabs[i].start))) drag(tabs[i].tab, 0);
    Sleep(80);
}
static void drag(const char *item, int distance) {
    RECT area;
    if (strncmp(item, "tab.", 4)) show_tab(item);
    if (!panel_item(item, &area)) { check(item, 0); return; }
    const int x = (area.left + area.right) / 2, y = (area.top + area.bottom) / 2;
    PostMessageA(g_window, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
    Sleep(60);
    PostMessageA(g_window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
    Sleep(60);
    for (int i = 1; i <= abs(distance) / 10; i++) {
        PostMessageA(g_window, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x + (distance < 0 ? -10 : 10) * i, y));
        Sleep(40);
    }
    PostMessageA(g_window, WM_LBUTTONUP, 0, MAKELPARAM(x + distance, y));
    Sleep(60);
}
static void click(const char *item) { drag(item, 0); }
static void right_click(const char *item) {
    RECT area;
    show_tab(item);
    if (!panel_item(item, &area)) { check(item, 0); return; }
    const LPARAM at = MAKELPARAM((area.left + area.right) / 2, (area.top + area.bottom) / 2);
    PostMessageA(g_window, WM_MOUSEMOVE, 0, at);
    Sleep(60);
    PostMessageA(g_window, WM_RBUTTONDOWN, MK_RBUTTON, at);
    Sleep(60);
    PostMessageA(g_window, WM_RBUTTONUP, 0, at);
    Sleep(60);
}
/* The value at the pointer when we press in the middle of a bar and move by `distance` pixels */
static float at_pointer(const char *item, int distance, float strongest) {
    RECT area;
    if (!panel_item(item, &area)) return -1;
    const float width = (float)(area.right - area.left) * (1 - 18.0f / 323); /* the pointer cannot reach the ends */
    return strongest * powf(fmaxf(0, fminf(1, 0.5f + (float)distance / width)), log2f(strongest));
}

/* Start this program again on a desktop of its own, so that the panel does not appear on the screen. */
static int run_on_other_desktop(const char *part) {
    char path[MAX_PATH], name[] = "IndoorLightsTest", command[64];
    snprintf(command, sizeof command, "test on-other-desktop %s", part);
    STARTUPINFOA start = {.cb = sizeof start, .lpDesktop = name, .dwFlags = STARTF_USESTDHANDLES, .hStdInput = GetStdHandle(STD_INPUT_HANDLE), .hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE), .hStdError = GetStdHandle(STD_ERROR_HANDLE)};
    PROCESS_INFORMATION process;
    DWORD result = 3;
    HDESK desktop = CreateDesktopA(name, NULL, NULL, 0, GENERIC_ALL, NULL);
    GetModuleFileNameA(NULL, path, sizeof path);
    if (!desktop || !CreateProcessA(path, command, NULL, NULL, TRUE, 0, NULL, NULL, &start, &process)) return 3;
    if (WaitForSingleObject(process.hProcess, 180000)) TerminateProcess(process.hProcess, 4);
    GetExitCodeProcess(process.hProcess, &result);
    CloseDesktop(desktop);
    return (int)result;
}

static void write_ini(const char *text) { FILE *f = fopen(INI, "w"); fputs(text, f); fclose(f); }

int main(int argc, char **argv) {
    /* "test_indoor_lights.exe presets" checks only the presets, which takes a few seconds. */
    if (argc < 2 || strcmp(argv[1], "on-other-desktop")) return run_on_other_desktop(argc < 2 ? "" : argv[1]);
    const int only_presets = argc > 2 && !strcmp(argv[2], "presets");
    setvbuf(stdout, NULL, _IONBF, 0);
    /* The panel uses the pixels of the screen. Without this, Windows would convert the positions of our mouse messages. */
    HANDLE(WINAPI * set_awareness)(HANDLE) = (void *)GetProcAddress(GetModuleHandleA("user32.dll"), "SetThreadDpiAwarenessContext");
    if (set_awareness) set_awareness((HANDLE)-4);
    uint8_t *base = (uint8_t *)GetModuleHandleA(NULL);
    static uint8_t objects[100 * 0x160], flags[100], model_a[0x40], model_b[0x40], *models[4] = {NULL, model_a, model_b, NULL};
    static struct { uint8_t *objects, *flags; int size, entry; } pool = {objects, flags, 100, 0x160}, *pool_pointer = &pool;
    static const uint8_t code[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x8B, 0xE5, 0x5D, 0xE9}; /* the start of the function; then mov esp, ebp; pop ebp; jmp arrived */
    static const uint8_t model_code[] = {0x0F, 0xB7, 0x46, 0x46, 0x8B, 0x3C, 0x85};
    DWORD old;
    if (base != (uint8_t *)0x400000) { puts("wrong layout"); return 2; }
    VirtualProtect(g_space, sizeof g_space, PAGE_EXECUTE_READWRITE, &old);
    uint8_t *function = base + 0x6BCCD0;
    memcpy(function, code, sizeof code);
    int32_t offset = (int32_t)((uint8_t *)arrived - (function + sizeof code + 4));
    memcpy(function + sizeof code, &offset, 4);
    void *address = base + 0xEFB214, *list = models;
    memcpy(base + 0x60B092, &address, 4);
    memcpy(address, &pool_pointer, 4);
    memcpy(base + 0x4DCDAE, model_code, sizeof model_code);
    memcpy(base + 0x4DCDAE + sizeof model_code, &list, 4);
    g_add = (AddLight)function;

    /* The code for a cutscene light: push ebp; mov ebp, esp; push esi; mov esi, [ebp+12]; movss xmm0, [ebp+8]; pop esi; pop ebp; ret */
    static const uint8_t cutscene_code[] = {0x55, 0x8B, 0xEC, 0x56, 0x8B, 0x75, 0x0C, 0xF3, 0x0F, 0x10, 0x45, 0x08, 0x5E, 0x5D, 0xC3};
    static char section[0x100];
    static uint8_t viewport[0x100];
    void *sections = base + 0xE93E58, *section_pointer = section, *viewport_pointer = viewport;
    const int current = 1;
    memcpy(base + 0x5CA86A - 7, cutscene_code, sizeof cutscene_code);
    memcpy(base + 0x5CA86A + 0x1A, &sections, 4);
    memcpy(base + 0xE94730, &current, 4);
    memcpy(base + 0xE93E58 + 4 * current, &section_pointer, 4);
    memcpy(base + 0xD8D7F0 + 0x10, &viewport_pointer, 4);
    /* The name and the state of the cutscene, and the code from which the add-on knows them */
    int32_t *cutscene_state = (void *)(base + 0xE9475C);
    char *cutscene_name = (char *)base + 0xE95764;
    memcpy(base + 0x5C37D0, "\x83\x3D", 2), memcpy(base + 0x5C37D2, &cutscene_state, 4);
    base[0x5C9213] = 0x68, memcpy(base + 0x5C9214, &cutscene_name, 4);
    uint8_t mouse_code[0x4C] = {0x84, 0xC9, 0x74, 0x3D, 0xC7, 0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0xC3};
    static const uint8_t mouse_end[] = {0xC7, 0x05, 0, 0, 0, 0, 1, 0, 0, 0, 0xC3};
    void *mouse_pointer = &g_mouse;
    memcpy(mouse_code + 0x41, mouse_end, sizeof mouse_end);
    memcpy(mouse_code + 6, &mouse_pointer, 4), memcpy(mouse_code + 0x43, &mouse_pointer, 4);
    memcpy(base + 0x29DB90, mouse_code, sizeof mouse_code);
    static const uint8_t mouse_call[] = {0xE8, 0xC4, 0xEA, 0xFF, 0xFF, 0xC3};
    memcpy(base + 0x29F0C7, mouse_call, sizeof mouse_call);
    void *newest = base + 0x14B7DA0, *states = base + 0x14B7A90;
    base[0x29F0D1] = 0xE8, offset = 0x29EAE0 - 0x29F0D6, memcpy(base + 0x29F0D2, &offset, 4), base[0x29F0D6] = 0xC3;
    base[0x29EAE0] = 0xE9, offset = (int32_t)((uint8_t *)read_keys - (base + 0x29EAE5)), memcpy(base + 0x29EAE1, &offset, 4);
    memcpy(base + 0x29EB73, "\x89\x15", 2), memcpy(base + 0x29EB75, &newest, 4), memcpy(base + 0x29EB79, "\xC6\x80", 2), memcpy(base + 0x29EB7B, &states, 4);
    /* The player: list of players -> player -> person -> interior and room */
    static uint8_t player[0x600], person[0x100];
    void *player_pointer = player, *person_pointer = person, *players = base + 0xDA8808, *interior;
    memcpy(base + 0x53FBE9, "\x8B\x04\x85", 3), memcpy(base + 0x53FBEC, &players, 4), memcpy(base + 0x7A720A, "\x8B\x88\xB0\x00\x00\x00", 6);
    memcpy(players, &player_pointer, 4), memcpy(player + 0x598, &person_pointer, 4);
    void(__cdecl * cutscene_light)(float, uint32_t) = (void *)(base + 0x5CA86A - 7);

    const uint32_t name_a = 0x43520D82, name_b = 0xFD01E30B;
    memcpy(model_a + 0x3C, &name_a, 4);
    memcpy(model_b + 0x3C, &name_b, 4);
    memset(flags, 0x80, sizeof flags);
    static const struct { int slot, reuse, model; float position[3]; } interiors[] = {{70, 5, 1, {870.55f, -14.22f, 27.42f}}, {71, 3, 1, {100, 200, 5}}, {48, 6, 2, {1315.59f, -848.55f, 14.97f}}};
    for (int i = 0; i < 3; i++) {
        flags[interiors[i].slot] = (uint8_t)interiors[i].reuse;
        memcpy(objects + interiors[i].slot * 0x160 + 0x10, interiors[i].position, 12);
        *(int16_t *)(objects + interiors[i].slot * 0x160 + 0x2E) = (int16_t)interiors[i].model;
    }
    enum { FLAT = 70 << 8 | 5, OTHER = 71 << 8 | 3, MANSION = 48 << 8 | 6, POINT = 0, SPOT = 2, OUTSIDE = -1 };
    write_ini("[General]\nEnabled=1\nFill=0.03\nLamps=0.06\n[Place1]\nModel=0x43520D82\nX=870.55\nY=-14.22\nZ=27.42\nRoom=-1\nFill=0.15\nLamps=0.06\n"
              "[Place3]\nModel=0x43520D82\nX=870.55\nY=-14.22\nZ=27.42\nRoom=2\nFill=0.5\n");

    check("the stand-in works without the add-on", light(POINT, FLAT, 1, 10.0f));
    HMODULE addon = LoadLibraryA("build/test_panel.asi");
    check("the add-on loads", addon != NULL && function[0] == 0xE9);
    if (!addon) return 1;
    check("lights outside do not change", light(POINT, OUTSIDE, -1, 10.0f) && light(SPOT, OUTSIDE, 63, 10.0f));
    check("the general values", light(POINT, MANSION, 1, 0.3f) && light(SPOT, MANSION, 1, 0.6f));
    check("the values of a building", light(POINT, FLAT, 1, 1.5f) && light(SPOT, FLAT, 1, 0.6f));
    check("the values of a room, and the general lamps when they are left out", light(POINT, FLAT, 2, 5.0f) && light(SPOT, FLAT, 2, 0.6f));
    check("the same model at another place", light(POINT, OTHER, 1, 0.3f));
    check("an interior number that is no longer valid", light(POINT, 70 << 8 | 4, 1, 0.3f) && light(POINT, 5000 << 8, 1, 0.3f));
    Sleep(600);
    write_ini("[General]\nEnabled=1\nFill=1\nLamps=1\n[Place1]\nModel=4244759307\nX=1315.59\nY=-848.55\nZ=14.97\nFill=0.112\nLamps=0.169\n");
    Sleep(600);
    check("changes in the file apply at once", light(POINT, MANSION, 3, 1.12f) && light(SPOT, MANSION, 1, 1.69f) && light(POINT, FLAT, 1, 10.0f));
    Sleep(600);
    write_ini("[General]\nEnabled=0\nFill=0.1\nLamps=0.1\n");
    Sleep(600);
    check("off", light(POINT, FLAT, 1, 10.0f) && light(SPOT, MANSION, 1, 10.0f));

    write_ini("[General]\nFill=1\nLamps=1\nCutsceneCharacterLights=0.5\n");
    Sleep(600);
    light(POINT, OUTSIDE, -1, 0);
    Sleep(600); /* the add-on looks around four times a second */
    strcpy(section + 0x20 + 4, "RimFau_0");
    strcpy(section + 0x60 + 4, "env_rim_0");
    cutscene_light(1.0f, 0x20);
    check("a cutscene light on a person", light(SPOT, OUTSIDE, -1, 5.0f));
    check("the next light is not one", light(SPOT, OUTSIDE, -1, 10.0f));
    cutscene_light(1.0f, 0x60);
    check("a cutscene light on the room", light(SPOT, OUTSIDE, -1, 10.0f));

    /* The mouse of the game. The stand-in has this code: test cl, cl; je +3Dh; mov dword ptr [g_mouse], 0; ret, and at +41h: mov dword ptr [g_mouse], 1; ret */
    volatile LONG *panel_open_flag = (void *)GetProcAddress(addon, "g_panel_open");
    read_mouse(base, 0);
    check("the game reads the mouse while the panel is closed", g_mouse == 1);

    /* The panel, on a desktop that nobody sees. We use it with mouse messages, as a person would. */
    static const float zero[4], near_camera[4] = {1, 0, 0, 0}, far_away[4] = {50, 0, 0, 0};
    panel_open = (void *)GetProcAddress(addon, "panel_open");
    panel_item = (void *)GetProcAddress(addon, "panel_item");
    panel_type = (void *)GetProcAddress(addon, "panel_type");
    void (*panel_picture)(const char *) = (void *)GetProcAddress(addon, "panel_picture");
    char saved[48];
#define FRAMES(count) for (int n = 0; n < (count); n++) { g_add(11, POINT, 0, zero, zero, near_camera, zero, 10, 1, 2, 5, 0, 0, 0, 0, FLAT, 2, 77); g_add(11, SPOT, 0, zero, zero, far_away, zero, 10, 1, 2, 5, 0, 0, 0, 0, MANSION, 1, 77); Sleep(20); }
#define SAVED(section, key) (GetPrivateProfileStringA(section, key, "-", saved, sizeof saved, ".\\" INI), saved)
    RECT area;
    if (only_presets) goto presets;
    panel_open(1);
    FRAMES(60);
    g_window = FindWindowA("AppRecipes.IndoorLights", NULL);
    check("the panel opens", g_window && IsWindowVisible(g_window) && *panel_open_flag == 1 && panel_item("room.own", &area));
    read_mouse(base, 0);
    check("the mouse does nothing in the game while the panel is open", g_mouse == 0);
    panel_picture("build/panel-1.ppm");
    click("room.own");
    FRAMES(20);
    static const int distances[] = {60, 140, -100, -190};
    int follows = 1;
    for (int i = 0; i < 4; i++) {
        const float wanted = at_pointer("room.fill", distances[i], 100);
        drag("room.fill", distances[i]);
        FRAMES(5);
        light(POINT, FLAT, 2, 0);
        printf("     pointer %d pixels from the middle: %.3f, wanted %.3f\n", distances[i], g_arrived / 10, wanted);
        follows &= fabsf(g_arrived / 10 - wanted) < 0.03f + 0.06f * wanted;
    }
    check("the bar ends at the pointer", follows);
    check("dragging changes only this room", light(POINT, FLAT, 1, 10.0f));
    drag("room.fill", 450);
    FRAMES(5);
    check("the bar reaches 100", light(POINT, FLAT, 2, 1000.0f));
    right_click("room.fill");
    FRAMES(5);
    panel_type("0.123");
    FRAMES(5);
    click("room.name"); /* leaves the box */
    FRAMES(5);
    check("right-click and type a number", light(POINT, FLAT, 2, 1.23f) && light(SPOT, FLAT, 2, 10.0f));
    click("room.name");
    FRAMES(5);
    panel_type("Test room");
    FRAMES(5);
    click("building.own");
    FRAMES(20);
    panel_picture("build/panel-2.ppm");
    check("nothing is saved before Save", !strcmp(SAVED("Place1", "Fill"), "-"));
    click("save");
    FRAMES(10);
    check("Save writes the values and the name", !strcmp(SAVED("Place1", "Fill"), "0.123") && !strcmp(SAVED("Place1", "Name"), "Test room") && !strcmp(SAVED("Place2", "Room"), "-1"));
    int (*panel_press)(int) = (void *)GetProcAddress(addon, "panel_press");
    check("the game gets no keys, except F6 for example", panel_press('W') && panel_press(VK_SPACE) && !panel_press(VK_F6));
    click("room.off");
    FRAMES(30);
    cutscene_light(1.0f, 0x20);
    check("this room is off, also for the lights on people", light(SPOT, OUTSIDE, -1, 10.0f) && light(POINT, FLAT, 2, 10.0f));
    panel_picture("build/panel-3.ppm");
    click("cancel");
    FRAMES(30);
    cutscene_light(1.0f, 0x20);
    check("Cancel goes back to the saved values", light(SPOT, OUTSIDE, -1, 5.0f) && light(POINT, FLAT, 2, 1.23f));
    click("building.inherit");
    FRAMES(5);
    click("save");
    FRAMES(10);
    check("a place without a choice keeps its values in the file", !strcmp(SAVED("Place2", "Enabled"), "2") && !strcmp(SAVED("Place2", "Fill"), "1") && !strcmp(SAVED("Place1", "Fill"), "0.123"));
    check("values that nobody has chosen are not in the file", !strcmp(SAVED("Place2", "Darkness"), "-") && !strcmp(SAVED("General", "Format"), "2"));
    click("room.off");
    FRAMES(5);
    const int room_off = light(POINT, FLAT, 2, 10.0f);
    click("room.inherit");
    FRAMES(5);
    const int room_same = light(POINT, FLAT, 2, 10.0f);
    click("tab.indoors");
    FRAMES(5);
    click("room.own");
    FRAMES(5);
    check("other choices and tabs do not remove unsaved values", room_off && room_same && light(POINT, FLAT, 2, 1.23f));
    click("cancel");
    FRAMES(5);
    /* The filter, as the ray tracing mod asks for it. Place1 is room 2 of the flat. Its section has no value for the filter yet. */
    int (*mood_filter)(float *, float *) = (void *)GetProcAddress(addon, "mood_filter");
    float dark, orange;
#define ENTER(slot, number) (interior = objects + (slot) * 0x160, room_number = (number), memcpy(person + 0xB0, &interior, 4), memcpy(person + 0xB8, &room_number, 4))
#define LEAVE() memset(person + 0xB0, 0, 12)
    int room_number;
    WritePrivateProfileStringA("Place1", "Filter", NULL, ".\\" INI);
    FRAMES(40); /* the add-on looks at the file when the game adds lights */
    /* Lights on people: a building with its own value does not follow the general one. */
    ENTER(48, 1);
    FRAMES(40);
    click("building.own");
    FRAMES(15);
    drag("building.people", -200);
    drag("general.people", 300);
    FRAMES(30);
    cutscene_light(1.0f, 0x20);
    light(SPOT, OUTSIDE, -1, 0);
    check("a building has its own value for the lights on people", g_arrived < 6.0f);
    ENTER(70, 1);
    FRAMES(40);
    cutscene_light(1.0f, 0x20);
    light(SPOT, OUTSIDE, -1, 0);
    check("elsewhere the general one", g_arrived > 11.0f);
    click("cancel");
    FRAMES(20);
    LEAVE();
    check("outside, the filter is on with the general values", mood_filter(&dark, &orange) == 1 && fabsf(dark - 0.55f) < 1e-4f && fabsf(orange - 1) < 1e-4f);
    FRAMES(5);
    click("filter.pause");
    FRAMES(5);
    const int paused = mood_filter(&dark, &orange) == 0;
    click("filter.pause");
    FRAMES(5);
    check("one button switches the filter off everywhere, and on again", paused && mood_filter(&dark, &orange) == 1);
    ENTER(70, 2);
    check("off in a room that was set up before the filter", mood_filter(&dark, &orange) == 0);
    ENTER(70, 1);
    check("off in all indoors unless the player switches it on", mood_filter(&dark, &orange) == 0);
    FRAMES(40);
    click("indoors.inherit");
    FRAMES(10);
    check("on in another room when all indoors are like outside", mood_filter(&dark, &orange) == 1);
    ENTER(48, 1);
    check("on in another building", mood_filter(&dark, &orange) == 1);
    FRAMES(40);
    show_tab("building.filter.own");
    check("the panel follows the player and not the closest light", panel_item("building.filter.own", &area));
    click("building.filter.own");
    FRAMES(15);
    drag("building.filter.Darkness", -100);
    drag("building.filter.Orange", 150);
    FRAMES(10);
    check("own values of the filter for a building", mood_filter(&dark, &orange) == 1 && dark < 0.45f && dark > 0.1f && orange > 1.2f && light(POINT, MANSION, 1, 0) + 1);
    panel_picture("build/panel-4.ppm");
    click("room.filter.off");
    FRAMES(15);
    const int off_in_room = mood_filter(&dark, &orange) == 0;
    ENTER(48, 2);
    check("the filter is off in one room only", off_in_room && mood_filter(&dark, &orange) == 1);
    ENTER(48, 1);
    FRAMES(30);
    click("save");
    FRAMES(15);
    check("the filter is saved", GetPrivateProfileIntA("Place4", "Filter", 9, ".\\" INI) == 0 && GetPrivateProfileIntA("Place3", "Filter", 9, ".\\" INI) == 1 && GetPrivateProfileIntA("Place3", "Enabled", 9, ".\\" INI) == 2);
    click("room.filter.inherit");
    FRAMES(10);
    click("building.filter.inherit");
    FRAMES(10);
    /* One choice for all indoors, which differs from outside */
    int (*mood_filter_values)(float *, int) = (void *)GetProcAddress(addon, "mood_filter_values");
    float inside[5], outside[5];
    ENTER(48, 1);
    click("indoors.own");
    FRAMES(15);
    drag("indoors.Brightness", -100);
    drag("indoors.Contrast", 100);
    drag("indoors.LampColour", 100);
    FRAMES(10);
    const int inside_on = mood_filter_values(inside, 5);
    LEAVE();
    const int outside_on = mood_filter_values(outside, 5);
    check("all indoors have values of their own", inside_on && inside[2] < 0.9f && inside[3] > 1.1f && inside[4] > 1.1f);
    check("outside stays as it was", outside_on && fabsf(outside[0] - 0.55f) < 1e-4f && outside[1] == 1 && outside[2] == 1 && outside[3] == 1 && outside[4] == 1);
    ENTER(70, 2);
    check("a room with a choice of its own does not follow all indoors", !mood_filter_values(outside, 5));
    ENTER(71, 1);
    FRAMES(40);
    click("building.filter.own");
    FRAMES(15);
    mood_filter_values(outside, 5);
    check("a building starts with the values of all indoors", !memcmp(inside, outside, sizeof inside));
    drag("building.filter.Brightness", 100);
    FRAMES(5);
    mood_filter_values(outside, 5);
    check("then it has its own", outside[2] > 1.1f && outside[3] == inside[3]);
    float room_values[5];
    click("room.filter.own");
    FRAMES(15);
    mood_filter_values(room_values, 5);
    check("a room starts with the values of its building", !memcmp(room_values, outside, sizeof outside));
    drag("room.filter.Orange", 120);
    FRAMES(5);
    mood_filter_values(room_values, 5);
    const int room_differs = room_values[1] > 2;
    panel_picture("build/panel-6.ppm");
    click("room.filter.copy");
    FRAMES(15);
    panel_picture("build/panel-7.ppm");
    click("room.filter.copy.outside");
    FRAMES(10);
    mood_filter_values(room_values, 5);
    check("copy the values of outside", room_differs && fabsf(room_values[0] - 0.55f) < 1e-4f && room_values[1] == 1 && room_values[2] == 1);
    click("room.filter.copy");
    FRAMES(15);
    click("room.filter.copy.building");
    FRAMES(10);
    mood_filter_values(room_values, 5);
    check("copy the values of the building", !memcmp(room_values, outside, sizeof outside));
    click("room.filter.inherit");
    FRAMES(10);
    panel_picture("build/panel-5.ppm");
    click("save");
    FRAMES(15);
    check("the values of all indoors are saved", GetPrivateProfileIntA("Indoors", "Filter", 9, ".\\" INI) == 1 && fabs(atof(SAVED("Indoors", "Brightness")) - inside[2]) < 1e-3);
    click("building.filter.inherit");
    FRAMES(10);
    click("indoors.off");
    FRAMES(10);
    ENTER(48, 1);
    FRAMES(30);
    click("building.filter.inherit");
    FRAMES(5);
    click("room.filter.inherit");
    FRAMES(5);
    const int off_inside = !mood_filter_values(inside, 5);
    LEAVE();
    check("off in all indoors and on outside", off_inside && mood_filter_values(outside, 5));
    ENTER(48, 1);
    click("indoors.inherit");
    FRAMES(10);
    click("filter.off");
    FRAMES(10);
    LEAVE();
    check("off outside too", mood_filter(&dark, &orange) == 0);
    click("filter.on");
    FRAMES(10);
    click("save");
    ENTER(70, 2);
    FRAMES(40);
    click("general.off");
    FRAMES(30);
    cutscene_light(1.0f, 0x20);
    check("elsewhere the lights of the game, this room keeps its values", light(SPOT, OUTSIDE, -1, 5.0f) && light(POINT, MANSION, 1, 10.0f) && light(POINT, FLAT, 1, 10.0f) && light(POINT, FLAT, 2, 1.23f));
    click("room.inherit");
    FRAMES(30);
    cutscene_light(1.0f, 0x20);
    check("without values of its own, also the lights on people are those of the game", light(SPOT, OUTSIDE, -1, 10.0f) && light(POINT, FLAT, 2, 10.0f));
    click("cancel");
    FRAMES(30);
    drag("general.fill", -100);
    FRAMES(5);
    light(POINT, MANSION, 1, 0);
    const float before = g_arrived;
    click("general.off");
    FRAMES(5);
    const int off = light(POINT, MANSION, 1, 10.0f);
    click("general.on");
    FRAMES(5);
    check("switching off and on again keeps the general values", off && before < 9.0f && light(POINT, MANSION, 1, before));
    click("cancel");
    FRAMES(10);
    click("enabled");
    FRAMES(5);
    check("all changes off", light(POINT, FLAT, 2, 10.0f));
    click("enabled");
    FRAMES(5);
    drag("general.fill", -50);
    FRAMES(5);
    check("Enter saves, and the game does not get it", panel_press(VK_RETURN));
    FRAMES(10);
    check("the file has the new value", atof(SAVED("General", "Fill")) < 0.97 && atof(saved) > 0.1);

    /* Cutscenes. Place1 is room 2 of the flat, with 0.123. */
    ENTER(70, 2);
    FRAMES(40);
    check("no tab without a cutscene", !panel_item("tab.cutscene", &area));
    strcpy(cutscene_name, "FM1_a");
    *cutscene_state = 6;
    FRAMES(30);
    check("no tab while the game only loads a cutscene", !panel_item("tab.cutscene", &area));
    *cutscene_state = 8;
    FRAMES(40);
    check("the panel changes to the cutscene that is playing", panel_item("cutscene.own", &area));
    check("a cutscene is like its room at first", light(POINT, FLAT, 2, 1.23f));
    click("cutscene.own");
    FRAMES(10);
    check("its own values start as those of the room", light(POINT, FLAT, 2, 1.23f));
    drag("cutscene.fill", 60);
    drag("cutscene.people", -450);
    FRAMES(10);
    light(POINT, FLAT, 2, 0);
    const float in_cutscene = g_arrived;
    cutscene_light(1.0f, 0x20);
    check("own strengths for a cutscene, also for the lights on people", in_cutscene > 15 && light(SPOT, OUTSIDE, -1, 0));
    click("cutscene.filter.own");
    FRAMES(15);
    drag("cutscene.filter.Brightness", 60);
    FRAMES(10);
    const int cutscene_on = mood_filter_values(inside, 5);
    check("own values of the filter for a cutscene", cutscene_on && inside[2] > 1.5f && fabsf(inside[0] - 0.55f) < 1e-4f);
    /* The colours, as a mod asks for them that knows them */
    float all[12];
    const int no_buttons = !panel_item("cutscene.colours.own", &area);
    mood_filter_values(all, 12);
    FRAMES(10);
    check("the colours are in the panel only for a mod that knows them, and change nothing at first", no_buttons && panel_item("cutscene.colours.own", &area) && !all[5] && !all[6] && all[7] == 1 && !all[8] && !all[9] && !all[10] && !all[11]);
    click("cutscene.filter.off");
    FRAMES(10);
    click("cutscene.colours.own");
    FRAMES(15);
    drag("cutscene.colours.BlueToOrange", -100);
    drag("cutscene.colours.GreenToPink", 60);
    drag("cutscene.colours.ColourStrength", 60);
    drag("cutscene.colours.dark", -60);
    drag("cutscene.colours.bright", 50);
    FRAMES(10);
    const int filter_on = mood_filter_values(all, 12);
    printf("     colours: %.3f %.3f %.3f, dark %.3f %.3f, bright %.3f %.3f\n", all[5], all[6], all[7], all[8], all[9], all[10], all[11]);
    check("colours without the filter", !filter_on && all[5] < -0.3f && all[5] > -0.8f && all[6] > 0.1f && all[7] > 1.2f && all[8] < -0.3f && fabsf(all[9]) < 0.05f && all[10] > 0.2f && fabsf(all[11]) < 0.05f);
    panel_picture("build/panel-10.ppm");
    float kept[12];
    memcpy(kept, all, sizeof kept);
    click("cutscene.colours.off");
    FRAMES(5);
    mood_filter_values(all, 12);
    const int neutral = !all[5] && !all[6] && all[7] == 1 && !all[8] && !all[10];
    click("cutscene.colours.own");
    FRAMES(5);
    mood_filter_values(all, 12);
    check("off and on again keeps the colours", neutral && !memcmp(all, kept, sizeof kept));
    strcpy(cutscene_name, "FM1_b");
    mood_filter_values(all, 12);
    const int other_scene = !all[5] && all[7] == 1 && !all[8];
    strcpy(cutscene_name, "FM1_a");
    *cutscene_state = 0;
    mood_filter_values(all, 12);
    check("another cutscene and the game after the cutscene have no colours", other_scene && !all[5] && all[7] == 1 && !all[8]);
    *cutscene_state = 8;
    drag("cutscene.colours.BlueToOrange", 1);
    FRAMES(5);
    mood_filter_values(all, 12);
    check("the middle of the bar is 0", all[5] == 0);
    right_click("cutscene.colours.BlueToOrange");
    FRAMES(5);
    panel_type("-0.5");
    FRAMES(5);
    click("cutscene.name");
    FRAMES(5);
    mood_filter_values(kept, 12);
    check("type a negative number", kept[5] == -0.5f);
    panel_type("First scene");
    FRAMES(5);
    click("cutscene.filter.own"); /* now the panel is higher than the screen, and the name is out of sight */
    FRAMES(10);
    panel_picture("build/panel-8.ppm");
    strcpy(cutscene_name, "FM1_b");
    check("another cutscene is not changed", light(POINT, FLAT, 2, 1.23f));
    strcpy(cutscene_name, "FM1_a");
    *cutscene_state = 0;
    check("after the cutscene, the room has its values again", light(POINT, FLAT, 2, 1.23f));
    FRAMES(40);
    check("the tab stays after the cutscene", panel_item("cutscene.fill", &area));
    click("save");
    FRAMES(15);
    int scene = 0;
    for (int i = 1; i < 9; i++) {
        char number[16];
        snprintf(number, sizeof number, "Place%d", i);
        if (!strcmp(SAVED(number, "Cutscene"), "fm1_a")) scene = i;
    }
    char scene_section[16];
    snprintf(scene_section, sizeof scene_section, "Place%d", scene);
    check("the cutscene is saved", scene && !strcmp(SAVED(scene_section, "Name"), "First scene") && !strcmp(SAVED(scene_section, "Model"), "-") && atof(SAVED(scene_section, "Fill")) > 1.5);
    Sleep(600);
    WritePrivateProfileStringA("Test", "Changed", "1", ".\\" INI); /* so that the add-on reads the file again */
    Sleep(600);
    light(POINT, FLAT, 2, 0);
    *cutscene_state = 9;
    check("and applies after reading the file", light(POINT, FLAT, 2, in_cutscene));
    mood_filter_values(all, 12);
    check("the colours are saved too", !memcmp(all + 5, kept + 5, 7 * sizeof *all) && atof(SAVED(scene_section, "BlueToOrange")) == -0.5 && !strcmp(SAVED("Place1", "Colours"), "2") && !strcmp(SAVED("Place1", "BlueToOrange"), "-"));
    strcpy(cutscene_name, "FM1_b");
    FRAMES(40);
    click("cutscene.colours.own");
    FRAMES(10);
    click("cutscene.colours.copy");
    FRAMES(15);
    char colours_item[48];
    snprintf(colours_item, sizeof colours_item, "cutscene.colours.copy.place%d", scene);
    click(colours_item);
    FRAMES(10);
    mood_filter_values(all, 12);
    check("copy the colours of another cutscene", !memcmp(all + 5, kept + 5, 7 * sizeof *all));
    click("cutscene.own");
    FRAMES(10);
    click("cutscene.copy");
    FRAMES(15);
    char item[40];
    snprintf(item, sizeof item, "cutscene.copy.place%d", scene);
    panel_picture("build/panel-9.ppm");
    click(item);
    FRAMES(10);
    check("copy the values of another cutscene", light(POINT, FLAT, 2, in_cutscene));
    click("cancel");
    *cutscene_state = 0;
    FRAMES(20);

    /* Colours of a building and of a room in it. The mood filter is off in this room. */
    ENTER(70, 2);
    FRAMES(40);
    click("building.colours.on");
    FRAMES(15);
    drag("building.colours.BlueToOrange", -150);
    FRAMES(10);
    float building_colours[12], room_colours[12];
    mood_filter_values(building_colours, 12);
    ENTER(70, 1);
    mood_filter_values(room_colours, 12);
    check("the colours of a building apply in all its rooms", building_colours[5] < -0.3f && room_colours[5] == building_colours[5]);
    ENTER(48, 1);
    mood_filter_values(all, 12);
    const int other_building = !all[5];
    LEAVE();
    mood_filter_values(all, 12);
    check("another building and outside have no colours", other_building && !all[5]);
    ENTER(70, 2);
    FRAMES(40);
    click("room.colours.own");
    FRAMES(15);
    mood_filter_values(room_colours, 12);
    const int starts_same = room_colours[5] == building_colours[5];
    drag("room.colours.GreenToPink", 100);
    FRAMES(10);
    mood_filter_values(room_colours, 12);
    panel_picture("build/panel-11.ppm");
    ENTER(70, 1);
    mood_filter_values(all, 12);
    check("a room starts with the colours of its building and then has its own", starts_same && room_colours[6] > 0.2f && !all[6] && all[5] == building_colours[5]);
    ENTER(70, 2);
    strcpy(cutscene_name, "FM1_c");
    *cutscene_state = 8;
    mood_filter_values(all, 12);
    check("a cutscene without a choice has the colours of the room", !memcmp(all + 5, room_colours + 5, 7 * sizeof *all));
    FRAMES(40);
    click("cutscene.colours.off");
    FRAMES(10);
    mood_filter_values(all, 12);
    check("or none", !all[5] && !all[6]);
    *cutscene_state = 0;
    FRAMES(20);
    click("room.colours.off");
    FRAMES(10);
    mood_filter_values(all, 12);
    check("no colours in this room only", !all[5] && !all[6]);
    click("save");
    FRAMES(15);
    Sleep(600);
    WritePrivateProfileStringA("Test", "Changed", "2", ".\\" INI);
    Sleep(600);
    FRAMES(10);
    click("room.colours.own");
    FRAMES(10);
    mood_filter_values(all, 12);
    check("the colours of the room are saved, also while they are off", !memcmp(all + 5, room_colours + 5, 7 * sizeof *all));
    click("room.colours.inherit");
    FRAMES(10);
    mood_filter_values(all, 12);
    const int like_building = all[5] == building_colours[5] && !all[6];
    click("building.colours.off");
    FRAMES(10);
    mood_filter_values(all, 12);
    check("like the building again, and then off there too", like_building && !all[5]);
    click("cancel");
    FRAMES(20);

    click("close");
    FRAMES(10);
    read_mouse(base, 0);
    check("the panel closes, and the game has the mouse again", !IsWindowVisible(g_window) && !*panel_open_flag && g_mouse == 1);

    float (*strength)(int, int, int) = (void *)GetProcAddress(addon, "indoor_light_strength");
    float (*character)(void) = (void *)GetProcAddress(addon, "cutscene_character_light_strength");
    check("another mod can read the values", fabsf(strength(FLAT, 2, 0) - 0.123f) < 1e-4f && strength(FLAT, 2, 1) == 1.0f && strength(OUTSIDE, -1, 0) == 1.0f && character() == 0.5f);

presets:;
    int (*values_here)(float *, int) = (void *)GetProcAddress(addon, "mood_filter_values");
    float first[12], here[12];
    write_ini("[General]\nFill=1\nLamps=1\n[Preset1]\nName=South Bohan\nBlueToOrange=-0.496\nGreenToPink=-0.542\nColourStrength=1\n");
    *cutscene_state = 0;
    interior = objects + 70 * 0x160;
    memcpy(person + 0xB0, &interior, 4), memcpy(person + 0xB8, &(int){2}, 4);
    values_here(here, 12);
    Sleep(600);
    panel_open(1);
    FRAMES(60);
    g_window = FindWindowA("AppRecipes.IndoorLights", NULL);
    enum { ESCAPE = 0x01, BACKSPACE = 0x0E, F6 = 0x40 }; /* the numbers of DirectInput */
    memset(g_keys, 0x80, sizeof g_keys);
    check("the game sees no keys while the panel is open, except F6 for example", !game_sees(ESCAPE) && !game_sees(BACKSPACE) && game_sees(F6));
    panel_open(0);
    FRAMES(10);
    const int still_held = !game_sees(ESCAPE);
    g_keys[ESCAPE] = 0;
    const int released = !game_sees(ESCAPE);
    g_keys[ESCAPE] = 0x80;
    check("Escape reaches the game only when it is pressed again after closing", still_held && released && game_sees(ESCAPE) && !game_sees(BACKSPACE));
    memset(g_keys, 0, sizeof g_keys);
    game_sees(ESCAPE);
    panel_open(1);
    FRAMES(20);
    ((int (*)(int))(void *)GetProcAddress(addon, "panel_press"))(VK_ESCAPE);
    FRAMES(10);
    check("Escape closes the panel", !IsWindowVisible(g_window));
    panel_open(1);
    FRAMES(20);
    click("room.colours.own");
    FRAMES(10);
    click("room.colours.load");
    FRAMES(10);
    panel_picture("build/panel-12.ppm");
    click("room.colours.preset1");
    FRAMES(10);
    values_here(first, 12);
    check("load a preset", first[5] == -0.496f && first[6] == -0.542f && first[7] == 1);
    drag("room.colours.dark", 50);
    FRAMES(5);
    values_here(here, 12);
    click("room.colours.store");
    FRAMES(10);
    check("a new preset has a name and is saved at once", !strcmp(SAVED("Preset2", "Name"), "Preset 1") && atof(SAVED("Preset2", "DarkPartsX")) > 0.2);
    check("the change of the room is not saved, and still there", !strcmp(SAVED("Place1", "Room"), "-") && values_here(first, 12) + 1 && !memcmp(first, here, sizeof here));
    panel_type("My preset"); /* the box is open, and its text is selected */
    FRAMES(5);
    int (*press)(int) = (void *)GetProcAddress(addon, "panel_press");
    check("the game does not get the typing", press('W') && press(VK_SPACE) && press('1'));
    FRAMES(5);
    panel_picture("build/panel-13.ppm");
    click("room.colours.BlueToOrange"); /* leaves the box */
    FRAMES(10);
    check("the typed name is saved", !strncmp(SAVED("Preset2", "Name"), "My preset", 9));
    check("changing the room does not change the preset", atof(SAVED("Preset2", "BlueToOrange")) == -0.496);
    click("room.colours.load");
    FRAMES(10);
    click("room.colours.preset2.rename");
    FRAMES(10);
    panel_type("Other");
    FRAMES(5);
    panel_open(0);
    FRAMES(10);
    check("a new name is saved, also when the panel closes while typing", !strcmp(SAVED("Preset2", "Name"), "Other"));
    panel_open(1);
    FRAMES(20);
    click("cancel");
    FRAMES(10);
    values_here(here, 12);
    check("Cancel undoes the room and keeps the presets", !here[5] && !here[8] && !strcmp(SAVED("Preset2", "Name"), "Other"));
    click("room.colours.own");
    FRAMES(10);
    click("room.colours.load");
    FRAMES(10);
    /* A cutscene in a turned building, while the player is outside. The first axis of the building points along y. */
    static const float turned[4][4] = {{0, 1, 0, 0}, {-1, 0, 0, 0}, {0, 0, 1, 0}, {1315.59f, -848.55f, 14.97f, 0}};
    const float (*matrix)[4] = turned, low[3] = {-2, -10, 0}, high[3] = {8, 10, 3};
    uint8_t *mansion = objects + 48 * 0x160;
    memcpy(mansion + 0x20, &matrix, 4), memcpy(mansion + 0xA0, low, 12), memcpy(mansion + 0xB0, high, 12);
    click("room.colours.preset1");
    FRAMES(5);
    click("save");
    FRAMES(10);
    memset(person + 0xB0, 0, 12);
    float *camera = (float *)(void *)(viewport + CAMERA_POSITION);
    camera[0] = 1315.59f - 9, camera[1] = -848.55f + 7, camera[2] = 16;
    strcpy(cutscene_name, "EM_9");
    *cutscene_state = 8;
    FRAMES(40);
    click("building.colours.on");
    FRAMES(10);
    drag("building.colours.BlueToOrange", 120);
    FRAMES(10);
    values_here(here, 12);
    check("during a cutscene, the building around the camera counts", here[5] > 0.3f);
    click("building.filter.own");
    FRAMES(10);
    drag("building.filter.Brightness", 100);
    FRAMES(5);
    const int outside_filter = values_here(here, 12) == 1 && here[2] == 1;
    check("by default, a cutscene keeps the filter that the game leads to", outside_filter);
    click("cutscene.filter.building");
    FRAMES(10);
    panel_picture("build/panel-14.ppm");
    const int building_filter = values_here(here, 12) == 1 && here[2] > 1.5f;
    click("building.filter.off");
    FRAMES(5);
    check("a cutscene can use the filter of its building, also when it is off there", building_filter && !values_here(here, 12));
    click("save");
    FRAMES(10);
    int stored = 0;
    for (int i = 1; i < 6; i++) {
        char number[16];
        snprintf(number, sizeof number, "Place%d", i);
        if (!strcmp(SAVED(number, "Cutscene"), "em_9")) stored = !strcmp(SAVED(number, "Filter"), "3");
    }
    Sleep(600);
    WritePrivateProfileStringA("Test", "Changed", "3", ".\\" INI);
    Sleep(600);
    FRAMES(10);
    check("that choice is saved", stored && !values_here(here, 12));
    click("cutscene.filter.inherit");
    FRAMES(5);
    check("and back to the default", values_here(here, 12) == 1 && here[2] == 1);
    camera[0] = 1315.59f + 7, camera[1] = -848.55f + 9;
    values_here(here, 12);
    check("the box turns with the building", here[5] == 0);
    static uint8_t many[1000 * 0x160], used[1000];
    for (int i = 0; i < 1000; i++) memcpy(many + i * 0x160, mansion, 0x160);
    pool.objects = many, pool.flags = used, pool.size = 1000;
    LARGE_INTEGER begin, end, second;
    QueryPerformanceCounter(&begin);
    for (int i = 0; i < 2000; i++) values_here(here, 12);
    QueryPerformanceCounter(&end), QueryPerformanceFrequency(&second);
    printf("     the values for one frame of a cutscene take %.4f ms with 1000 buildings\n", (double)(end.QuadPart - begin.QuadPart) / (double)second.QuadPart / 2);
    pool.objects = objects, pool.flags = flags, pool.size = 100;
    memset(camera, 0, 12);
    *cutscene_state = 0;
    interior = objects + 70 * 0x160;
    memcpy(person + 0xB0, &interior, 4), memcpy(person + 0xB8, &(int){2}, 4);
    click("cancel");
    FRAMES(40);
    click("room.colours.load");
    FRAMES(10);
    click("room.colours.preset1.delete");
    FRAMES(5);
    const int asks = !strcmp(SAVED("Preset1", "Name"), "South Bohan");
    click("room.colours.preset1.delete");
    FRAMES(10);
    check("the second click deletes a preset", asks && !strcmp(SAVED("Preset1", "Name"), "Other") && !strcmp(SAVED("Preset2", "Name"), "-"));
    panel_open(0);
    FRAMES(10);
    memset(person + 0xB0, 0, 12);
    if (only_presets) {
        remove(INI);
        printf("%d failures\n", g_failures);
        return g_failures != 0;
    }

    LARGE_INTEGER a, b, f;
    write_ini("[General]\nEnabled=1\nFill=0.1\nLamps=0.1\n[Place1]\nModel=1\nX=1\nY=1\nZ=1\nFill=1\n");
    Sleep(600);
    light(POINT, FLAT, 1, 1.0f);
    QueryPerformanceCounter(&a);
    for (int i = 0; i < 100000; i++) light(POINT, FLAT, 1, 1.0f);
    QueryPerformanceCounter(&b);
    QueryPerformanceFrequency(&f);
    printf("     100 lights take %.4f ms\n", (double)(b.QuadPart - a.QuadPart) / (double)f.QuadPart);
    ((void (*)(void))(void *)GetProcAddress(addon, "leave_lights_unchanged"))();
    check("no change when another mod uses the values", light(POINT, FLAT, 1, 10.0f) && fabsf(strength(FLAT, 1, 0) - 0.1f) < 1e-4f);
    remove(INI);
    printf("%d failures\n", g_failures);
    return g_failures != 0;
}
