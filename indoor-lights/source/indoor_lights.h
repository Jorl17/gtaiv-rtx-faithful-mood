/* What the light code and the panel share.
 * Copyright (C) 2026 João Ricardo Lourenço. GNU General Public License, version 3, see the file LICENSE. */
#pragma once
#include <windows.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WHOLE_BUILDING (-1)
#define STRONGEST 10.0f
#define MAX_PLACES 256

/* people: the lights that only light people in cutscenes */
typedef struct { float lamps, fill, people; } Strengths;
typedef struct { uint32_t model; float position[3]; } Building;
/* What a place does with the lights, and with the mood filter. SAME: like its building, or like everywhere else. */
typedef enum { CHOICE_OFF, CHOICE_OWN, CHOICE_SAME } Choice;

/* The mood filter is a picture effect of a ray tracing mod. That mod asks us for its values, see mood_filter. */
enum { DARKNESS, ORANGE, BRIGHTNESS, CONTRAST, LAMP_COLOUR, MOOD_VALUES };
typedef struct { float values[MOOD_VALUES]; } Mood;
/* usual: the value with which the filter looks as it was made */
typedef struct { const char *key, *label; float usual, strongest; } MoodValue;
extern const MoodValue g_mood_values[MOOD_VALUES];

/* section: the number in [PlaceN] */
typedef struct {
    Building building;
    int room, section;
    Choice lights, filter;
    Strengths strengths;
    Mood mood;
    char name[48];
} Place;

/* The room with the indoor light that is closest to the camera, and the lights there. */
typedef struct {
    int found, room;
    float distance; /* from the camera to that light */
    int inside;     /* the player is in this room */
    Building building;
    int room_lamps, room_fills, building_lamps, building_fills;
} Surroundings;

typedef struct {
    int enabled, menu_key, filter_key;
    float panel_size;
    int general_enabled; /* off: places without values of their own stay as they are in the game */
    Strengths general;
    int filter_enabled; /* outside */
    Mood mood;
    Choice indoor_filter; /* for all rooms and buildings without a choice of their own. SAME: like outside */
    Mood indoor_mood;
} Settings;

/* Take this lock for g_settings and the places. */
extern SRWLOCK g_lock;
extern Place g_places[MAX_PLACES];
extern int g_place_count;
extern Settings g_settings;
__declspec(dllexport) extern volatile LONG g_watch; /* set while somebody needs the surroundings */

__declspec(dllexport) extern volatile LONG g_panel_open; /* while it is set, the mouse does nothing in the game */
extern volatile LONG g_filter_paused; /* the player has switched the filter off everywhere, until the game is closed */
extern volatile LONG g_has_filter; /* set when a mod has asked for the values of the filter */
extern volatile float g_people_here; /* strength of the lights on people at the place around the camera */

/* Take the lock before these four. */
Place *find_place(const Building *building, int room);
Place *add_place(const Building *building, int room);
void remove_place(Place *place);
const Place *lights_for(const Building *building, int room); /* the room, otherwise its building, otherwise NULL */
const Place *filter_for(const Building *building, int room);
Mood mood_for(const Building *building, int room, int *on); /* NULL: outside */

void save_settings(void); /* takes the lock */
void undo_changes(void);  /* reads the saved settings again. Takes the lock */
void release_mouse(void); /* the game takes the mouse back by itself when g_panel_open is 0 */
Surroundings take_surroundings(void); /* what we saw since the last call */
void log_line(const char *text);
DWORD WINAPI panel_thread(void *unused);

#ifdef __cplusplus
}
#endif
