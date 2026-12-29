/* AppRecipes.IndoorLights.asi: changes the strength of the indoor lights in GTA IV Complete Edition 1.2.0.59, with
 * separate values for single buildings and rooms.
 * Copyright (C) 2026 João Ricardo Lourenço. GNU General Public License, version 3, see the file LICENSE.
 *
 * Every light of the game is added to the scene by one function, in every frame. We multiply its intensity there, so
 * everything that uses the lights of the game afterwards has the new strength, for example a mod with ray tracing.
 *
 * The interior number of a light changes between loads. We use it only to look up the building in the list of the game,
 * and recognise the building by the name of its model and its position. */

#include "indoor_lights.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef ADD_LIGHT
/* Addresses relative to the start of GTAIV.exe, which Windows loads at a different address each time. */
#define ADD_LIGHT 0x6BCCD0         /* adds one light to the scene, cdecl */
#define INTERIOR_POOL_CODE 0x60B090 /* mov ecx, [the list of interiors] */
#define INTERIOR_POOL 0xEFB214
#define MODEL_CODE 0x4DCDAE        /* movzx eax, word ptr [esi+46h]; mov edi, [the list of models + eax*4] */
#define CUTSCENE_LIGHT 0x5CA86A    /* movss xmm0, [ebp+8]: a light of the cutscene that is on, with its entry in esi */
#define CUTSCENE_SECTION 0xE94730  /* the number of the current section of the cutscene */
#define CUTSCENE_SECTIONS 0xE93E58 /* the list of sections. The entries of the lights are in a section */
#define VIEWPORTS 0xD8D7F0
#define READ_MOUSE 0x29DB90        /* reads the mouse. With cl = 1, the game continues as if the mouse did not move */
#define READ_MOUSE_CALL 0x29F0C7   /* the only call of it */
#define PLAYER_CODE 0x53FBE9       /* mov eax, [the list of players + eax*4] */
#define PLAYERS 0xDA8808
#define ROOM_CODE 0x7A720A         /* mov ecx, [eax+0B0h]: the interior of a person */
#define MOUSE_DEVICE 0x17B393C     /* the DirectInput device of the mouse */
#endif
#define PROLOGUE_SIZE 6
#define CUTSCENE_CODE_SIZE 5
#define PLAYER_PERSON 0x598 /* in a player */
#define PERSON_INTERIOR 0xB0
#define PERSON_ROOM 0xB8
#define SCENE_VIEWPORT 0x10 /* pointer in the viewports */
#define CAMERA_POSITION 0x80 /* in the viewport of the scene */
#define LIGHT_NAME 4 /* in the entry of a cutscene light */
#define LIGHT_NAME_SIZE 32
#define POINT_LIGHT_SPOT 2
#define SAME_POSITION 1.0f

typedef struct {
    uint8_t *objects, *flags; /* a flag is 0x80 when the slot is free, otherwise the reuse counter of the slot */
    int32_t size, entry_size;
} Pool;

/* The start of each interior in the list. */
typedef struct {
    uint8_t unused[0x10];
    float position[3];
    uint8_t unused_too[0x2E - 0x1C];
    int16_t model;
} Interior;

typedef void *(__cdecl *AddLight)(int, int type, int flags, const float *, const float *, const float *position, const float *colour,
    float intensity, int, int, float radius, float, float, float, float, int interior, int room, int);

static AddLight g_add_light;
static Pool **g_interiors;
static uint8_t **g_models;
static char g_ini[MAX_PATH], g_log[MAX_PATH];
static uint8_t *g_base;
static int g_knows_room; /* the code for the room of the player is the known one */
static uint32_t g_cutscene_entry; /* set just before the game adds this light */
Place g_places[MAX_PLACES];
int g_place_count;
static FILETIME g_settings_time;
static char g_in_file[MAX_PLACES + 1]; /* the numbers of the [PlaceN] sections in the file */
static int g_saving;
static int g_leave_unchanged; /* set by a mod that uses the values itself */
SRWLOCK g_lock = SRWLOCK_INIT;
Settings g_settings;
volatile LONG g_watch, g_panel_open, g_has_filter, g_filter_paused;
volatile float g_people_here = 1.0f;

void log_line(const char *text) {
    FILE *f = fopen(g_log, "a");
    if (!f) return;
    fprintf(f, "%s\n", text);
    fclose(f);
}

