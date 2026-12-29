/* What the light code and the panel share.
 * Copyright (C) 2026 João Ricardo Lourenço. GNU General Public License, version 3, see the file LICENSE. */
#pragma once
#include <windows.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WHOLE_BUILDING (-1)
#define STRONGEST 100.0f /* of a light */
#define STRONGEST_FILTER 10.0f
#define MAX_PLACES 256
#define MAX_PRESETS 100
#define NAME_SIZE 48
#define CUTSCENE_NAME_SIZE 24

/* people: the lights that only light people in cutscenes */
typedef struct { float lamps, fill, people; } Strengths;
typedef struct { uint32_t model; float position[3]; } Building;
/* What a place does with the lights, the mood filter and the colours. SAME: like the next one of this list that has a choice: cutscene,
 * room, building, all indoors. */
/* Only the filter of a cutscene has CHOICE_BUILDING, which is the filter of the room and building around the camera. With SAME, a
 * cutscene has the filter of the place where the game keeps the player, which is mostly outside. */
typedef enum { CHOICE_OFF, CHOICE_OWN, CHOICE_SAME, CHOICE_BUILDING } Choice;
typedef enum { PART_LIGHTS, PART_FILTER, PART_COLOURS, PARTS } Part;

/* The mood filter is a picture effect of a ray tracing mod. That mod asks us for its values, see mood_filter. */
enum { DARKNESS, ORANGE, BRIGHTNESS, CONTRAST, LAMP_COLOUR, MOOD_VALUES };
typedef struct { float values[MOOD_VALUES]; } Mood;
/* usual: the value with which the filter looks as it was made, or with which a colour does not change */
typedef struct { const char *key, *label; float usual, weakest, strongest; } PictureValue;
extern const PictureValue g_mood_values[MOOD_VALUES];

/* Colours that the player chooses for the picture. The same mod asks us for them. They also apply where the mood filter is off.
 * The last four are two points on a colour wheel, one for the dark and one for the bright parts of the picture. In the middle of
 * the wheel, at 0, nothing changes. The angle is the colour, and the distance from the middle is the strength, at most 1. */
enum { WARMTH, TINT, COLOUR_STRENGTH, DARK_X, DARK_Y, BRIGHT_X, BRIGHT_Y, COLOUR_VALUES };
typedef struct { float values[COLOUR_VALUES]; } Colours;
extern const PictureValue g_colour_values[COLOUR_VALUES];

/* A room, a building or a cutscene with a choice of its own. A place keeps its values while it has another choice, so that the
 * player can switch between them. section: the number in [PlaceN] */
typedef struct {
    Building building;
    char cutscene[CUTSCENE_NAME_SIZE]; /* empty for rooms and buildings */
    int room, section;
    Choice choices[PARTS];
    int has_strengths, has_mood, has_colours; /* off until the player chooses own values for the first time */
    Strengths strengths;
    Mood mood;
    Colours colours;
    char name[NAME_SIZE];
} Place;

/* Colours that the player has stored under a name. Loading a preset copies them, so later changes of a place do not change the
 * preset. */
typedef struct { char name[NAME_SIZE]; Colours colours; } Preset;

/* The room with the indoor light that is closest to the camera, and the lights there. */
typedef struct {
    int found, room;
    float distance; /* from the camera to that light */
    int inside;     /* the player is in this room, or the camera during a cutscene */
    Building building;
    int room_lamps, room_fills, building_lamps, building_fills;
    char cutscene[CUTSCENE_NAME_SIZE]; /* that is playing, otherwise empty */
} Surroundings;

typedef struct {
    int enabled, menu_key, filter_key;
    float panel_size;
    int general_enabled; /* off: places without values of their own stay as they are in the game */
    Strengths general;
    int filter_enabled; /* outside */
    Mood mood;
    Choice indoor_filter; /* for all rooms and buildings without a choice of their own. SAME: like outside */
    int has_indoor_mood;
    Mood indoor_mood;
} Settings;

/* Take this lock for g_settings and the places. */
extern SRWLOCK g_lock;
extern Place g_places[MAX_PLACES];
extern int g_place_count;
extern Preset g_presets[MAX_PRESETS];
extern int g_preset_count;
extern Settings g_settings;
__declspec(dllexport) extern volatile LONG g_watch; /* set while somebody needs the surroundings */

__declspec(dllexport) extern volatile LONG g_panel_open; /* while it is set, the mouse does nothing in the game */
extern volatile LONG g_filter_paused; /* the player has switched the filter off everywhere, until the game is closed */
extern volatile LONG g_has_filter; /* set when a mod has asked for the values of the filter */
extern volatile LONG g_has_colours; /* the same for the colours, which older versions of that mod do not know */
extern volatile float g_people_here; /* strength of the lights on people at the place around the camera, without the cutscene */

/* Take the lock before these. A cutscene is "" when none is playing, and a building is NULL outside. */
Place *find_place(const Building *building, int room);
Place *find_cutscene(const char *cutscene);
Place *add_place(const Building *building, int room);
Place *add_cutscene(const char *cutscene);
/* The cutscene, room or building whose choice applies, otherwise NULL */
const Place *place_for(Part part, const char *cutscene, const Building *building, int room);
/* The place whose filter is in use, or NULL for all indoors (inside is 1) or outside (0) */
const Place *filter_in_use(const char *cutscene, int *inside);
Mood mood_in_use(const char *cutscene, int *on);
/* Without a place that has colours, they change nothing. */
Colours colours_for(const char *cutscene, const Building *building, int room);
/* Switch to own values. The first time, they start as the values of the next place that has some. For a cutscene, that is the room
 * in which the player is. */
void use_own_strengths(Place *place, const Building *building, int room);
void use_own_mood(Place *place, const Building *building, int room);
void use_own_colours(Place *place, const Building *building, int room);
void use_own_indoor_mood(void);
/* The new preset gets the first name of "Preset 1", "Preset 2" and so on that is free. NULL when there are too many. */
Preset *add_preset(const Colours *colours);
void remove_preset(int number);

void save_settings(void); /* takes the lock */
void save_presets(void); /* the same for the presets only. The other changes stay unsaved */
void undo_changes(void);  /* reads the saved settings again. Takes the lock */
void release_mouse(void); /* the game takes the mouse back by itself when g_panel_open is 0 */
Surroundings take_surroundings(void); /* what we saw since the last call */
void log_line(const char *text);
DWORD WINAPI panel_thread(void *unused);

#ifdef __cplusplus
}
#endif
