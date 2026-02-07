#ifndef PLAYER_H
#define PLAYER_H

// Playback modes
typedef enum {
    REPEAT_NONE = 0,
    REPEAT_ONE = 1,
    REPEAT_ALL = 2
} RepeatMode;

// Player state
typedef struct {
    int shuffle_enabled;
    RepeatMode repeat_mode;
    double crossfade_duration; // seconds, 0 = disabled
    double current_volume;
    int is_playing;
} PlayerState;

void play_song(const char *filepath);
void play_song_with_volume(const char *filepath, double volume);
void play_song_with_crossfade(const char *filepath, double volume, double crossfade_duration);
void stop_song(void);
void set_volume(double volume);
void set_shuffle(int enabled);
void set_repeat_mode(RepeatMode mode);
void set_crossfade_duration(double seconds);
int get_shuffle(void);
RepeatMode get_repeat_mode(void);
double get_crossfade_duration(void);
PlayerState* get_player_state(void);

#endif