/* ----- Settings ----- */

static float read_number(const char *section, const char *key, float otherwise) {
    char text[32], *end;
    GetPrivateProfileStringA(section, key, "", text, sizeof text, g_ini);
    const float value = strtof(text, &end);
    return end != text && isfinite(value) ? value : otherwise;
}

static float read_strength(const char *section, const char *key, float otherwise) { return fmaxf(0.0f, fminf(STRONGEST, read_number(section, key, otherwise))); }

const MoodValue g_mood_values[MOOD_VALUES] = {
    [DARKNESS] = {"Darkness", "Darker shadows", 0.55f, 1.0f}, [ORANGE] = {"Orange", "Orange", 1.0f, 2.0f}, [BRIGHTNESS] = {"Brightness", "Brightness", 1.0f, 2.0f},
    [CONTRAST] = {"Contrast", "Contrast", 1.0f, 2.0f}, [LAMP_COLOUR] = {"LampColour", "Lamp colour", 1.0f, 2.0f}};

static Mood read_mood(const char *section, const Mood *otherwise) {
    Mood mood;
    for (int i = 0; i < MOOD_VALUES; i++) {
        const MoodValue *value = &g_mood_values[i];
        mood.values[i] = fminf(value->strongest, read_strength(section, value->key, otherwise ? otherwise->values[i] : value->usual));
    }
    return mood;
}

static Strengths read_strengths(const char *section, Strengths otherwise) {
    return (Strengths){read_strength(section, "Lamps", otherwise.lamps), read_strength(section, "Fill", otherwise.fill), read_strength(section, "People", otherwise.people)};
}

static Choice read_choice(const char *section, const char *key, Choice otherwise) {
    const int value = GetPrivateProfileIntA(section, key, otherwise, g_ini);
    return value == CHOICE_OFF || value == CHOICE_SAME ? value : CHOICE_OWN;
}

/* Places from before the filter have no value for it. Their lights were set without the filter, so it is off there. */
static void read_settings(void) {
    char section[16], text[32];
    g_settings = (Settings){
        .enabled = GetPrivateProfileIntA("General", "Enabled", 1, g_ini), .menu_key = GetPrivateProfileIntA("General", "MenuKey", VK_F9, g_ini),
        .filter_key = GetPrivateProfileIntA("General", "FilterKey", VK_F5, g_ini),
        .panel_size = fmaxf(0.5f, fminf(4.0f, read_number("General", "PanelSize", 1.0f))),
        .general_enabled = GetPrivateProfileIntA("General", "EverywhereElse", 1, g_ini),
        .general = read_strengths("General", (Strengths){1.0f, 1.0f, read_strength("General", "CutsceneCharacterLights", 1.0f)}),
        .filter_enabled = GetPrivateProfileIntA("General", "Filter", 1, g_ini), .mood = read_mood("General", NULL),
        .indoor_filter = read_choice("Indoors", "Filter", CHOICE_OFF)};
    g_settings.indoor_mood = read_mood("Indoors", &g_settings.mood);
    g_place_count = 0;
    memset(g_in_file, 0, sizeof g_in_file);
    for (int i = 1; i <= MAX_PLACES; i++) {
        snprintf(section, sizeof section, "Place%d", i);
        GetPrivateProfileStringA(section, "Model", "", text, sizeof text, g_ini);
        const uint32_t model = strtoul(text, NULL, 0);
        if (!model) continue; /* a place that was removed leaves a gap */
        g_in_file[i] = 1;
        g_places[g_place_count++] = (Place){
            {model, {read_number(section, "X", 0), read_number(section, "Y", 0), read_number(section, "Z", 0)}},
            GetPrivateProfileIntA(section, "Room", WHOLE_BUILDING, g_ini), i, read_choice(section, "Enabled", CHOICE_OWN), read_choice(section, "Filter", CHOICE_OFF),
            read_strengths(section, g_settings.general), read_mood(section, &g_settings.mood), ""};
        Place *place = &g_places[g_place_count - 1];
        GetPrivateProfileStringA(section, "Name", "", place->name, sizeof place->name, g_ini);
    }
}

static FILETIME settings_time(void) {
    WIN32_FILE_ATTRIBUTE_DATA file = {0};
    GetFileAttributesExA(g_ini, GetFileExInfoStandard, &file);
    return file.ftLastWriteTime;
}

