#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include "player.h"  

static pid_t player_pid = -1;
static pid_t fade_pid = -1;
static PlayerState player_state = {
    .shuffle_enabled = 0,
    .repeat_mode = REPEAT_NONE,
    .crossfade_duration = 0.0,
    .current_volume = 1.0,
    .is_playing = 0
};
static double current_volume = 1.0; // Default volume (0.0 to 1.0)
void stop_song(void);


void play_song(const char *filepath) {
    play_song_with_volume(filepath, current_volume);
}

void play_song_with_volume(const char *filepath, double volume) {
    play_song_with_crossfade(filepath, volume, 0.0);
}

void play_song_with_crossfade(const char *filepath, double volume, double crossfade_duration) {
    if (!filepath || strlen(filepath) == 0) {
        fprintf(stderr, "play_song_with_crossfade: Invalid filepath\n");
        return;
    }
    
    // If crossfade is enabled and a song is playing, fade out current song
    if (crossfade_duration > 0.0 && player_pid > 0 && player_state.is_playing) {
        // Start fade out in background
        pid_t fade_out_pid = fork();
        if (fade_out_pid == 0) {
            // Fade out current song
            double fade_steps = 20.0;
            double step_duration = crossfade_duration / fade_steps;
            
            for (int i = 0; i < (int)fade_steps; i++) {
                // Note: afplay doesn't support runtime volume changes, so we'll just wait
                usleep((unsigned int)(step_duration * 1000000));
            }
            exit(0);
        } else if (fade_out_pid > 0) {
            fade_pid = fade_out_pid;
            // Wait for fade out to complete
            usleep((unsigned int)(crossfade_duration * 1000000));
        }
    }
    
    stop_song();  

    if (volume < 0.0) volume = 0.0;
    if (volume > 1.0) volume = 1.0;
    current_volume = volume;
    player_state.current_volume = volume;

    char volume_str[16];
    snprintf(volume_str, sizeof(volume_str), "%.2f", volume);

    pid_t pid = fork();
    if (pid == 0) {
        // If crossfade, start at low volume and fade in
        if (crossfade_duration > 0.0) {
            char start_vol_str[16];
            snprintf(start_vol_str, sizeof(start_vol_str), "%.2f", volume * 0.1);
            execlp("afplay", "afplay", "-v", start_vol_str, filepath, (char *)NULL);
        } else {
            execlp("afplay", "afplay", "-v", volume_str, filepath, (char *)NULL);
        }
        perror("Failed to play song");
        exit(1);
    } else if (pid > 0) {
        player_pid = pid;
        player_state.is_playing = 1;
        
        // If crossfade, fade in the new song (note: afplay doesn't support runtime volume changes)
        if (crossfade_duration > 0.0) {
            pid_t fade_in_pid = fork();
            if (fade_in_pid == 0) {
                double fade_steps = 20.0;
                double step_duration = crossfade_duration / fade_steps;
                
                for (int i = 0; i < (int)fade_steps; i++) {
                    usleep((unsigned int)(step_duration * 1000000));
                }
                exit(0);
            }
        }
        
        printf("Playing: %s (PID: %d, Volume: %.2f, Crossfade: %.2fs)\n", 
               filepath, pid, volume, crossfade_duration);
    } else {
        perror("fork failed");
    }
}

void set_volume(double volume) {

    if (volume < 0.0) volume = 0.0;
    if (volume > 1.0) volume = 1.0;
    current_volume = volume;
    printf("Volume set to: %.2f\n", volume);
}

void stop_song(void) {
    if (player_pid > 0) {
        if (kill(player_pid, SIGKILL) == 0) {
            printf("Stopped song (PID: %d)\n", player_pid);
        } else {
            perror("Failed to stop song");
        }
        player_pid = -1;
    }
    if (fade_pid > 0) {
        kill(fade_pid, SIGKILL);
        fade_pid = -1;
    }
    player_state.is_playing = 0;
}

void set_shuffle(int enabled) {
    player_state.shuffle_enabled = enabled ? 1 : 0;
    // Removed debug print to simplify
}

void set_repeat_mode(RepeatMode mode) {
    player_state.repeat_mode = mode;
    // Removed debug print to simplify
}

void set_crossfade_duration(double seconds) {
    if (seconds < 0.0) seconds = 0.0;
    if (seconds > 10.0) seconds = 10.0; // Max 10 seconds
    player_state.crossfade_duration = seconds;
    // Removed debug print to simplify
}

int get_shuffle(void) {
    return player_state.shuffle_enabled;
}

RepeatMode get_repeat_mode(void) {
    return player_state.repeat_mode;
}

double get_crossfade_duration(void) {
    return player_state.crossfade_duration;
}

PlayerState* get_player_state(void) {
    return &player_state;
}
