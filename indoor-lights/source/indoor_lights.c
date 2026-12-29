/* AppRecipes.IndoorLights.asi: changes the strength of the indoor lights in GTA IV Complete Edition 1.2.0.59, with
 * separate values for single buildings, rooms and cutscenes.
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
#define CUTSCENE_STATE 0xE9475C    /* 0 without a cutscene, and FIRST_PLAYING to LAST_PLAYING while one is on the screen */
#define CUTSCENE_STATE_CODE 0x5C37D0 /* cmp dword ptr [the state], 0 */
#define CUTSCENE_NAME 0xE95764
#define CUTSCENE_NAME_CODE 0x5C9213 /* push the name */
#define VIEWPORTS 0xD8D7F0
#define READ_KEYBOARD_CALL 0x29F0D1 /* the only call of the function that reads the keyboard */
#define KEYBOARD_CODE 0x29EB73     /* mov [the number of the newest state], edx; mov byte ptr [eax + the two states], 0 */
#define KEYBOARD_NEWEST 0x14B7DA0  /* 0 or 1 */
#define KEYBOARD_STATES 0x14B7A90  /* two states of 256 keys, with the numbers of DirectInput */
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
#define FIRST_PLAYING 8
#define LAST_PLAYING 11
#define FILE_FORMAT 2 /* since 2, a place has a value in the file only when the player has chosen it */

typedef struct {
    uint8_t *objects, *flags; /* a flag is 0x80 when the slot is free, otherwise the reuse counter of the slot */
    int32_t size, entry_size;
} Pool;

/* The start of each interior in the list. */
typedef struct {
    uint8_t unused[0x10];
    float position[3];
    uint8_t unused_too[0x20 - 0x1C];
    const float (*matrix)[4]; /* four rows: the directions of the three axes, and the position */
    uint8_t unused_also[0x2E - 0x24];
    int16_t model;
    uint8_t unused_more[0xA0 - 0x30];
    float lowest[4], highest[4]; /* the box around the interior, along its own axes */
} Interior;

typedef void *(__cdecl *AddLight)(int, int type, int flags, const float *, const float *, const float *position, const float *colour,
    float intensity, int, int, float radius, float, float, float, float, int interior, int room, int);

static AddLight g_add_light;
static Pool **g_interiors;
static uint8_t **g_models;
static char g_ini[MAX_PATH], g_log[MAX_PATH];
static uint8_t *g_base;
static int g_knows_room; /* the code for the room of the player is the known one */
static int g_knows_cutscene; /* the same for the name and the state of the cutscene */
static uint32_t g_cutscene_entry; /* set just before the game adds this light */
Place g_places[MAX_PLACES];
int g_place_count;
Preset g_presets[MAX_PRESETS];
int g_preset_count;
static FILETIME g_settings_time;
static char g_in_file[MAX_PLACES + 1]; /* the numbers of the [PlaceN] sections in the file */
static int g_saving;
static int g_leave_unchanged; /* set by a mod that uses the values itself */
SRWLOCK g_lock = SRWLOCK_INIT;
Settings g_settings;
volatile LONG g_watch, g_panel_open, g_has_filter, g_has_colours, g_filter_paused;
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

/* The filter does not change any more with a darkness above 1. */
const PictureValue g_mood_values[MOOD_VALUES] = {
    [DARKNESS] = {"Darkness", "Darker shadows", 0.55f, 0, 1}, [ORANGE] = {"Orange", "Game's colour", 1, 0, STRONGEST_FILTER}, [BRIGHTNESS] = {"Brightness", "Brightness", 1, 0, STRONGEST_FILTER},
    [CONTRAST] = {"Contrast", "Contrast", 1, 0, STRONGEST_FILTER}, [LAMP_COLOUR] = {"LampColour", "Lamp colour", 1, 0, STRONGEST_FILTER}};

const PictureValue g_colour_values[COLOUR_VALUES] = {
    [WARMTH] = {"BlueToOrange", "Blue / Orange", 0, -1, 1}, [TINT] = {"GreenToPink", "Green / Pink", 0, -1, 1}, [COLOUR_STRENGTH] = {"ColourStrength", "Colour strength", 1, 0, 3},
    [DARK_X] = {"DarkPartsX", "", 0, -1, 1}, [DARK_Y] = {"DarkPartsY", "", 0, -1, 1}, [BRIGHT_X] = {"BrightPartsX", "", 0, -1, 1}, [BRIGHT_Y] = {"BrightPartsY", "", 0, -1, 1}};