static void write_number(const char *section, const char *key, double value) {
    char text[32];
    snprintf(text, sizeof text, "%.4g", value);
    WritePrivateProfileStringA(section, key, text, g_ini);
}

static void write_mood(const char *section, const Mood *mood) {
    for (int i = 0; i < MOOD_VALUES; i++) write_number(section, g_mood_values[i].key, mood->values[i]);
}

void undo_changes(void) {
    AcquireSRWLockExclusive(&g_lock);
    read_settings();
    ReleaseSRWLockExclusive(&g_lock);
}

/* Read the settings again when the file has changed. We look at most twice a second. */
static void check_settings(void) {
    static DWORD checked;
    if (checked && GetTickCount() - checked < 500) return;
    checked = GetTickCount() | 1;
    const FILETIME time = settings_time();
    AcquireSRWLockExclusive(&g_lock);
    if (!g_saving && CompareFileTime(&time, &g_settings_time)) {
        g_settings_time = time;
        read_settings();
    }
    ReleaseSRWLockExclusive(&g_lock);
}

/* We copy the values first, so that the game never waits for the disk. */
void save_settings(void) {
    static Place places[MAX_PLACES];
    char section[16], text[32], used[MAX_PLACES + 1] = {0};
    AcquireSRWLockExclusive(&g_lock);
    const Settings settings = g_settings;
    const int count = g_place_count;
    memcpy(places, g_places, sizeof places);
    g_saving = 1;
    ReleaseSRWLockExclusive(&g_lock);

    WritePrivateProfileStringA("General", "Enabled", settings.enabled ? "1" : "0", g_ini);
    WritePrivateProfileStringA("General", "EverywhereElse", settings.general_enabled ? "1" : "0", g_ini);
    write_number("General", "Fill", settings.general.fill);
    write_number("General", "Lamps", settings.general.lamps);
    write_number("General", "CutsceneCharacterLights", settings.general.people);
    write_number("General", "PanelSize", settings.panel_size);
    WritePrivateProfileStringA("General", "Filter", settings.filter_enabled ? "1" : "0", g_ini);
    write_mood("General", &settings.mood);
    write_number("Indoors", "Filter", settings.indoor_filter);
    write_mood("Indoors", &settings.indoor_mood);
    for (int i = 0; i < count; i++) {
        static const char *const axes[] = {"X", "Y", "Z"};
        const Place *place = &places[i];
        used[place->section] = 1;
        snprintf(section, sizeof section, "Place%d", place->section);
        snprintf(text, sizeof text, "0x%08X", (unsigned)place->building.model);
        WritePrivateProfileStringA(section, "Model", text, g_ini);
        WritePrivateProfileStringA(section, "Name", place->name, g_ini);
        for (int j = 0; j < 3; j++) {
            snprintf(text, sizeof text, "%.2f", place->building.position[j]);
            WritePrivateProfileStringA(section, axes[j], text, g_ini);
        }
        snprintf(text, sizeof text, "%d", place->room);
        WritePrivateProfileStringA(section, "Room", text, g_ini);
        write_number(section, "Enabled", place->lights);
        write_number(section, "Filter", place->filter);
        write_mood(section, &place->mood);
        write_number(section, "Fill", place->strengths.fill);
        write_number(section, "Lamps", place->strengths.lamps);
        write_number(section, "People", place->strengths.people);
    }
    for (int i = 1; i <= MAX_PLACES; i++) {
        if (g_in_file[i] && !used[i]) {
            snprintf(section, sizeof section, "Place%d", i);
            WritePrivateProfileStringA(section, NULL, NULL, g_ini);
        }
    }

    AcquireSRWLockExclusive(&g_lock);
    memcpy(g_in_file, used, sizeof g_in_file);
    g_settings_time = settings_time(); /* our own change is not a reason to read the file again */
    g_saving = 0;
    ReleaseSRWLockExclusive(&g_lock);
}

/* ----- Places ----- */

static int describe_interior(const Interior *entry, Building *building) {
    const uint8_t *model = entry->model >= 0 ? g_models[entry->model] : NULL;
    if (!model) return 0;
    memcpy(&building->model, model + 0x3C, 4); /* the hash of the name */
    memcpy(building->position, entry->position, sizeof building->position);
    return 1;
}

static int find_building(int interior, Building *building) {
    const Pool *pool = *g_interiors;
    const int slot = interior >> 8;
    if (interior < 0 || !pool || !pool->objects || !pool->flags || slot >= pool->size || pool->flags[slot] != (interior & 0xFF)) return 0;
    return describe_interior((const void *)(pool->objects + slot * pool->entry_size), building);
}

/* The building and room of the player, or 0 when the player is outside. */
static int player_room(Building *building, int *room) {
    const uint8_t *player, *person, *interior;
    if (!g_knows_room) return 0;
    memcpy(&player, g_base + PLAYERS, sizeof player);
    if (!player) return 0;
    memcpy(&person, player + PLAYER_PERSON, sizeof person);
    if (!person) return 0;
    memcpy(&interior, person + PERSON_INTERIOR, sizeof interior);
    memcpy(room, person + PERSON_ROOM, sizeof *room);
    return interior && *room > 0 && describe_interior((const void *)interior, building);
}

static int is_same_building(const Building *a, const Building *b) {
    float distance = 0;
    for (int i = 0; i < 3; i++) distance += (a->position[i] - b->position[i]) * (a->position[i] - b->position[i]);
    return a->model == b->model && distance < SAME_POSITION * SAME_POSITION;
}

Place *find_place(const Building *building, int room) {
    for (int i = 0; i < g_place_count; i++)
        if (g_places[i].room == room && is_same_building(&g_places[i].building, building)) return &g_places[i];
    return NULL;
}

/* A new place is like everywhere else until something is chosen for it. */
Place *add_place(const Building *building, int room) {
    char used[MAX_PLACES + 2] = {0};
    int section = 1;
    if (g_place_count == MAX_PLACES) return NULL;
    for (int i = 0; i < g_place_count; i++) used[g_places[i].section] = 1;
    while (used[section]) section++;
    const Place *lights = lights_for(building, room);
    const Strengths strengths = lights ? lights->strengths : g_settings.general;
    const Mood mood = mood_for(building, room, NULL);
    g_places[g_place_count] = (Place){*building, room, section, CHOICE_SAME, CHOICE_SAME, strengths, mood, ""};
    return &g_places[g_place_count++];
}

void remove_place(Place *place) {
    *place = g_places[--g_place_count];
}

const Place *lights_for(const Building *building, int room) {
    const Place *place = find_place(building, room);
    if (!place || place->lights == CHOICE_SAME) place = find_place(building, WHOLE_BUILDING);
    return place && place->lights != CHOICE_SAME ? place : NULL;
}

const Place *filter_for(const Building *building, int room) {
    const Place *place = find_place(building, room);
    if (!place || place->filter == CHOICE_SAME) place = find_place(building, WHOLE_BUILDING);
    return place && place->filter != CHOICE_SAME ? place : NULL;
}

/* The values of the room, otherwise of its building, otherwise of all indoors, otherwise of outside */
Mood mood_for(const Building *building, int room, int *on) {
    const Place *place = building ? filter_for(building, room) : NULL;
    Choice choice = g_settings.filter_enabled ? CHOICE_OWN : CHOICE_OFF;
    Mood mood = g_settings.mood;
    if (place) choice = place->filter, mood = place->mood;
    else if (building && g_settings.indoor_filter != CHOICE_SAME) choice = g_settings.indoor_filter, mood = g_settings.indoor_mood;
    if (on) *on = choice == CHOICE_OWN;
    return mood;
}

static Strengths strengths_for(const Building *building, int room) {
    const Place *place = building ? lights_for(building, room) : NULL;
    const int enabled = place ? place->lights == CHOICE_OWN : g_settings.general_enabled;
    return !enabled ? (Strengths){1.0f, 1.0f, 1.0f} : place ? place->strengths : g_settings.general;
}

/* ----- The surroundings, for the panel ----- */

#define MOST_SEEN 512
typedef struct { float position[3]; int interior, room, is_lamp; Building building; } Seen;
static Seen g_seen[MOST_SEEN];
static int g_seen_count;
static SRWLOCK g_seen_lock = SRWLOCK_INIT;