static Colours no_colours(void) {
    Colours colours;
    for (int i = 0; i < COLOUR_VALUES; i++) colours.values[i] = g_colour_values[i].usual;
    return colours;
}

static Colours read_colours(const char *section) {
    Colours colours;
    for (int i = 0; i < COLOUR_VALUES; i++) {
        const PictureValue *value = &g_colour_values[i];
        colours.values[i] = fmaxf(value->weakest, fminf(value->strongest, read_number(section, value->key, value->usual)));
    }
    return colours;
}

static Mood read_mood(const char *section, const Mood *otherwise) {
    Mood mood;
    for (int i = 0; i < MOOD_VALUES; i++) {
        const PictureValue *value = &g_mood_values[i];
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

static int has_value(const char *section, const char *key) {
    char text[2];
    return GetPrivateProfileStringA(section, key, "", text, sizeof text, g_ini) > 0;
}

/* Older versions wrote all values of a place, also those that the player never chose. There, values count as chosen when they are
 * in use or differ from the general ones. */
static int is_chosen(int format, const char *section, const char *key, Choice choice, const void *values, const void *general, size_t size) {
    return choice == CHOICE_OWN || (has_value(section, key) && (format >= FILE_FORMAT || memcmp(values, general, size)));
}

static void read_presets(void) {
    char section[16];
    g_preset_count = 0;
    for (int i = 1; i <= MAX_PRESETS; i++) {
        Preset *preset = &g_presets[g_preset_count];
        snprintf(section, sizeof section, "Preset%d", i);
        if (!GetPrivateProfileStringA(section, "Name", "", preset->name, sizeof preset->name, g_ini)) continue;
        preset->colours = read_colours(section);
        g_preset_count++;
    }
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
    const int format = GetPrivateProfileIntA("General", "Format", 1, g_ini);
    g_settings.indoor_mood = read_mood("Indoors", &g_settings.mood);
    g_settings.has_indoor_mood = is_chosen(format, "Indoors", "Darkness", g_settings.indoor_filter, &g_settings.indoor_mood, &g_settings.mood, sizeof(Mood));
    read_presets();
    g_place_count = 0;
    memset(g_in_file, 0, sizeof g_in_file);
    for (int i = 1; i <= MAX_PLACES; i++) {
        snprintf(section, sizeof section, "Place%d", i);
        GetPrivateProfileStringA(section, "Model", "", text, sizeof text, g_ini);
        const uint32_t model = strtoul(text, NULL, 0);
        Place *place = &g_places[g_place_count];
        *place = (Place){
            .building = {model, {read_number(section, "X", 0), read_number(section, "Y", 0), read_number(section, "Z", 0)}},
            .room = GetPrivateProfileIntA(section, "Room", WHOLE_BUILDING, g_ini), .section = i,
            .choices = {read_choice(section, "Enabled", CHOICE_OWN), read_choice(section, "Filter", CHOICE_OFF), read_choice(section, "Colours", CHOICE_SAME)},
            .strengths = read_strengths(section, g_settings.general), .mood = read_mood(section, &g_settings.mood),
            .colours = read_colours(section), .has_colours = has_value(section, g_colour_values[0].key)};
        if (!model) GetPrivateProfileStringA(section, "Cutscene", "", place->cutscene, sizeof place->cutscene, g_ini);
        if (place->cutscene[0] && GetPrivateProfileIntA(section, "Filter", 0, g_ini) == CHOICE_BUILDING) place->choices[PART_FILTER] = CHOICE_BUILDING;
        if (!model && !place->cutscene[0]) continue; /* a place that was removed leaves a gap */
        g_place_count++;
        g_in_file[i] = 1;
        place->has_strengths = is_chosen(format, section, "Fill", place->choices[PART_LIGHTS], &place->strengths, &g_settings.general, sizeof(Strengths));
        place->has_mood = is_chosen(format, section, "Darkness", place->choices[PART_FILTER], &place->mood, &g_settings.mood, sizeof(Mood));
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

/* NULL removes the values. */
static void write_mood(const char *section, const Mood *mood) {
    for (int i = 0; i < MOOD_VALUES; i++) {
        if (mood) write_number(section, g_mood_values[i].key, mood->values[i]);
        else WritePrivateProfileStringA(section, g_mood_values[i].key, NULL, g_ini);
    }
}

/* NULL removes the values. */
static void write_colours(const char *section, const Colours *colours) {
    for (int i = 0; i < COLOUR_VALUES; i++) {
        if (colours) write_number(section, g_colour_values[i].key, colours->values[i]);
        else WritePrivateProfileStringA(section, g_colour_values[i].key, NULL, g_ini);
    }
}

static void write_strengths(const char *section, const Strengths *strengths) {
    static const char *const keys[] = {"Fill", "Lamps", "People"};
    if (!strengths) {
        for (int i = 0; i < 3; i++) WritePrivateProfileStringA(section, keys[i], NULL, g_ini);
        return;
    }
    write_number(section, keys[0], strengths->fill);
    write_number(section, keys[1], strengths->lamps);
    write_number(section, keys[2], strengths->people);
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

/* A place without a choice, a value or a name */
static int is_empty(const Place *place) {
    for (int i = 0; i < PARTS; i++)
        if (place->choices[i] != CHOICE_SAME) return 0;
    return !place->has_strengths && !place->has_mood && !place->has_colours && !place->name[0];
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

    write_number("General", "Format", FILE_FORMAT);
    WritePrivateProfileStringA("General", "Enabled", settings.enabled ? "1" : "0", g_ini);
    WritePrivateProfileStringA("General", "EverywhereElse", settings.general_enabled ? "1" : "0", g_ini);
    write_number("General", "Fill", settings.general.fill);
    write_number("General", "Lamps", settings.general.lamps);
    write_number("General", "CutsceneCharacterLights", settings.general.people);
    write_number("General", "PanelSize", settings.panel_size);
    WritePrivateProfileStringA("General", "Filter", settings.filter_enabled ? "1" : "0", g_ini);
    write_mood("General", &settings.mood);
    write_number("Indoors", "Filter", settings.indoor_filter);
    write_mood("Indoors", settings.has_indoor_mood ? &settings.indoor_mood : NULL);
    for (int i = 0; i < count; i++) {
        static const char *const axes[] = {"X", "Y", "Z"};
        const Place *place = &places[i];
        if (is_empty(place)) continue;
        used[place->section] = 1;
        snprintf(section, sizeof section, "Place%d", place->section);
        WritePrivateProfileStringA(section, "Name", place->name, g_ini);
        if (place->cutscene[0]) WritePrivateProfileStringA(section, "Cutscene", place->cutscene, g_ini);
        else {
            snprintf(text, sizeof text, "0x%08X", (unsigned)place->building.model);
            WritePrivateProfileStringA(section, "Model", text, g_ini);
            for (int j = 0; j < 3; j++) {
                snprintf(text, sizeof text, "%.2f", place->building.position[j]);
                WritePrivateProfileStringA(section, axes[j], text, g_ini);
            }
            snprintf(text, sizeof text, "%d", place->room);
            WritePrivateProfileStringA(section, "Room", text, g_ini);
        }
        write_number(section, "Enabled", place->choices[PART_LIGHTS]);
        write_number(section, "Filter", place->choices[PART_FILTER]);
        write_mood(section, place->has_mood ? &place->mood : NULL);
        write_strengths(section, place->has_strengths ? &place->strengths : NULL);
        write_number(section, "Colours", place->choices[PART_COLOURS]);
        write_colours(section, place->has_colours ? &place->colours : NULL);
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

void save_presets(void) {
    static Preset presets[MAX_PRESETS];
    char section[16];
    AcquireSRWLockExclusive(&g_lock);
    const int count = g_preset_count;
    memcpy(presets, g_presets, sizeof presets);
    g_saving = 1;
    ReleaseSRWLockExclusive(&g_lock);
    for (int i = 0; i < MAX_PRESETS; i++) {
        snprintf(section, sizeof section, "Preset%d", i + 1);
        if (i < count) {
            WritePrivateProfileStringA(section, "Name", presets[i].name, g_ini);
            write_colours(section, &presets[i].colours);
        } else if (has_value(section, "Name")) WritePrivateProfileStringA(section, NULL, NULL, g_ini);
    }
    AcquireSRWLockExclusive(&g_lock);
    g_settings_time = settings_time(); /* reading the file again would remove the unsaved changes */
    g_saving = 0;
    ReleaseSRWLockExclusive(&g_lock);
}

/* ----- Presets ----- */

static int has_preset(const char *name) {
    for (int i = 0; i < g_preset_count; i++)
        if (!strcmp(g_presets[i].name, name)) return 1;
    return 0;
}

Preset *add_preset(const Colours *colours) {
    if (g_preset_count == MAX_PRESETS) return NULL;
    Preset preset = {.colours = *colours};
    int number = 1;
    do snprintf(preset.name, sizeof preset.name, "Preset %d", number++);
    while (has_preset(preset.name));
    g_presets[g_preset_count] = preset;
    return &g_presets[g_preset_count++];
}

void remove_preset(int number) {
    g_preset_count--;
    memmove(&g_presets[number], &g_presets[number + 1], (size_t)(g_preset_count - number) * sizeof *g_presets);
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

/* Copies the name of the cutscene that is on the screen, or "". The game sets the name earlier, while it loads the cutscene. */
static void playing_cutscene(char name[CUTSCENE_NAME_SIZE]) {
    int32_t state;
    name[0] = 0;
    if (!g_knows_cutscene) return;
    memcpy(&state, g_base + CUTSCENE_STATE, sizeof state);
    if (state < FIRST_PLAYING || state > LAST_PLAYING) return;
    const char *from = (const char *)g_base + CUTSCENE_NAME;
    int i = 0;
    for (; i < CUTSCENE_NAME_SIZE - 1 && from[i]; i++) {
        const char letter = from[i] >= 'A' && from[i] <= 'Z' ? (char)(from[i] + 32) : from[i];
        if (!((letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9') || letter == '_' || letter == '-')) break;
        name[i] = letter;
    }
    name[i] = 0;
}

static const float *camera_position(void);
static volatile LONG g_scene_room; /* the room around the camera during a cutscene */

/* The smallest interior that contains the camera */
static int camera_building(Building *building) {
    const float MARGIN = 0.5f; /* metres. A camera can be inside a wall */
    const Pool *pool = *g_interiors;
    const float *camera = camera_position();
    const Interior *found = NULL;
    float smallest = 0;
    if (!pool || !pool->objects || !pool->flags || !camera) return 0;
    for (int slot = 0; slot < pool->size; slot++) {
        const Interior *entry = (const void *)(pool->objects + slot * pool->entry_size);
        if (pool->flags[slot] & 0x80 || !entry->matrix) continue; /* 0x80: not in use */
        float volume = 1;
        int inside = 1;
        for (int i = 0; i < 3; i++) {
            float along = 0;
            for (int j = 0; j < 3; j++) along += (camera[j] - entry->position[j]) * entry->matrix[i][j];
            inside &= along > entry->lowest[i] - MARGIN && along < entry->highest[i] + MARGIN;
            volume *= entry->highest[i] - entry->lowest[i];
        }
        if (inside && (!found || volume < smallest)) found = entry, smallest = volume;
    }
    return found && describe_interior(found, building);
}

/* The building and room that count at the moment, or 0 outside. During a cutscene, the game can keep the player somewhere else, so
 * there the camera counts. */
static int current_room(const char *cutscene, Building *building, int *room) {
    if (cutscene[0] && camera_building(building)) {
        *room = g_scene_room;
        return 1;
    }
    return player_room(building, room);
}

static int is_same_building(const Building *a, const Building *b) {
    float distance = 0;
    for (int i = 0; i < 3; i++) distance += (a->position[i] - b->position[i]) * (a->position[i] - b->position[i]);
    return a->model == b->model && distance < SAME_POSITION * SAME_POSITION;
}

Place *find_place(const Building *building, int room) {
    for (int i = 0; building && i < g_place_count; i++)
        if (!g_places[i].cutscene[0] && g_places[i].room == room && is_same_building(&g_places[i].building, building)) return &g_places[i];
    return NULL;
}

Place *find_cutscene(const char *cutscene) {
    for (int i = 0; cutscene[0] && i < g_place_count; i++)
        if (!strcmp(g_places[i].cutscene, cutscene)) return &g_places[i];
    return NULL;
}

/* A new place has no values and no choice of its own yet. */
static Place *new_place(void) {
    char used[MAX_PLACES + 2] = {0};
    int section = 1;
    if (g_place_count == MAX_PLACES) return NULL;
    for (int i = 0; i < g_place_count; i++) used[g_places[i].section] = 1;
    while (used[section]) section++;
    g_places[g_place_count] = (Place){.room = WHOLE_BUILDING, .section = section, .choices = {CHOICE_SAME, CHOICE_SAME, CHOICE_SAME}, .colours = no_colours()};
    return &g_places[g_place_count++];
}

Place *add_place(const Building *building, int room) {
    Place *place = new_place();
    if (place) place->building = *building, place->room = room;
    return place;
}

Place *add_cutscene(const char *cutscene) {
    Place *place = new_place();
    if (place) snprintf(place->cutscene, sizeof place->cutscene, "%s", cutscene);
    return place;
}

const Place *place_for(Part part, const char *cutscene, const Building *building, int room) {
    const Place *const places[] = {find_cutscene(cutscene), find_place(building, room), find_place(building, WHOLE_BUILDING)};
    for (int i = 0; i < 3; i++)
        if (places[i] && places[i]->choices[part] != CHOICE_SAME) return places[i];
    return NULL;
}

const Place *filter_in_use(const char *cutscene, int *inside) {
    Building building;
    int room;
    const Place *own = find_cutscene(cutscene);
    const int like_building = own && own->choices[PART_FILTER] == CHOICE_BUILDING;
    *inside = like_building ? current_room(cutscene, &building, &room) : player_room(&building, &room);
    return place_for(PART_FILTER, like_building ? "" : cutscene, *inside ? &building : NULL, room);
}

/* The values of the cutscene, otherwise of the room, its building, all indoors and at last of outside */
Mood mood_in_use(const char *cutscene, int *on) {
    int inside;
    const Place *place = filter_in_use(cutscene, &inside);
    Choice choice = g_settings.filter_enabled ? CHOICE_OWN : CHOICE_OFF;
    Mood mood = g_settings.mood;
    if (place) choice = place->choices[PART_FILTER], mood = place->mood;
    else if (inside && g_settings.indoor_filter != CHOICE_SAME) choice = g_settings.indoor_filter, mood = g_settings.indoor_mood;
    *on = choice == CHOICE_OWN;
    return mood;
}

Colours colours_for(const char *cutscene, const Building *building, int room) {
    const Place *place = place_for(PART_COLOURS, cutscene, building, room);
    return place && place->choices[PART_COLOURS] == CHOICE_OWN ? place->colours : no_colours();
}

static Strengths strengths_for(const char *cutscene, const Building *building, int room) {
    const Place *place = place_for(PART_LIGHTS, cutscene, building, room);
    const int enabled = place ? place->choices[PART_LIGHTS] == CHOICE_OWN : g_settings.general_enabled;
    return !enabled ? (Strengths){1.0f, 1.0f, 1.0f} : place ? place->strengths : g_settings.general;
}

/* The places whose values a place without values takes over: for a cutscene the room and the building, for a room the building */
static void next_places(const Place *place, const Building *building, int room, const Place *next[2]) {
    next[0] = place->cutscene[0] ? find_place(building, room) : NULL;
    next[1] = place->cutscene[0] || place->room != WHOLE_BUILDING ? find_place(building, WHOLE_BUILDING) : NULL;
}

void use_own_strengths(Place *place, const Building *building, int room) {
    const Place *next[2];
    place->choices[PART_LIGHTS] = CHOICE_OWN;
    if (place->has_strengths) return;
    place->has_strengths = 1;
    place->strengths = g_settings.general;
    next_places(place, building, room, next);
    for (int i = 1; i >= 0; i--)
        if (next[i] && next[i]->has_strengths && next[i]->choices[PART_LIGHTS] != CHOICE_SAME) place->strengths = next[i]->strengths;
}

void use_own_mood(Place *place, const Building *building, int room) {
    const Place *next[2];
    place->choices[PART_FILTER] = CHOICE_OWN;
    if (place->has_mood) return;
    place->has_mood = 1;
    place->mood = building && g_settings.has_indoor_mood && g_settings.indoor_filter != CHOICE_SAME ? g_settings.indoor_mood : g_settings.mood;
    next_places(place, building, room, next);
    for (int i = 1; i >= 0; i--)
        if (next[i] && next[i]->has_mood && next[i]->choices[PART_FILTER] != CHOICE_SAME) place->mood = next[i]->mood;
}

void use_own_colours(Place *place, const Building *building, int room) {
    const Place *next[2];
    place->choices[PART_COLOURS] = CHOICE_OWN;
    if (place->has_colours) return;
    place->has_colours = 1;
    next_places(place, building, room, next);
    for (int i = 1; i >= 0; i--)
        if (next[i] && next[i]->has_colours && next[i]->choices[PART_COLOURS] != CHOICE_SAME) place->colours = next[i]->colours;
}

void use_own_indoor_mood(void) {
    g_settings.indoor_filter = CHOICE_OWN;
    if (!g_settings.has_indoor_mood) g_settings.indoor_mood = g_settings.mood;
    g_settings.has_indoor_mood = 1;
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
    char cutscene[CUTSCENE_NAME_SIZE];
    playing_cutscene(cutscene);
    if (cutscene[0] && camera_building(&building)) { /* the closest light of this building tells the room */
        const Seen *light = NULL;
        for (int i = 0; i < g_seen_count; i++) {
            float distance = 0;
            for (int j = 0; j < 3; j++) distance += (g_seen[i].position[j] - camera[j]) * (g_seen[i].position[j] - camera[j]);
            if (!is_same_building(&g_seen[i].building, &building) || (light && distance >= closest_distance)) continue;
            light = &g_seen[i];
            closest_distance = distance;
        }
        if (light) InterlockedExchange(&g_scene_room, light->room);
    }
    if (current_room(cutscene, &building, &room)) {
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
    strcpy(result.cutscene, cutscene);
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

/* Take the lock before this. */
static float people_strength(const char *cutscene) {
    const Place *place = find_cutscene(cutscene);
    if (!place || place->choices[PART_LIGHTS] == CHOICE_SAME) return g_people_here;
    return place->choices[PART_LIGHTS] == CHOICE_OWN ? place->strengths.people : 1.0f;
}

/* ----- The hooks ----- */

static void *__cdecl add_light(int a, int type, int flags, const float *b, const float *c, const float *position, const float *colour,
    float intensity, int d, int e, float radius, float f, float g, float h, float i, int interior, int room, int j) {
    check_settings();
    const int is_character = is_cutscene_character_light(), is_lamp = type == POINT_LIGHT_SPOT;
    Building building;
    const int found = interior >= 0 && find_building(interior, &building);
    if (found && g_watch) remember_light(position, interior, room, is_lamp, &building);
    char cutscene[CUTSCENE_NAME_SIZE];
    playing_cutscene(cutscene);
    AcquireSRWLockShared(&g_lock);
    if (g_settings.enabled && !g_leave_unchanged) {
        if (is_character) intensity *= people_strength(cutscene);
        if (interior >= 0) {
            const Strengths strengths = strengths_for(cutscene, found ? &building : NULL, room);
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
    char cutscene[CUTSCENE_NAME_SIZE];
    playing_cutscene(cutscene);
    AcquireSRWLockShared(&g_lock);
    const Strengths strengths = g_settings.enabled ? strengths_for(cutscene, found ? &building : NULL, room) : (Strengths){1.0f, 1.0f, 1.0f};
    ReleaseSRWLockShared(&g_lock);
    return is_lamp ? strengths.lamps : strengths.fill;
}

__declspec(dllexport) float cutscene_character_light_strength(void) {
    char cutscene[CUTSCENE_NAME_SIZE];
    playing_cutscene(cutscene);
    AcquireSRWLockShared(&g_lock);
    const float strength = g_settings.enabled ? people_strength(cutscene) : 1.0f;
    ReleaseSRWLockShared(&g_lock);
    return strength;
}

/* The values of the mood filter for the place where the player is, in the order of g_mood_values, and then the colours, in the
 * order of g_colour_values. We write at most `count` values. Returns 0 when the mood filter is off there. The colours also apply
 * then. */
__declspec(dllexport) int mood_filter_values(float *values, int count) {
    Building building;
    int room;
    InterlockedExchange(&g_has_filter, 1);
    if (count > MOOD_VALUES) InterlockedExchange(&g_has_colours, 1);
    char cutscene[CUTSCENE_NAME_SIZE];
    playing_cutscene(cutscene);
    const int inside = current_room(cutscene, &building, &room);
    AcquireSRWLockShared(&g_lock);
    int on;
    const Mood mood = mood_in_use(cutscene, &on);
    const Colours colours = colours_for(cutscene, inside ? &building : NULL, room);
    ReleaseSRWLockShared(&g_lock);
    for (int i = 0; i < count && i < MOOD_VALUES + COLOUR_VALUES; i++) values[i] = i < MOOD_VALUES ? mood.values[i] : colours.values[i - MOOD_VALUES];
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

#define KEY_COUNT 256
#define DOWN 0x80
static void (*g_read_keyboard)(void);

static int is_function_key(int key) { return (key >= 0x3B && key <= 0x44) || key == 0x57 || key == 0x58; } /* F1 to F12 */

/* The game reads the keyboard, and then we take out the keys while the panel is open. The keyboard hook of the panel already keeps
 * them from the game, but Windows passes them on when the hook answers late. A key that is down when the panel closes stays out
 * until the player releases it, for example Escape. */
static void read_keyboard(void) {
    static uint8_t held[KEY_COUNT];
    int32_t newest;
    g_read_keyboard();
    memcpy(&newest, g_base + KEYBOARD_NEWEST, sizeof newest);
    uint8_t *keys = g_base + KEYBOARD_STATES + (newest & 1) * KEY_COUNT;
    for (int i = 0; i < KEY_COUNT; i++) {
        const int down = keys[i] & DOWN;
        held[i] = down && !is_function_key(i) && (g_panel_open || held[i]);
        if (held[i]) keys[i] = 0;
    }
}

static void install_keyboard(uint8_t *base) {
    const uint32_t newest = (uint32_t)(uintptr_t)(base + KEYBOARD_NEWEST), states = (uint32_t)(uintptr_t)(base + KEYBOARD_STATES);
    const uint8_t *code = base + KEYBOARD_CODE;
    uint8_t *call = base + READ_KEYBOARD_CALL;
    int32_t offset;
    DWORD old;
    if (call[0] != 0xE8 || memcmp(code, "\x89\x15", 2) || memcmp(code + 2, &newest, 4) || memcmp(code + 6, "\xC6\x80", 2) || memcmp(code + 8, &states, 4)) {
        log_line("Only the keyboard hook keeps the keys from the game while the panel is open, because this code is changed.");
        return;
    }
    memcpy(&offset, call + 1, 4);
    g_read_keyboard = (void (*)(void))(call + 5 + offset);
    if (!VirtualProtect(call, 5, PAGE_EXECUTE_READWRITE, &old)) return;
    offset = (int32_t)((uint8_t *)read_keyboard - (call + 5));
    memcpy(call + 1, &offset, 4);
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
    const uint32_t state = (uint32_t)(uintptr_t)(base + CUTSCENE_STATE), name = (uint32_t)(uintptr_t)(base + CUTSCENE_NAME);
    g_knows_cutscene = !memcmp(base + CUTSCENE_STATE_CODE, "\x83\x3D", 2) && !memcmp(base + CUTSCENE_STATE_CODE + 2, &state, 4) && base[CUTSCENE_NAME_CODE] == 0x68 && !memcmp(base + CUTSCENE_NAME_CODE + 1, &name, 4);
    if (!g_knows_cutscene) log_line("Cutscenes have no values of their own, because this code is changed.");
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
    install_keyboard(base);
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