static void remember_light(const float *position, int interior, int room, int is_lamp, const Building *building) {
    AcquireSRWLockExclusive(&g_seen_lock);
    int i = 0;
    while (i < g_seen_count && memcmp(g_seen[i].position, position, sizeof g_seen[i].position)) i++;
    if (i == g_seen_count && i < MOST_SEEN) {
        g_seen[i] = (Seen){{position[0], position[1], position[2]}, interior, room, is_lamp, *building};
        g_seen_count++;
    }
    ReleaseSRWLockExclusive(&g_seen_lock);
}

static const float *camera_position(void) {
    const uint8_t *viewport;
    memcpy(&viewport, g_base + VIEWPORTS + SCENE_VIEWPORT, sizeof viewport);
    return viewport ? (const float *)(viewport + CAMERA_POSITION) : NULL;
}

Surroundings take_surroundings(void) {
    Surroundings result = {0};
    const float *camera = camera_position();
    const Seen *closest = NULL;
    float closest_distance = 0;
    AcquireSRWLockExclusive(&g_seen_lock);
    for (int i = 0; camera && i < g_seen_count; i++) {
        float distance = 0;
        for (int j = 0; j < 3; j++) distance += (g_seen[i].position[j] - camera[j]) * (g_seen[i].position[j] - camera[j]);
        if (closest && distance >= closest_distance) continue;
        closest = &g_seen[i];
        closest_distance = distance;
    }
    Building building;
    int room;
    if (player_room(&building, &room)) {
        result = (Surroundings){.found = 1, .inside = 1, .room = room, .building = building};
        for (int i = 0; i < g_seen_count; i++) {
            if (!is_same_building(&g_seen[i].building, &building)) continue;
            const int here = g_seen[i].room == room;
            if (g_seen[i].is_lamp) result.building_lamps++, result.room_lamps += here;
            else result.building_fills++, result.room_fills += here;
        }
    } else if (closest) {
        result = (Surroundings){.found = 1, .room = closest->room, .building = closest->building, .distance = sqrtf(closest_distance)};
        for (int i = 0; i < g_seen_count; i++) {
            if (g_seen[i].interior != closest->interior) continue;
            const int here = g_seen[i].room == closest->room;
            if (g_seen[i].is_lamp) result.building_lamps++, result.room_lamps += here;
            else result.building_fills++, result.room_fills += here;
        }
    }
    g_seen_count = 0;
    ReleaseSRWLockExclusive(&g_seen_lock);
    return result;
}

/* ----- Cutscenes ----- */

/* Whether a cutscene light only lights a person. The names are from the cutscenes, for example "rimfau_0" or "sptdmtri_0".
 * Lights that start with "env" belong to the room, and those with "shd" have a shadow. */
static int is_character_light(const char *name) {
    static const char *const parts[] = {"rim", "rin_", "fil", "key", "spt", "facelight", "eyelight", "kicklight", "bouncelight", "johnlight", "elizlight", "tonylight", "stubbslight"};
    char lower[LIGHT_NAME_SIZE + 1] = {0};
    for (int i = 0; i < LIGHT_NAME_SIZE && name[i]; i++) lower[i] = name[i] >= 'A' && name[i] <= 'Z' ? (char)(name[i] + 32) : name[i];
    if (!strncmp(lower, "env", 3) || !strncmp(lower, "shd", 3)) return 0;
    for (size_t i = 0; i < sizeof parts / sizeof *parts; i++)
        if (strstr(lower, parts[i])) return 1;
    return 0;
}

static int is_cutscene_character_light(void) {
    const uint32_t entry = g_cutscene_entry;
    int32_t number;
    const char *section;
    g_cutscene_entry = 0;
    if (!entry) return 0;
    memcpy(&number, g_base + CUTSCENE_SECTION, 4);
    memcpy(&section, g_base + CUTSCENE_SECTIONS + 4 * number, 4);
    return section && is_character_light(section + entry + LIGHT_NAME);
}

/* ----- The hooks ----- */

static void *__cdecl add_light(int a, int type, int flags, const float *b, const float *c, const float *position, const float *colour,
    float intensity, int d, int e, float radius, float f, float g, float h, float i, int interior, int room, int j) {
    check_settings();
    const int is_character = is_cutscene_character_light(), is_lamp = type == POINT_LIGHT_SPOT;
    Building building;
    const int found = interior >= 0 && find_building(interior, &building);
    if (found && g_watch) remember_light(position, interior, room, is_lamp, &building);
    AcquireSRWLockShared(&g_lock);
    if (g_settings.enabled && !g_leave_unchanged) {
        if (is_character) intensity *= g_people_here;
        if (interior >= 0) {
            const Strengths strengths = strengths_for(found ? &building : NULL, room);
            intensity *= is_lamp ? strengths.lamps : strengths.fill;
        }
    }
    ReleaseSRWLockShared(&g_lock);
    return g_add_light(a, type, flags, b, c, position, colour, intensity, d, e, radius, f, g, h, i, interior, room, j);
}

/* ----- For other mods ----- */

/* A mod that gives lights a fixed strength of its own can use our values for them. It first calls leave_lights_unchanged,
 * so that no light is changed twice. All functions are cdecl. */

__declspec(dllexport) void leave_lights_unchanged(void) { g_leave_unchanged = 1; }

__declspec(dllexport) float indoor_light_strength(int interior, int room, int is_lamp) {
    Building building;
    if (interior < 0) return 1.0f;
    const int found = find_building(interior, &building);
    AcquireSRWLockShared(&g_lock);
    const Strengths strengths = g_settings.enabled ? strengths_for(found ? &building : NULL, room) : (Strengths){1.0f, 1.0f, 1.0f};
    ReleaseSRWLockShared(&g_lock);
    return is_lamp ? strengths.lamps : strengths.fill;
}

__declspec(dllexport) float cutscene_character_light_strength(void) {
    AcquireSRWLockShared(&g_lock);
    const float strength = g_settings.enabled ? g_people_here : 1.0f;
    ReleaseSRWLockShared(&g_lock);
    return strength;
}

/* The values of the mood filter for the place where the player is, in the order of g_mood_values and at most `count` of them.
 * Returns 0 when it is off there. */
__declspec(dllexport) int mood_filter_values(float *values, int count) {
    Building building;
    int room;
    InterlockedExchange(&g_has_filter, 1);
    const int inside = player_room(&building, &room);
    AcquireSRWLockShared(&g_lock);
    int on;
    const Mood mood = mood_for(inside ? &building : NULL, room, &on);
    ReleaseSRWLockShared(&g_lock);
    for (int i = 0; i < count && i < MOOD_VALUES; i++) values[i] = mood.values[i];
    return on && !g_filter_paused;
}

/* The same for mods that know only the first two values */
__declspec(dllexport) int mood_filter(float *darkness, float *orange) {
    float values[2];
    const int on = mood_filter_values(values, 2);
    *darkness = values[0];
    *orange = values[1];
    return on;
}

static void write_jump(uint8_t *at, const void *target) {
    const int32_t offset = (int32_t)((const uint8_t *)target - (at + 5));
    at[0] = 0xE9;
    memcpy(at + 1, &offset, 4);
}

/* The function that reads the mouse has one caller. We change the call and not the function, because Fusion Fix searches for the
 * code of the function. Our copy of the call sets cl while the panel is open. */
static void install_mouse(uint8_t *base, uint8_t *stub) {
    uint8_t *call = base + READ_MOUSE_CALL, *function = base + READ_MOUSE;
    const uint32_t open = (uint32_t)(uintptr_t)&g_panel_open;
    const int32_t to_stub = (int32_t)(stub - (call + 5));
    int32_t to_function;
    DWORD old;
    memcpy(&to_function, call + 1, 4);
    if (call[0] != 0xE8 || call + 5 + to_function != function) {
        log_line("The mouse also works in the game while the panel is open, because this code is changed.");
        return;
    }
    memcpy(stub, "\x0A\x0D", 2); /* or cl, [g_panel_open] */
    memcpy(stub + 2, &open, 4);
    write_jump(stub + 6, function);
    if (!VirtualProtect(call, 5, PAGE_EXECUTE_READWRITE, &old)) return;
    memcpy(call + 1, &to_stub, 4);
    VirtualProtect(call, 5, old, &old);
}

/* The game can use the mouse exclusively. Then no window receives it. */
void release_mouse(void) {
    void *device;
    memcpy(&device, g_base + MOUSE_DEVICE, sizeof device);
    if (!device) return;
    void **functions = *(void ***)device;
    ((HRESULT(WINAPI *)(void *))functions[8])(device); /* IDirectInputDevice8::Unacquire */
}

static const char *install(uint8_t *base) {
    static const uint8_t prologue[PROLOGUE_SIZE] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0}; /* push ebp; mov ebp, esp; and esp, -16 */
    static const uint8_t models[7] = {0x0F, 0xB7, 0x46, 0x46, 0x8B, 0x3C, 0x85};
    const IMAGE_NT_HEADERS32 *headers = (const void *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const uint32_t pool = (uint32_t)(uintptr_t)(base + INTERIOR_POOL);
    static const uint8_t cutscene_code[CUTSCENE_CODE_SIZE] = {0xF3, 0x0F, 0x10, 0x45, 0x08}; /* movss xmm0, [ebp+8] */
    const uint32_t sections = (uint32_t)(uintptr_t)(base + CUTSCENE_SECTIONS), entry_variable = (uint32_t)(uintptr_t)&g_cutscene_entry;
    uint8_t *function = base + ADD_LIGHT, *cutscene = base + CUTSCENE_LIGHT;
    DWORD old;
    if (headers->OptionalHeader.SizeOfImage < INTERIOR_POOL + 4 || memcmp(base + INTERIOR_POOL_CODE + 2, &pool, 4) || memcmp(base + MODEL_CODE, models, sizeof models))
        return "Not GTA IV 1.2.0.59. Nothing was changed.";
    if (memcmp(function, prologue, PROLOGUE_SIZE)) return "Another mod has changed the function for the lights. Nothing was changed.";

    uint8_t *start = VirtualAlloc(NULL, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!start || !VirtualProtect(function, PROLOGUE_SIZE, PAGE_EXECUTE_READWRITE, &old)) return "Windows did not allow the change. Nothing was changed.";
    memcpy(start, prologue, PROLOGUE_SIZE);
    write_jump(start + PROLOGUE_SIZE, function + PROLOGUE_SIZE);
    g_add_light = (AddLight)start;
    g_interiors = (Pool **)(base + INTERIOR_POOL);
    memcpy(&g_models, base + MODEL_CODE + sizeof models, 4);
    g_base = base;
    const uint32_t players = (uint32_t)(uintptr_t)(base + PLAYERS);
    g_knows_room = !memcmp(base + PLAYER_CODE, "\x8B\x04\x85", 3) && !memcmp(base + PLAYER_CODE + 3, &players, 4) && !memcmp(base + ROOM_CODE, "\x8B\x88\xB0\x00\x00\x00", 6);
    if (!g_knows_room) log_line("The room of the player is not known, because this code is changed. We use the closest indoor light.");
    write_jump(function, add_light);
    function[5] = 0x90;
    VirtualProtect(function, PROLOGUE_SIZE, old, &old);

    /* Just before the game adds a cutscene light, we store its entry: mov [g_cutscene_entry], esi, and then the original code. */
    if (memcmp(cutscene, cutscene_code, CUTSCENE_CODE_SIZE) || memcmp(cutscene + 0x1A, &sections, 4)) log_line("The lights of cutscenes stay as they are, because this code is changed.");
    else if (VirtualProtect(cutscene, CUTSCENE_CODE_SIZE, PAGE_EXECUTE_READWRITE, &old)) {
        uint8_t *stub = start + 32;
        stub[0] = 0x89, stub[1] = 0x35;
        memcpy(stub + 2, &entry_variable, 4);
        memcpy(stub + 6, cutscene_code, CUTSCENE_CODE_SIZE);
        write_jump(stub + 6 + CUTSCENE_CODE_SIZE, cutscene + CUTSCENE_CODE_SIZE);
        write_jump(cutscene, stub);
        VirtualProtect(cutscene, CUTSCENE_CODE_SIZE, old, &old);
    }
    install_mouse(base, start + 64);
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);
    return NULL;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    char path[MAX_PATH], text[96];
    (void)reserved;
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    GetModuleFileNameA(self, path, sizeof path);
    char *dot = strrchr(path, '.');
    if (dot) *dot = 0;
    snprintf(g_ini, sizeof g_ini, "%s.ini", path);
    snprintf(g_log, sizeof g_log, "%s.log", path);
    DeleteFileA(g_log);
    g_settings_time = settings_time();
    read_settings();
    const char *problem = install((uint8_t *)GetModuleHandleA(NULL));
    snprintf(text, sizeof text, "On, with separate values for %d places.", g_place_count);
    log_line(problem ? problem : text);
    if (!problem) CloseHandle(CreateThread(NULL, 0, panel_thread, NULL, 0, NULL));
    return TRUE;
}
