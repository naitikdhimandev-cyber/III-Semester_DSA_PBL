#include <gtk/gtk.h>
#include <pango/pango.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <time.h>
#include "player.h"
#include "db.h"
#include "ds_linkedlist.h"
#include "ds_stack.h"
#include "ds_queue.h"

static const char *light_theme_css =
    "* { background: #f5f5f5; color: #333333; font-family: 'Helvetica Neue', 'Arial', sans-serif; }\n"
    "window { background: #f5f5f5; }\n"
    "window#login_screen { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); }\n"
    "frame { background: #ffffff; border: 1px solid #d0d0d0; border-radius: 4px; }\n"
    "frame > label { color: #555555; font-weight: bold; font-size: 13px; margin: 8px; }\n"
    "treeview { background: #ffffff; color: #333333; border: 1px solid #d0d0d0; }\n"
    "treeview row { background: #ffffff; color: #333333; }\n"
    "treeview row:hover { background: #f0f0f0; }\n"
    "treeview:selected { background: #4a90e2; color: #ffffff; }\n"
    "treeview:selected:hover { background: #357abd; }\n"
    "button { background: #4a90e2; color: #ffffff; border-radius: 4px; padding: 10px 18px; margin: 4px; border: none; font-weight: 500; font-size: 13px; }\n"
    "button:hover { background: #357abd; }\n"
    "button:active { background: #2a6ba0; }\n"
    "#login_button { background: #28a745; font-size: 14px; padding: 12px 24px; }\n"
    "#login_button:hover { background: #218838; }\n"
    "#register_button { background: #17a2b8; font-size: 14px; padding: 12px 24px; }\n"
    "#register_button:hover { background: #138496; }\n"
    "scale { background: #e0e0e0; color: #333333; }\n"
    "scale slider { background: #4a90e2; border-radius: 50%; min-width: 18px; min-height: 18px; }\n"
    "scale trough { background: #d0d0d0; border-radius: 4px; }\n"
    "combobox { background: #ffffff; color: #333333; border: 1px solid #d0d0d0; border-radius: 4px; padding: 8px; }\n"
    "entry { background: #ffffff; color: #333333; border: 1px solid #d0d0d0; border-radius: 4px; padding: 10px 14px; font-size: 13px; }\n"
    "entry:focus { border-color: #4a90e2; box-shadow: 0 0 0 2px rgba(74, 144, 226, 0.2); }\n"
    "label { color: #555555; font-weight: 500; }\n"
    "#user_label { color: #4a90e2; font-weight: 600; font-size: 14px; }\n"
    "scrolledwindow { background: #ffffff; border: 1px solid #d0d0d0; }\n"
    "textview { background: #ffffff; color: #333333; font-family: 'Courier New', monospace; }\n"
    "notebook tab { background: #e8e8e8; color: #555555; }\n"
    "notebook tab:checked { background: #4a90e2; color: #ffffff; }\n"
    "#sidebar { background: #ffffff; border-right: 2px solid #e0e0e0; }\n"
    "#sidebar label { color: #555555; font-size: 12px; font-weight: 500; }\n"
    "#sidebar button { background: #f8f8f8; border: 1px solid #d0d0d0; border-radius: 4px; padding: 8px 12px; font-size: 12px; }\n"
    "#sidebar button:hover { background: #e8e8e8; }\n"
    "#login_screen { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); }\n"
    "#login_box { background: #ffffff; border-radius: 8px; padding: 40px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }\n"
    "#app_title { color: #333333; font-weight: bold; }\n"
    "#subtitle_label { color: #666666; }\n";

static const char *dark_theme_css =
    "* { background: #1f1f1f; color: #f5f5f5; font-family: 'Helvetica Neue', 'Arial', sans-serif; }\n"
    "window { background: #1b1b1b; }\n"
    "window#login_screen { background: linear-gradient(135deg, #232526 0%, #414345 100%); }\n"
    "frame { background: #262626; border: 1px solid #333333; border-radius: 4px; }\n"
    "frame > label { color: #d0d0d0; font-weight: bold; font-size: 13px; margin: 8px; }\n"
    "treeview { background: #1f1f1f; color: #f5f5f5; border: 1px solid #333333; }\n"
    "treeview row { background: #1f1f1f; color: #f5f5f5; }\n"
    "treeview row:hover { background: #2a2a2a; }\n"
    "treeview:selected { background: #5c6bc0; color: #ffffff; }\n"
    "treeview:selected:hover { background: #3f51b5; }\n"
    "button { background: #3949ab; color: #ffffff; border-radius: 4px; padding: 10px 18px; margin: 4px; border: none; font-weight: 500; font-size: 13px; }\n"
    "button:hover { background: #303f9f; }\n"
    "button:active { background: #283593; }\n"
    "#login_button { background: #2e7d32; font-size: 14px; padding: 12px 24px; }\n"
    "#login_button:hover { background: #27632a; }\n"
    "#register_button { background: #00838f; font-size: 14px; padding: 12px 24px; }\n"
    "#register_button:hover { background: #006064; }\n"
    "scale { background: #2b2b2b; color: #f5f5f5; }\n"
    "scale slider { background: #5c6bc0; border-radius: 50%; min-width: 18px; min-height: 18px; }\n"
    "scale trough { background: #3a3a3a; border-radius: 4px; }\n"
    "combobox { background: #2a2a2a; color: #f5f5f5; border: 1px solid #3a3a3a; border-radius: 4px; padding: 8px; }\n"
    "entry { background: #2a2a2a; color: #f5f5f5; border: 1px solid #3a3a3a; border-radius: 4px; padding: 10px 14px; font-size: 13px; }\n"
    "entry:focus { border-color: #5c6bc0; box-shadow: 0 0 0 2px rgba(92, 107, 192, 0.4); }\n"
    "label { color: #d0d0d0; font-weight: 500; }\n"
    "#user_label { color: #9fa8da; font-weight: 600; font-size: 14px; }\n"
    "scrolledwindow { background: #262626; border: 1px solid #333333; }\n"
    "textview { background: #1c1c1c; color: #f5f5f5; font-family: 'Courier New', monospace; }\n"
    "notebook tab { background: #2c2c2c; color: #d0d0d0; }\n"
    "notebook tab:checked { background: #5c6bc0; color: #ffffff; }\n"
    "#sidebar { background: #1c1c1c; border-right: 2px solid #2b2b2b; }\n"
    "#sidebar label { color: #d0d0d0; font-size: 12px; font-weight: 500; }\n"
    "#sidebar button { background: #2a2a2a; border: 1px solid #3a3a3a; border-radius: 4px; padding: 8px 12px; font-size: 12px; color: #f5f5f5; }\n"
    "#sidebar button:hover { background: #333333; }\n"
    "#login_box { background: #2a2a2a; border-radius: 8px; padding: 40px; box-shadow: 0 4px 6px rgba(0,0,0,0.4); }\n"
    "#app_title { color: #f5f5f5; font-weight: bold; }\n"
    "#subtitle_label { color: #b0b0b0; }\n";

// Global state
static sqlite3 *db = NULL;
static LinkedList *all_tracks = NULL;
static LinkedList *current_playlist_tracks = NULL;
static LinkedList *shuffled_tracks = NULL; // Shuffled version of current playlist
static int current_playlist_id = -1; 

static GtkWidget *image_widget;
static GtkWidget *time_label_current;
static GtkWidget *time_label_total;
static GtkWidget *timeline_slider;
static GtkWidget *volume_slider;
static GtkWidget *track_tree_view;
static GtkWidget *playlist_combo;
static GtkWidget *blend_playlist_tree;
static GtkWidget *blend_playlist_section;
static GtkWidget *main_window;
static GtkCellRenderer *track_text_renderer = NULL;

static int current_track_index = -1;
static Track *current_track = NULL;
static int song_duration = 0;
static int current_position = 0;
static gboolean is_playing = FALSE;
static double current_volume = 1.0;
static gboolean is_viewing_blend = FALSE;
static int current_blend_id = -1;
static gboolean is_dark_theme = FALSE;

// User account state
static User *current_user = NULL;
static UserPreferences *user_prefs = NULL;
static gboolean is_logged_in = FALSE;

// Playback mode controls
static GtkWidget *shuffle_button;
static GtkWidget *repeat_button;
static GtkWidget *crossfade_spin;

// Data structures for visualization
static Stack *recently_played_stack = NULL;  // Stack: Recently played songs
static Queue *upcoming_queue = NULL;         // Queue: Upcoming songs
static gboolean is_admin_logged_in = FALSE;

// Search functionality
static GtkWidget *search_entry;
static GtkWidget *search_button;
static char current_search_query[256] = {0};
static LinkedList *filtered_tracks = NULL;
static gboolean is_search_active = FALSE;

// Video playback functionality
static GtkWidget *video_widget;
static gboolean video_loop_enabled = TRUE;
static gboolean is_video_playing = FALSE;

// Forward declarations for new functions
static void shuffle_track_list(void);
static void apply_user_preferences(void);
static void on_shuffle_toggled(GtkToggleButton *button, gpointer user_data);
static void on_repeat_clicked(GtkButton *button, gpointer user_data);
static void on_crossfade_changed(GtkSpinButton *spin, gpointer user_data);
static void show_login_dialog(GtkWidget *widget, gpointer user_data);
static void show_register_dialog(GtkWidget *widget, gpointer user_data);
static void on_user_logout(GtkButton *button, gpointer user_data);
static void create_blend_playlist_dialog(GtkWidget *widget, gpointer user_data);
static gboolean refresh_online_users_panel(gpointer data);
static void on_add_friend_clicked(GtkButton *button, gpointer user_data);
static void on_accept_friend_request(GtkButton *button, gpointer user_data);
static void show_friends_panel(void);
static void show_main_interface(void);
static void show_login_screen(void);
static void update_user_display(void);
static GtkWidget *online_users_panel = NULL;
static GtkWidget *online_users_list = NULL;
static GtkWidget *theme_toggle_button = NULL;

// Theme providers
static GtkCssProvider *light_theme_provider = NULL;
static GtkCssProvider *dark_theme_provider = NULL;
static GtkCssProvider *active_theme_provider = NULL;
static gboolean theme_toggle_updating = FALSE;

// UI containers for login-first design
static GtkWidget *login_container = NULL;
static GtkWidget *main_content_container = NULL;
static GtkWidget *user_name_label = NULL;

// Forward declarations
static void play_track_by_index(int index);
static void refresh_track_list();
static void refresh_playlist_combo();
static void perform_search();
static void clear_search();
static void on_search_changed(GtkEditable *editable, gpointer user_data);
static void on_clear_search_clicked(GtkButton *button, gpointer user_data);
static void play_video_for_track(Track *track);
static void stop_video();
static void toggle_video_loop();
static LinkedList* get_active_playlist_tracks(void);
static void reset_blend_selection(void);
static void refresh_blend_playlist_list(void);
static void on_blend_playlist_activated(GtkTreeView *tree_view, GtkTreePath *path, GtkTreeViewColumn *col, gpointer user_data);
static void free_blend_playlist_list(LinkedList *list);
static void on_friend_toggle(GtkCellRendererToggle *cell, gchar *path_str, gpointer user_data);
static GtkCssProvider* ensure_theme_provider(GtkCssProvider **cache, const char *css);
static void sync_theme_toggle_button(void);
static void apply_theme(gboolean use_dark);
static void on_theme_toggle(GtkToggleButton *button, gpointer user_data);
static void refresh_track_text_color(void);
static char* sanitize_utf8_text(const char *text);

static int get_song_duration(const char *filepath) {
    if (!filepath || strlen(filepath) == 0) return 0;
    
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "afinfo \"%s\" 2>/dev/null | grep 'estimated duration' | awk '{print int($3)}'", filepath);
    FILE *fp = popen(cmd, "r");
    if (!fp) return 0;
    int duration = 0;
    if (fscanf(fp, "%d", &duration) != 1) {
        duration = 0;
    }
    pclose(fp);
    return duration;
}

static void format_time(int seconds, char *buffer) {
    int min = seconds / 60;
    int sec = seconds % 60;
    sprintf(buffer, "%d:%02d", min, sec);
}

// --- Search functionality ---
static void perform_search() {
    if (!search_entry) return;
    
    const char *query = gtk_entry_get_text(GTK_ENTRY(search_entry));
    if (!query || strlen(query) == 0) {
        clear_search();
        return;
    }

    // Safe copy with bounds checking
    strncpy(current_search_query, query, sizeof(current_search_query) - 1);
    current_search_query[sizeof(current_search_query) - 1] = '\0';
    is_search_active = TRUE;

    // Clear previous filtered results
    if (filtered_tracks) {
        ll_destroy(filtered_tracks);
        filtered_tracks = NULL;
    }

    // Get the current track list to search in
    LinkedList *source_list = get_active_playlist_tracks();
    if (!source_list) return;

    // Create filtered list
    filtered_tracks = ll_create();
    if (!filtered_tracks) return;

    // Search through tracks - optimize by avoiding unnecessary copies
    for (int i = 0; i < source_list->size; i++) {
        Track *track = ll_get(source_list, i);
        if (!track || !track->title) continue;

        // Simple case-insensitive search in title and artist
        // Use temporary buffers for comparison
        char title_lower[256] = {0};
        char artist_lower[256] = {0};
        char query_lower[256] = {0};
        
        strncpy(title_lower, track->title, sizeof(title_lower) - 1);
        if (track->artist) {
            strncpy(artist_lower, track->artist, sizeof(artist_lower) - 1);
        }
        strncpy(query_lower, query, sizeof(query_lower) - 1);

        for (int j = 0; title_lower[j]; j++) title_lower[j] = tolower(title_lower[j]);
        for (int j = 0; artist_lower[j]; j++) artist_lower[j] = tolower(artist_lower[j]);
        for (int j = 0; query_lower[j]; j++) query_lower[j] = tolower(query_lower[j]);

        if (strstr(title_lower, query_lower) != NULL || strstr(artist_lower, query_lower) != NULL) {
            // Create a copy of the track for the filtered list
            Track *filtered_track = malloc(sizeof(Track));
            if (!filtered_track) continue; // Skip if allocation fails
            filtered_track->id = track->id;
            filtered_track->title = track->title ? strdup(track->title) : strdup("");
            filtered_track->artist = track->artist ? strdup(track->artist) : NULL;
            filtered_track->filename = track->filename ? strdup(track->filename) : strdup("");
            filtered_track->play_count = track->play_count;
            filtered_track->album_art = track->album_art ? strdup(track->album_art) : NULL;
            ll_append(filtered_tracks, filtered_track);
        }
    }

    current_track_index = -1;
    refresh_track_list();
}

static void clear_search() {
    current_search_query[0] = '\0';
    is_search_active = FALSE;

    if (filtered_tracks) {
        ll_destroy(filtered_tracks);
        filtered_tracks = NULL;
    }

    current_track_index = -1;
    refresh_track_list();
}

static void on_clear_search_clicked(GtkButton *button, gpointer user_data) {
    gtk_entry_set_text(GTK_ENTRY(search_entry), "");
    clear_search();
}

static void on_search_changed(GtkEditable *editable, gpointer user_data) {
    perform_search();
}

// --- Video playback functionality ---
static void play_video_for_track(Track *track) {
    if (!track || !video_widget || !track->filename) return;

    // Display the album art image for this track instead of trying to play video
    if (track->album_art && strlen(track->album_art) > 0) {
        // Check if the file exists
        if (access(track->album_art, F_OK) == 0) {
            gtk_image_set_from_file(GTK_IMAGE(video_widget), track->album_art);
            printf("Displaying album art: %s for track: %s\n", track->album_art, track->title ? track->title : "Unknown");
        } else {
            // Try to find a default image based on track number or use placeholder
            char default_image[256];
            // Try to find image in images folder with similar name
            const char *filename = strrchr(track->filename, '/') ? strrchr(track->filename, '/') + 1 : track->filename;
            if (filename) {
                char base_name[256] = {0};
                strncpy(base_name, filename, sizeof(base_name) - 1);
                char *dot = strrchr(base_name, '.');
                if (dot) *dot = '\0';
                
                snprintf(default_image, sizeof(default_image), "images/%s.jpg", base_name);
                if (access(default_image, F_OK) == 0) {
                    gtk_image_set_from_file(GTK_IMAGE(video_widget), default_image);
                    printf("Displaying default image: %s for track: %s\n", default_image, track->title ? track->title : "Unknown");
                } else {
                    // Use a generic placeholder
                    gtk_image_set_from_file(GTK_IMAGE(video_widget), "images/song1.jpg");
                }
            } else {
                gtk_image_set_from_file(GTK_IMAGE(video_widget), "images/song1.jpg");
            }
        }
    } else {
        // No album art specified, try to find default image
        const char *filename = strrchr(track->filename, '/') ? strrchr(track->filename, '/') + 1 : track->filename;
        if (filename) {
            char base_name[256] = {0};
            strncpy(base_name, filename, sizeof(base_name) - 1);
            char *dot = strrchr(base_name, '.');
            if (dot) *dot = '\0';
            
            char default_image[256];
            snprintf(default_image, sizeof(default_image), "images/%s.jpg", base_name);
            if (access(default_image, F_OK) == 0) {
                gtk_image_set_from_file(GTK_IMAGE(video_widget), default_image);
            } else {
                // Use generic placeholder
                gtk_image_set_from_file(GTK_IMAGE(video_widget), "images/song1.jpg");
            }
        } else {
            gtk_image_set_from_file(GTK_IMAGE(video_widget), "images/song1.jpg");
        }
    }
    is_video_playing = FALSE; // Not actually playing video, just showing image
}

static void stop_video() {
    if (is_video_playing) {
        // Stop video playback
        // Remove album art display from video area - only show in track list
        // gtk_image_set_from_file(GTK_IMAGE(video_widget), "images/song1.jpg");
        is_video_playing = FALSE;
    }
}

static void on_video_loop_toggled(GtkToggleButton *toggle_btn, gpointer user_data) {
    video_loop_enabled = gtk_toggle_button_get_active(toggle_btn);
    printf("Video loop %s\n", video_loop_enabled ? "enabled" : "disabled");
}

// --- Update timeline every 1 second ---
static gboolean update_timeline(gpointer data) {
    if (!is_playing) return TRUE;
    current_position++;
    if (current_position >= song_duration) {
        // Auto-play next track based on repeat mode
        RepeatMode repeat = get_repeat_mode();
        LinkedList *list = NULL;
        
        if (is_search_active) {
            list = filtered_tracks;
        } else if (get_shuffle() && shuffled_tracks) {
            list = shuffled_tracks;
        } else {
            list = (current_playlist_id == -1) ? all_tracks : current_playlist_tracks;
        }
        
        if (repeat == REPEAT_ONE) {
            // Repeat current track
            play_track_by_index(current_track_index);
        } else if (repeat == REPEAT_ALL && list && list->size > 0) {
            // Loop to beginning
            if (current_track_index >= list->size - 1) {
                play_track_by_index(0);
            } else {
                play_track_by_index(current_track_index + 1);
            }
        } else if (list && current_track_index < list->size - 1) {
            // Play next track
            play_track_by_index(current_track_index + 1);
        } else {
            // End of playlist, stop
            is_playing = FALSE;
        }
        return TRUE;
    }

    char curbuf[10], totalbuf[10];
    format_time(current_position, curbuf);
    format_time(song_duration, totalbuf);

    gtk_label_set_text(GTK_LABEL(time_label_current), curbuf);
    gtk_label_set_text(GTK_LABEL(time_label_total), totalbuf);
    gtk_range_set_value(GTK_RANGE(timeline_slider), (double)current_position);

    return TRUE;
}

// --- Play track by index ---
static void play_track_by_index(int index) {
    LinkedList *list = NULL;
    if (is_search_active) {
        list = filtered_tracks;
    } else if (get_shuffle() && shuffled_tracks) {
        list = shuffled_tracks;
    } else {
        list = (current_playlist_id == -1) ? all_tracks : current_playlist_tracks;
    }
    
    if (!list || index < 0 || index >= list->size) return;

    Track *track = ll_get(list, index);
    if (!track) return;

    // Get crossfade duration
    double crossfade = get_crossfade_duration();
    
    stop_song();
    if (crossfade > 0.0) {
        play_song_with_crossfade(track->filename, current_volume, crossfade);
    } else {
        play_song_with_volume(track->filename, current_volume);
    }
    
    // Remove main album art display - only show in track list
    // if (track->album_art && strlen(track->album_art) > 0) {
    //     gtk_image_set_from_file(GTK_IMAGE(image_widget), track->album_art);
    // }
    
    // Start video playback if video widget exists
    if (video_widget) {
        play_video_for_track(track);
    }
    
    current_track = track;
    current_track_index = index;
    current_position = 0;
    song_duration = get_song_duration(track->filename);
    
    gtk_range_set_range(GTK_RANGE(timeline_slider), 0, (double)song_duration);
    gtk_range_set_value(GTK_RANGE(timeline_slider), 0);
    
    is_playing = TRUE;
    
    // Increment play count
    if (db && track->id > 0) {
        db_increment_playcount(db, track->id);
    }
    
    // Add to recently played stack (for admin visualization)
    if (recently_played_stack && track) {
        // Create a copy of the track for the stack
        Track *track_copy = malloc(sizeof(Track));
        if (track_copy) {
            track_copy->id = track->id;
            track_copy->title = track->title ? strdup(track->title) : strdup("");
            track_copy->artist = track->artist ? strdup(track->artist) : NULL;
            track_copy->filename = track->filename ? strdup(track->filename) : strdup("");
            track_copy->play_count = track->play_count;
            track_copy->album_art = track->album_art ? strdup(track->album_art) : NULL;
            stack_push(recently_played_stack, track_copy);
        }
    }
}

// --- Shuffle track list ---
static void shuffle_track_list(void) {
    LinkedList *source_list = NULL;
    
    if (!current_playlist_tracks && current_playlist_id == -1) {
        source_list = all_tracks;
    } else if (current_playlist_tracks) {
        source_list = current_playlist_tracks;
    }
    
    if (!source_list || source_list->size == 0) return;
    
    // Clean up old shuffled list
    if (shuffled_tracks) {
        ll_destroy(shuffled_tracks);
        shuffled_tracks = NULL;
    }
    
    shuffled_tracks = ll_create();
    if (!shuffled_tracks) return;
    
    // Copy all tracks with proper NULL checks
    for (int i = 0; i < source_list->size; i++) {
        Track *t = ll_get(source_list, i);
        if (!t) continue;
        
        Track *copy = malloc(sizeof(Track));
        if (!copy) continue; // Skip if allocation fails
        
        copy->id = t->id;
        copy->title = t->title ? strdup(t->title) : strdup("");
        copy->artist = t->artist ? strdup(t->artist) : NULL;
        copy->filename = t->filename ? strdup(t->filename) : strdup("");
        copy->play_count = t->play_count;
        copy->album_art = t->album_art ? strdup(t->album_art) : NULL;
        ll_append(shuffled_tracks, copy);
    }
    
    // Fisher-Yates shuffle - optimized
    if (shuffled_tracks->size > 1) {
        for (int i = shuffled_tracks->size - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            if (i != j) {
                // Swap nodes by swapping track pointers
                LLNode *node_i = shuffled_tracks->head;
                LLNode *node_j = shuffled_tracks->head;
                for (int k = 0; k < i && node_i; k++) node_i = node_i->next;
                for (int k = 0; k < j && node_j; k++) node_j = node_j->next;
                if (node_i && node_j) {
                    Track *temp_track = node_i->track;
                    node_i->track = node_j->track;
                    node_j->track = temp_track;
                }
            }
        }
    }
    current_track_index = -1; // Reset index after shuffle
}

// --- Previous Track ---
static void on_previous_clicked(GtkButton *button, gpointer user_data) {
    LinkedList *list = NULL;
    if (is_search_active) {
        list = filtered_tracks;
    } else if (get_shuffle() && shuffled_tracks) {
        list = shuffled_tracks;
    } else {
        list = (current_playlist_id == -1) ? all_tracks : current_playlist_tracks;
    }
    
    if (!list || current_track_index <= 0) {
        // If at start and repeat all, go to end
        if (get_repeat_mode() == REPEAT_ALL && list && list->size > 0) {
            play_track_by_index(list->size - 1);
        }
        return;
    }
    play_track_by_index(current_track_index - 1);
}

// --- Next Track ---
static void on_next_clicked(GtkButton *button, gpointer user_data) {
    LinkedList *list = NULL;
    if (is_search_active) {
        list = filtered_tracks;
    } else if (get_shuffle() && shuffled_tracks) {
        list = shuffled_tracks;
    } else {
        list = (current_playlist_id == -1) ? all_tracks : current_playlist_tracks;
    }
    
    if (!list) return;
    
    RepeatMode repeat = get_repeat_mode();
    
    if (current_track_index >= list->size - 1) {
        // End of playlist
        if (repeat == REPEAT_ALL) {
            // Start from beginning
            play_track_by_index(0);
        } else if (repeat == REPEAT_ONE) {
            // Repeat current track
            play_track_by_index(current_track_index);
        }
        // REPEAT_NONE: do nothing, stop playback
        return;
    }
    
    play_track_by_index(current_track_index + 1);
}

// --- Track selection from list ---
static void on_track_selected(GtkTreeView *tree_view, GtkTreePath *path, GtkTreeViewColumn *col, gpointer user_data) {
    GtkTreeModel *model = gtk_tree_view_get_model(tree_view);
    GtkTreeIter iter;
    if (gtk_tree_model_get_iter(model, &iter, path)) {
        int index;
        gtk_tree_model_get(model, &iter, 2, &index, -1);
        play_track_by_index(index);
    }
}
// --- Refresh track list view ---
static void refresh_track_list() {
    if (!track_tree_view) return;
    
    GtkTreeModel *model = gtk_tree_view_get_model(GTK_TREE_VIEW(track_tree_view));
    if (!model) return;
    
    GtkListStore *store = GTK_LIST_STORE(model);
    if (!store) return;
    
    gtk_list_store_clear(store);

    LinkedList *list = is_search_active ? filtered_tracks : get_active_playlist_tracks();
    if (!list) return;

    GtkTreeIter iter;
    for (int i = 0; i < list->size; i++) {
        Track *track = ll_get(list, i);
        if (!track || !track->title) continue;

        char display[256] = {0};
        snprintf(display, sizeof(display), "%s - %s", 
                 track->title, track->artist ? track->artist : "Unknown");

        // Create small thumbnail pixbuf for album art
        GdkPixbuf *thumbnail = NULL;
        if (track->album_art && strlen(track->album_art) > 0) {
            GdkPixbuf *original = gdk_pixbuf_new_from_file(track->album_art, NULL);
            if (original) {
                // Scale to small square (40x40) for the track list
                thumbnail = gdk_pixbuf_scale_simple(original, 40, 40, GDK_INTERP_BILINEAR);
                g_object_unref(original); // Unref the original, keep thumbnail for GTK
            }
        }

        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
                          0, display,      // Track name and artist
                          1, track->id,    // Track ID
                          2, i,            // Track index for playback
                          3, thumbnail,    // Album art thumbnail (GTK manages this)
                          -1);

        // Note: Don't unref thumbnail here - GTK will manage it
    }
}

// --- Create track list view ---
static GtkWidget* create_track_list(void) {
    // Create a frame for the track list
    GtkWidget *frame = gtk_frame_new("Tracks");
    gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_IN);

    // Create list store with album art column
    GtkListStore *store = gtk_list_store_new(4, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, GDK_TYPE_PIXBUF);
    track_tree_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(track_tree_view), FALSE);

    // Enable hover selection and better styling
    gtk_tree_view_set_hover_selection(GTK_TREE_VIEW(track_tree_view), TRUE);
    gtk_tree_view_set_enable_search(GTK_TREE_VIEW(track_tree_view), FALSE);

    // Make the tree view responsive
    gtk_widget_set_vexpand(track_tree_view, TRUE);
    gtk_widget_set_hexpand(track_tree_view, TRUE);

    // Album art column (small square icons)
    GtkCellRenderer *art_renderer = gtk_cell_renderer_pixbuf_new();
    g_object_set(art_renderer, "stock-size", GTK_ICON_SIZE_BUTTON, NULL);
    GtkTreeViewColumn *art_column = gtk_tree_view_column_new_with_attributes("", art_renderer, "pixbuf", 3, NULL);
    gtk_tree_view_column_set_fixed_width(art_column, 50);
    gtk_tree_view_column_set_sizing(art_column, GTK_TREE_VIEW_COLUMN_FIXED);
    gtk_tree_view_append_column(GTK_TREE_VIEW(track_tree_view), art_column);

    // Track info column
    GtkCellRenderer *text_renderer = gtk_cell_renderer_text_new();
    g_object_set(text_renderer, "foreground", "white", "weight", PANGO_WEIGHT_NORMAL, "height", 20, NULL);
    GtkTreeViewColumn *text_column = gtk_tree_view_column_new_with_attributes("Track", text_renderer, "text", 0, NULL);
    gtk_tree_view_column_set_expand(text_column, TRUE);
    gtk_tree_view_column_set_sizing(text_column, GTK_TREE_VIEW_COLUMN_AUTOSIZE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(track_tree_view), text_column);

    // Create scrolled window for the track list
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), track_tree_view);
    gtk_widget_set_size_request(scroll, -1, 300); // Minimum height
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(scroll), TRUE);

    // Add the scrolled window to the frame
    gtk_container_add(GTK_CONTAINER(frame), scroll);

    g_signal_connect(track_tree_view, "row-activated", G_CALLBACK(on_track_selected), NULL);
    g_object_unref(store);

    return frame;
}

// --- Play button ---
static void on_play_clicked(GtkButton *btn, gpointer d) {
    if (current_track_index == -1) current_track_index = 0;
    play_track_by_index(current_track_index);
}

// --- Pause button ---
static void on_pause_clicked(GtkButton *btn, gpointer d) {
    stop_song();
    is_playing = FALSE;
}

// --- Volume slider ---
static void on_volume_changed(GtkRange *range, gpointer user_data) {
    current_volume = gtk_range_get_value(range);
    set_volume(current_volume);
    
    if (is_playing && current_track_index >= 0) {
        int saved_position = current_position;
        play_track_by_index(current_track_index);
        current_position = saved_position;
    }
}

// --- Playlist selection changed ---
static void on_playlist_changed(GtkComboBox *combo, gpointer user_data) {
    GtkTreeIter iter;
    if (!gtk_combo_box_get_active_iter(combo, &iter)) return;
    
    GtkTreeModel *model = gtk_combo_box_get_model(combo);
    int playlist_id;
    gboolean is_blend = FALSE;
    gtk_tree_model_get(model, &iter, 1, &playlist_id, 2, &is_blend, -1);
    
    current_playlist_id = playlist_id;
    if (is_blend) {
        is_viewing_blend = TRUE;
        current_blend_id = playlist_id;
    } else {
        reset_blend_selection();
    }
    
    if (current_playlist_tracks) {
        ll_destroy(current_playlist_tracks);
        current_playlist_tracks = NULL;
    }
    
    if (playlist_id != -1) {
        if (is_blend) {
            current_playlist_tracks = db_get_blend_tracks(db, playlist_id);
        } else {
            current_playlist_tracks = db_get_playlist_tracks(db, playlist_id);
        }
    }
    
    current_track_index = -1;
    refresh_track_list();
}

// --- Create new playlist dialog ---
static void on_new_playlist_clicked(GtkButton *button, gpointer user_data) {
    if (!is_logged_in || !current_user) {
        GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                 GTK_DIALOG_MODAL,
                                                 GTK_MESSAGE_INFO,
                                                 GTK_BUTTONS_OK,
                                                 "Please login to create a playlist!");
        gtk_dialog_run(GTK_DIALOG(msg));
        gtk_widget_destroy(msg);
        return;
    }
    
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Create New Playlist",
                                                      GTK_WINDOW(main_window),
                                                      GTK_DIALOG_MODAL,
                                                      "_Cancel", GTK_RESPONSE_CANCEL,
                                                      "_Create", GTK_RESPONSE_OK,
                                                      NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *label = gtk_label_new("Playlist Name:");
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Enter playlist name");
    
    gtk_box_pack_start(GTK_BOX(content), label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), entry, FALSE, FALSE, 5);
    gtk_widget_show_all(content);
    
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    if (response == GTK_RESPONSE_OK) {
        const char *name = gtk_entry_get_text(GTK_ENTRY(entry));
        if (name && strlen(name) > 0) {
            int new_id = db_create_user_playlist(db, name, current_user->id);
            if (new_id > 0) {
                printf("Created playlist: %s (ID: %d) for user %d\n", name, new_id, current_user->id);
                refresh_playlist_combo();
            }
        }
    }
    
    gtk_widget_destroy(dialog);
}

// Helper to free playlist list properly
static void free_playlist_list(LinkedList *list) {
    if (!list) return;
    // First, free all Playlist objects
    LLNode *cur = list->head;
    while (cur) {
        LLNode *tmp = cur;
        cur = cur->next;
        if (tmp->track) {
            // Cast to Playlist* since we stored Playlist objects as Track*
            Playlist *p = (Playlist*)tmp->track;
            if (p && p->name) {
                free(p->name);
            }
            if (p) {
                free(p);
            }
        }
        free(tmp);
    }
    // Free the list structure itself
    free(list);
}

static LinkedList* get_active_playlist_tracks(void) {
    if (is_viewing_blend) {
        return current_playlist_tracks;
    }
    return (current_playlist_id == -1) ? all_tracks : current_playlist_tracks;
}

static void reset_blend_selection(void) {
    is_viewing_blend = FALSE;
    current_blend_id = -1;
}

static void free_blend_playlist_list(LinkedList *list) {
    if (!list) return;
    LLNode *cur = list->head;
    while (cur) {
        LLNode *tmp = cur;
        cur = cur->next;
        if (tmp->track) {
            BlendPlaylist *bp = (BlendPlaylist*)tmp->track;
            if (bp) {
                if (bp->name) free(bp->name);
                if (bp->contributors) {
                    LLNode *cnode = bp->contributors->head;
                    while (cnode) {
                        LLNode *ctmp = cnode;
                        cnode = cnode->next;
                        if (ctmp->track) {
                            int *uid = (int*)ctmp->track;
                            free(uid);
                        }
                        free(ctmp);
                    }
                    free(bp->contributors);
                }
                free(bp);
            }
        }
        free(tmp);
    }
    free(list);
}

static void refresh_blend_playlist_list(void) {
    if (!blend_playlist_tree) return;
    GtkListStore *store = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(blend_playlist_tree)));
    if (!store) return;
    gtk_list_store_clear(store);

    if (!is_logged_in || !current_user) {
        if (blend_playlist_section) {
            gtk_widget_set_visible(blend_playlist_section, FALSE);
        }
        return;
    }

    LinkedList *blends = db_get_user_blend_playlists(db, current_user->id);
    if (!blends || blends->size == 0) {
        if (blend_playlist_section) {
            gtk_widget_set_visible(blend_playlist_section, FALSE);
        }
        if (blends) {
            free_blend_playlist_list(blends);
        }
        return;
    }

    if (blend_playlist_section) {
        gtk_widget_set_visible(blend_playlist_section, TRUE);
    }

    GtkTreeIter iter;
    for (int i = 0; i < blends->size; i++) {
        BlendPlaylist *bp = (BlendPlaylist*)ll_get(blends, i);
        if (!bp || !bp->name) continue;

        User *creator = db_get_user_by_id(db, bp->created_by);
        char creator_name[128] = {0};
        if (creator) {
            const char *display = creator->display_name ? creator->display_name : creator->username;
            snprintf(creator_name, sizeof(creator_name), "%s", display ? display : "Unknown");
            db_free_user(creator);
        } else {
            snprintf(creator_name, sizeof(creator_name), "Unknown");
        }

        char collaborator_text[256] = {0};
        int collaborator_count = 0;
        if (bp->contributors && bp->contributors->size > 0) {
            LLNode *cnode = bp->contributors->head;
            while (cnode && strlen(collaborator_text) < sizeof(collaborator_text) - 1) {
                int *uid = (int*)cnode->track;
                if (uid) {
                    User *u = db_get_user_by_id(db, *uid);
                    if (u) {
                        if (*uid != current_user->id) {
                            if (collaborator_count > 0) {
                                strncat(collaborator_text, ", ", sizeof(collaborator_text) - strlen(collaborator_text) - 1);
                            }
                            const char *display = u->display_name ? u->display_name : u->username;
                            if (display) {
                                strncat(collaborator_text, display, sizeof(collaborator_text) - strlen(collaborator_text) - 1);
                            }
                            collaborator_count++;
                        }
                        db_free_user(u);
                    }
                }
                cnode = cnode->next;
            }
        }

        if (collaborator_count == 0) {
            snprintf(collaborator_text, sizeof(collaborator_text), "just you");
        }

        char display[512];
        snprintf(display, sizeof(display), "%s — by %s | with %s", bp->name, creator_name, collaborator_text);

        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter, 0, display, 1, bp->id, -1);
    }

    free_blend_playlist_list(blends);
}

static void on_blend_playlist_activated(GtkTreeView *tree_view, GtkTreePath *path, GtkTreeViewColumn *col, gpointer user_data) {
    GtkTreeModel *model = gtk_tree_view_get_model(tree_view);
    GtkTreeIter iter;
    if (!gtk_tree_model_get_iter(model, &iter, path)) return;

    int blend_id;
    gtk_tree_model_get(model, &iter, 1, &blend_id, -1);
    if (blend_id <= 0) return;

    if (current_playlist_tracks) {
        ll_destroy(current_playlist_tracks);
        current_playlist_tracks = NULL;
    }
    current_playlist_tracks = db_get_blend_tracks(db, blend_id);
    current_playlist_id = -1;
    current_blend_id = blend_id;
    is_viewing_blend = TRUE;
    current_track_index = -1;
    gtk_combo_box_set_active(GTK_COMBO_BOX(playlist_combo), -1);
    refresh_track_list();
}

static void on_friend_toggle(GtkCellRendererToggle *cell, gchar *path_str, gpointer user_data) {
    GtkListStore *store = GTK_LIST_STORE(user_data);
    GtkTreePath *path = gtk_tree_path_new_from_string(path_str);
    GtkTreeIter iter;
    if (gtk_tree_model_get_iter(GTK_TREE_MODEL(store), &iter, path)) {
        gboolean active = FALSE;
        gtk_tree_model_get(GTK_TREE_MODEL(store), &iter, 2, &active, -1);
        gtk_list_store_set(store, &iter, 2, !active, -1);
    }
    gtk_tree_path_free(path);
}

static GtkCssProvider* ensure_theme_provider(GtkCssProvider **cache, const char *css) {
    if (*cache) {
        return *cache;
    }
    GtkCssProvider *provider = gtk_css_provider_new();
    GError *error = NULL;
    gtk_css_provider_load_from_data(provider, css, -1, &error);
    if (error) {
        g_warning("Failed to load theme CSS: %s", error->message);
        g_error_free(error);
    }
    *cache = provider;
    return provider;
}

static void sync_theme_toggle_button(void) {
    if (!theme_toggle_button) return;
    theme_toggle_updating = TRUE;
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(theme_toggle_button), is_dark_theme);
    gtk_button_set_label(GTK_BUTTON(theme_toggle_button), is_dark_theme ? "☀ Light Theme" : "🌙 Dark Theme");
    theme_toggle_updating = FALSE;
}

static void apply_theme(gboolean use_dark) {
    GtkCssProvider *provider = ensure_theme_provider(
        use_dark ? &dark_theme_provider : &light_theme_provider,
        use_dark ? dark_theme_css : light_theme_css);
    GdkScreen *screen = gdk_screen_get_default();
    if (screen && provider) {
        if (active_theme_provider) {
            gtk_style_context_remove_provider_for_screen(screen, GTK_STYLE_PROVIDER(active_theme_provider));
        }
        gtk_style_context_add_provider_for_screen(screen, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
        active_theme_provider = provider;
    }
    is_dark_theme = use_dark;
    sync_theme_toggle_button();
    refresh_track_text_color();
}

static void on_theme_toggle(GtkToggleButton *button, gpointer user_data) {
    if (theme_toggle_updating) return;
    gboolean active = gtk_toggle_button_get_active(button);
    apply_theme(active);
}

static void refresh_track_text_color(void) {
    if (!track_text_renderer) return;
    const char *color = is_dark_theme ? "#f5f5f5" : "#1a1a1a";
    g_object_set(track_text_renderer, "foreground", color, NULL);
}

static char* sanitize_utf8_text(const char *text) {
    if (!text) {
        return g_strdup("");
    }
    if (g_utf8_validate(text, -1, NULL)) {
        return g_strdup(text);
    }
    return g_utf8_make_valid(text, -1);
}

// --- Add track to playlist ---
static void on_add_to_playlist_clicked(GtkButton *button, gpointer user_data) {
    if (current_track_index == -1 || !current_track) {
        GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                 GTK_DIALOG_MODAL,
                                                 GTK_MESSAGE_INFO,
                                                 GTK_BUTTONS_OK,
                                                 "Please select a track first!");
        gtk_dialog_run(GTK_DIALOG(msg));
        gtk_widget_destroy(msg);
        return;
    }
    
    // Get all playlists
    LinkedList *playlists = db_get_all_playlists(db);
    if (!playlists || playlists->size == 0) {
        GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                 GTK_DIALOG_MODAL,
                                                 GTK_MESSAGE_INFO,
                                                 GTK_BUTTONS_OK,
                                                 "No playlists found. Create one first!");
        gtk_dialog_run(GTK_DIALOG(msg));
        gtk_widget_destroy(msg);
        if (playlists) free_playlist_list(playlists);
        return;
    }
    
    // Create dialog to select playlist
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Add to Playlist",
                                                      GTK_WINDOW(main_window),
                                                      GTK_DIALOG_MODAL,
                                                      "_Cancel", GTK_RESPONSE_CANCEL,
                                                      "_Add", GTK_RESPONSE_OK,
                                                      NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *label = gtk_label_new("Select Playlist:");
    GtkWidget *combo = gtk_combo_box_text_new();
    
    for (int i = 0; i < playlists->size; i++) {
        Playlist *p = (Playlist*)ll_get(playlists, i);
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), NULL, p->name);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
    
    gtk_box_pack_start(GTK_BOX(content), label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), combo, FALSE, FALSE, 5);
    gtk_widget_show_all(content);
    
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    if (response == GTK_RESPONSE_OK) {
        int selected_idx = gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
        if (selected_idx >= 0) {
            Playlist *p = (Playlist*)ll_get(playlists, selected_idx);
            // Get current track count in playlist for position
            LinkedList *tracks = db_get_playlist_tracks(db, p->id);
            int position = tracks ? tracks->size : 0;
            if (tracks) ll_destroy(tracks);
            
            int result = db_add_track_to_playlist(db, p->id, current_track->id, position);
            if (result == 0) {
                printf("Added track '%s' to playlist '%s'\n", current_track->title, p->name);
            }
        }
    }
    
    gtk_widget_destroy(dialog);
    free_playlist_list(playlists);
}

// --- Refresh playlist combo box ---
static void refresh_playlist_combo() {
    if (!playlist_combo || !db) return;
    
    GtkListStore *store = GTK_LIST_STORE(gtk_combo_box_get_model(GTK_COMBO_BOX(playlist_combo)));
    if (!store) return;
    
    gtk_list_store_clear(store);
    
    GtkTreeIter iter;
    gtk_list_store_append(store, &iter);
    gtk_list_store_set(store, &iter, 0, "All Songs", 1, -1, 2, FALSE, -1);
    
    if (!is_logged_in || !current_user) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(playlist_combo), 0);
        return;
    }
    
    LinkedList *playlists = db_get_user_playlists(db, current_user->id);
    if (playlists && playlists->size > 0) {
        for (int i = 0; i < playlists->size; i++) {
            Playlist *p = (Playlist*)ll_get(playlists, i);
            if (!p || !p->name) continue;
            gboolean is_blend = p->is_blend;
            char label[256];
            if (is_blend) {
                snprintf(label, sizeof(label), "[B] %s", p->name);
            } else {
                snprintf(label, sizeof(label), "%s", p->name);
            }
            gtk_list_store_append(store, &iter);
            gtk_list_store_set(store, &iter, 0, label, 1, p->id, 2, is_blend, -1);
        }
        free_playlist_list(playlists);
    }
    
    gtk_combo_box_set_active(GTK_COMBO_BOX(playlist_combo), 0);
}

// --- Playback mode callbacks ---
static void on_shuffle_toggled(GtkToggleButton *button, gpointer user_data) {
    // Don't process if not logged in
    if (!is_logged_in || !current_user) {
        return;
    }
    
    gboolean active = gtk_toggle_button_get_active(button);
    set_shuffle(active ? 1 : 0);
    
    if (active) {
        if (all_tracks) {
            shuffle_track_list();
        }
        if (user_prefs) {
            user_prefs->shuffle_enabled = 1;
            if (db && current_user) {
                db_save_user_preferences(db, user_prefs);
            }
        }
    } else {
        if (shuffled_tracks) {
            ll_destroy(shuffled_tracks);
            shuffled_tracks = NULL;
        }
        if (user_prefs) {
            user_prefs->shuffle_enabled = 0;
            if (db && current_user) {
                db_save_user_preferences(db, user_prefs);
            }
        }
    }
}

static void on_repeat_clicked(GtkButton *button, gpointer user_data) {
    // Don't process if not logged in
    if (!is_logged_in || !current_user) {
        return;
    }
    
    RepeatMode current = get_repeat_mode();
    RepeatMode next = (current + 1) % 3; // Cycle: None -> One -> All -> None
    set_repeat_mode(next);
    
    const char *labels[] = {"Repeat: Off", "Repeat: One", "Repeat: All"};
    gtk_button_set_label(button, labels[next]);
    
    if (user_prefs) {
        user_prefs->repeat_mode = next;
        if (db && current_user) {
            db_save_user_preferences(db, user_prefs);
        }
    }
}

static void on_crossfade_changed(GtkSpinButton *spin, gpointer user_data) {
    // Don't process if not logged in or widgets not ready
    if (!is_logged_in || !current_user || !user_prefs) {
        return;
    }
    
    double value = gtk_spin_button_get_value(spin);
    set_crossfade_duration(value);
    
    user_prefs->crossfade_duration = value;
    if (db && current_user) {
        db_save_user_preferences(db, user_prefs);
    }
}

// --- User authentication dialogs ---
static void show_login_dialog(GtkWidget *widget, gpointer user_data) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Login",
                                                      GTK_WINDOW(main_window),
                                                      GTK_DIALOG_MODAL,
                                                      "_Cancel", GTK_RESPONSE_CANCEL,
                                                      "_Login", GTK_RESPONSE_OK,
                                                      NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    GtkWidget *username_label = gtk_label_new("Username:");
    GtkWidget *username_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(username_entry), "Enter username");
    
    GtkWidget *password_label = gtk_label_new("Password:");
    GtkWidget *password_entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(password_entry), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(password_entry), "Enter password");
    
    gtk_box_pack_start(GTK_BOX(content), username_label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), username_entry, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), password_label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), password_entry, FALSE, FALSE, 5);
    gtk_widget_show_all(content);
    
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    if (response == GTK_RESPONSE_OK) {
        const char *username = gtk_entry_get_text(GTK_ENTRY(username_entry));
        const char *password = gtk_entry_get_text(GTK_ENTRY(password_entry));
        
        User *user = db_authenticate_user(db, username, password);
        if (user) {
            // Get user with profile
            current_user = db_get_user_with_profile(db, user->id);
            if (!current_user) {
                // Fallback: use basic user info if profile doesn't exist
                current_user = user;
                user = NULL; // Don't free it, we're using it
                // Try to create profile
                db_create_user_profile(db, current_user->id);
            } else {
                db_free_user(user); // Free the basic user, use the one with profile
            }
            
            if (current_user) {
                is_logged_in = TRUE;
                is_admin_logged_in = current_user->is_admin;
            
                // Set user as online
                db_update_user_online_status(db, current_user->id, 1);
                
                // Load user preferences
                user_prefs = db_get_user_preferences(db, current_user->id);
                if (user_prefs) {
                    apply_user_preferences();
                }
                
                // Show online users panel
                if (online_users_panel) {
                    gtk_widget_set_visible(online_users_panel, TRUE);
                }
                refresh_online_users_panel(NULL);
                refresh_blend_playlist_list();
                
                // Switch to main interface
                show_main_interface();
                update_user_display();
                
                GtkWidget *success_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                                 GTK_DIALOG_MODAL,
                                                                 GTK_MESSAGE_INFO,
                                                                 GTK_BUTTONS_OK,
                                                                 "Login Successful! Welcome %s!", 
                                                                 current_user->username ? current_user->username : "User");
                gtk_dialog_run(GTK_DIALOG(success_msg));
                gtk_widget_destroy(success_msg);
            } else {
                GtkWidget *error_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                               GTK_DIALOG_MODAL,
                                                               GTK_MESSAGE_ERROR,
                                                               GTK_BUTTONS_OK,
                                                               "Failed to load user data after authentication!");
                gtk_dialog_run(GTK_DIALOG(error_msg));
                gtk_widget_destroy(error_msg);
            }
        } else {
            GtkWidget *error_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                           GTK_DIALOG_MODAL,
                                                           GTK_MESSAGE_ERROR,
                                                           GTK_BUTTONS_OK,
                                                           "Invalid username or password!");
            gtk_dialog_run(GTK_DIALOG(error_msg));
            gtk_widget_destroy(error_msg);
        }
    }
    
    gtk_widget_destroy(dialog);
}

static void show_register_dialog(GtkWidget *widget, gpointer user_data) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Register New Account",
                                                      GTK_WINDOW(main_window),
                                                      GTK_DIALOG_MODAL,
                                                      "_Cancel", GTK_RESPONSE_CANCEL,
                                                      "_Register", GTK_RESPONSE_OK,
                                                      NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    GtkWidget *username_label = gtk_label_new("Username:");
    GtkWidget *username_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(username_entry), "Choose a username");
    
    GtkWidget *password_label = gtk_label_new("Password:");
    GtkWidget *password_entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(password_entry), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(password_entry), "Choose a password");
    
    GtkWidget *email_label = gtk_label_new("Email (optional):");
    GtkWidget *email_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(email_entry), "your@email.com");
    
    gtk_box_pack_start(GTK_BOX(content), username_label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), username_entry, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), password_label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), password_entry, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), email_label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), email_entry, FALSE, FALSE, 5);
    gtk_widget_show_all(content);
    
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    if (response == GTK_RESPONSE_OK) {
        const char *username = gtk_entry_get_text(GTK_ENTRY(username_entry));
        const char *password = gtk_entry_get_text(GTK_ENTRY(password_entry));
        const char *email = gtk_entry_get_text(GTK_ENTRY(email_entry));
        
        if (!username || strlen(username) == 0 || !password || strlen(password) == 0) {
            GtkWidget *error_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                           GTK_DIALOG_MODAL,
                                                           GTK_MESSAGE_ERROR,
                                                           GTK_BUTTONS_OK,
                                                           "Username and password are required!");
            gtk_dialog_run(GTK_DIALOG(error_msg));
            gtk_widget_destroy(error_msg);
        } else {
            int user_id = db_register_user(db, username, password, email);
            if (user_id > 0) {
                // Auto-login after registration - try to get user with profile
                // If profile doesn't exist yet, try creating it again
                current_user = db_get_user_with_profile(db, user_id);
                if (!current_user) {
                    // Try to create profile again in case it failed
                    db_create_user_profile(db, user_id);
                    db_update_user_online_status(db, user_id, 1);
                    // Try again to get user
                    current_user = db_get_user_with_profile(db, user_id);
                }
                
                if (!current_user) {
                    // Last resort: get basic user info
                    current_user = db_get_user_by_id(db, user_id);
                    if (current_user) {
                        // Manually set online status
                        current_user->is_online = 1;
                        db_update_user_online_status(db, user_id, 1);
                    }
                }
                
                if (!current_user) {
                    GtkWidget *error_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                                   GTK_DIALOG_MODAL,
                                                                   GTK_MESSAGE_ERROR,
                                                                   GTK_BUTTONS_OK,
                                                                   "Registration succeeded but failed to load user data. Please try logging in.");
                    gtk_dialog_run(GTK_DIALOG(error_msg));
                    gtk_widget_destroy(error_msg);
                } else {
                    is_logged_in = TRUE;
                    is_admin_logged_in = current_user->is_admin;
                    
                    // Set user as online
                    db_update_user_online_status(db, current_user->id, 1);
                    
                    user_prefs = db_get_user_preferences(db, user_id);
                    if (user_prefs) {
                        apply_user_preferences();
                    }
                    
                    // Switch to main interface
                    show_main_interface();
                    update_user_display();
                    
                    // Show online users panel
                    if (online_users_panel) {
                        gtk_widget_set_visible(online_users_panel, TRUE);
                    }
                    refresh_online_users_panel(NULL);
                    refresh_blend_playlist_list();
                    
                    GtkWidget *success_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                                     GTK_DIALOG_MODAL,
                                                                     GTK_MESSAGE_INFO,
                                                                     GTK_BUTTONS_OK,
                                                                     "Registration Successful! Welcome %s!", username);
                    gtk_dialog_run(GTK_DIALOG(success_msg));
                    gtk_widget_destroy(success_msg);
                }
            } else if (user_id == -2) {
                GtkWidget *error_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                               GTK_DIALOG_MODAL,
                                                               GTK_MESSAGE_ERROR,
                                                               GTK_BUTTONS_OK,
                                                               "Username already exists! Please choose a different username.");
                gtk_dialog_run(GTK_DIALOG(error_msg));
                gtk_widget_destroy(error_msg);
            } else {
                char error_text[256];
                snprintf(error_text, sizeof(error_text), 
                        "Registration failed! Error code: %d\n\nPlease check:\n- Database is accessible\n- Username is valid\n- Password is not empty", user_id);
                GtkWidget *error_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                               GTK_DIALOG_MODAL,
                                                               GTK_MESSAGE_ERROR,
                                                               GTK_BUTTONS_OK,
                                                               "%s", error_text);
                gtk_dialog_run(GTK_DIALOG(error_msg));
                gtk_widget_destroy(error_msg);
            }
        }
    }
    
    gtk_widget_destroy(dialog);
}

static void on_user_logout(GtkButton *button, gpointer user_data) {
    if (current_user) {
        // Set user as offline
        db_update_user_online_status(db, current_user->id, 0);
        db_free_user(current_user);
        current_user = NULL;
    }
    if (user_prefs) {
        db_free_preferences(user_prefs);
        user_prefs = NULL;
    }
    is_logged_in = FALSE;
    is_admin_logged_in = FALSE;
    
    // Hide online users panel
    if (online_users_panel) {
        gtk_widget_set_visible(online_users_panel, FALSE);
    }
    if (blend_playlist_section) {
        gtk_widget_set_visible(blend_playlist_section, FALSE);
    }
    if (blend_playlist_tree) {
        GtkTreeModel *model = gtk_tree_view_get_model(GTK_TREE_VIEW(blend_playlist_tree));
        if (model) {
            GtkListStore *store = GTK_LIST_STORE(model);
            gtk_list_store_clear(store);
        }
    }
    reset_blend_selection();
    
    // Stop playback
    stop_song();
    is_playing = FALSE;
    
    // Clear current track
    current_track = NULL;
    current_track_index = -1;
    
    // Clear track lists
    if (current_playlist_tracks) {
        ll_destroy(current_playlist_tracks);
        current_playlist_tracks = NULL;
    }
    if (shuffled_tracks) {
        ll_destroy(shuffled_tracks);
        shuffled_tracks = NULL;
    }
    
    // Switch back to login screen - ensure only login is visible
    show_login_screen();
    if (login_container) {
        gtk_widget_show_all(login_container);
    }
    if (main_content_container) {
        gtk_widget_hide(main_content_container);
    }
    
    GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                             GTK_DIALOG_MODAL,
                                             GTK_MESSAGE_INFO,
                                             GTK_BUTTONS_OK,
                                             "Logged out successfully!");
    gtk_dialog_run(GTK_DIALOG(msg));
    gtk_widget_destroy(msg);
}

static void apply_user_preferences(void) {
    if (!user_prefs) return;
    
    // Only apply preferences if UI widgets are ready
    if (!shuffle_button || !repeat_button || !crossfade_spin) {
        return;
    }
    
    set_shuffle(user_prefs->shuffle_enabled);
    set_repeat_mode(user_prefs->repeat_mode);
    set_crossfade_duration(user_prefs->crossfade_duration);
    
    // Update UI
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(shuffle_button), user_prefs->shuffle_enabled);
    const char *labels[] = {"🔁 Repeat: Off", "🔂 Repeat: One", "🔁 Repeat: All"};
    gtk_button_set_label(GTK_BUTTON(repeat_button), labels[user_prefs->repeat_mode]);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(crossfade_spin), user_prefs->crossfade_duration);
    
    if (user_prefs->shuffle_enabled && all_tracks) {
        shuffle_track_list();
    }
}

// --- Show/Hide Interface Functions ---
static void show_login_screen(void) {
    if (login_container) {
        gtk_widget_set_visible(login_container, TRUE);
        gtk_widget_show(login_container);
    }
    if (main_content_container) {
        gtk_widget_set_visible(main_content_container, FALSE);
        gtk_widget_hide(main_content_container);
    }
    if (blend_playlist_section) {
        gtk_widget_set_visible(blend_playlist_section, FALSE);
    }
}

static void show_main_interface(void) {
    if (login_container) {
        gtk_widget_set_visible(login_container, FALSE);
        gtk_widget_hide(login_container);
    }
    if (main_content_container) {
        gtk_widget_set_visible(main_content_container, TRUE);
        gtk_widget_show_all(main_content_container);
    }
    
    // Initialize UI elements now that user is logged in
    if (playlist_combo && track_tree_view) {
        refresh_playlist_combo();
        refresh_track_list();
    }
    refresh_blend_playlist_list();
    
    // Start timeline update
    g_timeout_add(1000, update_timeline, NULL);
    
    // Start online users refresh
    g_timeout_add(10000, refresh_online_users_panel, NULL);
}

static void update_user_display(void) {
    if (user_name_label && current_user) {
        const char *name = current_user->username ? current_user->username : "User";
        char user_text[256];
        snprintf(user_text, sizeof(user_text), "Logged in as: %s", name);
        gtk_label_set_text(GTK_LABEL(user_name_label), user_text);
    } else if (user_name_label) {
        gtk_label_set_text(GTK_LABEL(user_name_label), "Not logged in");
    }
}

// Helper to free user list properly (User objects, not Track objects)
static void free_user_list(LinkedList *list) {
    if (!list) return;
    // First, free all User objects
    LLNode *cur = list->head;
    while (cur) {
        LLNode *tmp = cur;
        cur = cur->next;
        if (tmp->track) {
            // Cast to User* since we stored User objects as Track*
            User *u = (User*)tmp->track;
            if (u) db_free_user(u);
        }
        free(tmp);
    }
    // Free the list structure itself
    free(list);
}

static gboolean refresh_online_users_panel(gpointer data) {
    if (!online_users_list || !is_logged_in || !current_user || !db) return TRUE;
    
    GtkListStore *store = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(online_users_list)));
    if (!store) return TRUE;
    
    gtk_list_store_clear(store);
    
    LinkedList *online_users = db_get_online_users(db, current_user->id);
    if (online_users) {
        GtkTreeIter iter;
        for (int i = 0; i < online_users->size; i++) {
            User *u = (User*)ll_get(online_users, i);
            if (u && u->username) {
                char display[256] = {0};
                const char *name = u->username ? u->username : "Unknown";
                snprintf(display, sizeof(display), "%s%s", u->is_online ? "Online: " : "Offline: ", name);
                gtk_list_store_append(store, &iter);
                gtk_list_store_set(store, &iter, 0, display, 1, u->id, 2, 0, -1);
            }
        }
        // Free the list properly (User objects, not Track objects)
        free_user_list(online_users);
    }
    return TRUE; // Continue timeout
}

static void on_add_friend_clicked(GtkButton *button, gpointer user_data) {
    if (!is_logged_in || !current_user) {
        GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                 GTK_DIALOG_MODAL,
                                                 GTK_MESSAGE_INFO,
                                                 GTK_BUTTONS_OK,
                                                 "Please login first!");
        gtk_dialog_run(GTK_DIALOG(msg));
        gtk_widget_destroy(msg);
        return;
    }
    
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Add Friend",
                                                      GTK_WINDOW(main_window),
                                                      GTK_DIALOG_MODAL,
                                                      "_Cancel", GTK_RESPONSE_CANCEL,
                                                      "_Search", GTK_RESPONSE_OK,
                                                      NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *label = gtk_label_new("Search for user:");
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Enter username");
    
    gtk_box_pack_start(GTK_BOX(content), label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), entry, FALSE, FALSE, 5);
    gtk_widget_show_all(content);
    
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    if (response == GTK_RESPONSE_OK) {
        const char *query = gtk_entry_get_text(GTK_ENTRY(entry));
        if (query && strlen(query) > 0) {
            LinkedList *results = db_search_users(db, query, current_user->id);
            if (results && results->size > 0) {
                // Show user selection dialog
                GtkWidget *select_dialog = gtk_dialog_new_with_buttons("Select User",
                                                                        GTK_WINDOW(main_window),
                                                                        GTK_DIALOG_MODAL,
                                                                        "_Cancel", GTK_RESPONSE_CANCEL,
                                                                        "_Add", GTK_RESPONSE_OK,
                                                                        NULL);
                GtkWidget *select_content = gtk_dialog_get_content_area(GTK_DIALOG(select_dialog));
                GtkListStore *user_store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_INT);
                GtkWidget *user_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(user_store));
                
                GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
                GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes("User", renderer, "text", 0, NULL);
                gtk_tree_view_append_column(GTK_TREE_VIEW(user_tree), col);
                
                GtkTreeIter iter;
                for (int i = 0; i < results->size; i++) {
                    User *u = (User*)ll_get(results, i);
                    const char *name = u->display_name ? u->display_name : u->username;
                    gtk_list_store_append(user_store, &iter);
                    gtk_list_store_set(user_store, &iter, 0, name, 1, u->id, -1);
                }
                
                GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
                gtk_container_add(GTK_CONTAINER(scroll), user_tree);
                gtk_box_pack_start(GTK_BOX(select_content), scroll, TRUE, TRUE, 5);
                gtk_widget_show_all(select_content);
                
                int select_response = gtk_dialog_run(GTK_DIALOG(select_dialog));
                if (select_response == GTK_RESPONSE_OK) {
                    GtkTreeSelection *selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(user_tree));
                    GtkTreeModel *model;
                    GtkTreeIter selected_iter;
                    if (gtk_tree_selection_get_selected(selection, &model, &selected_iter)) {
                        int user_id;
                        gtk_tree_model_get(model, &selected_iter, 1, &user_id, -1);
                        int result = db_send_friend_request(db, current_user->id, user_id);
                        if (result == 0) {
                            GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                                     GTK_DIALOG_MODAL,
                                                                     GTK_MESSAGE_INFO,
                                                                     GTK_BUTTONS_OK,
                                                                     "Friend request sent successfully!");
                            gtk_dialog_run(GTK_DIALOG(msg));
                            gtk_widget_destroy(msg);
                            // Refresh online users to show updated status
                            refresh_online_users_panel(NULL);
                        } else if (result == -2) {
                            GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                                     GTK_DIALOG_MODAL,
                                                                     GTK_MESSAGE_WARNING,
                                                                     GTK_BUTTONS_OK,
                                                                     "Friend request already exists or you are already friends!");
                            gtk_dialog_run(GTK_DIALOG(msg));
                            gtk_widget_destroy(msg);
                        } else {
                            GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                                     GTK_DIALOG_MODAL,
                                                                     GTK_MESSAGE_ERROR,
                                                                     GTK_BUTTONS_OK,
                                                                     "Failed to send friend request. Please try again.");
                            gtk_dialog_run(GTK_DIALOG(msg));
                            gtk_widget_destroy(msg);
                        }
                    }
                }
                
                // Free results properly (User objects, not Track objects)
                free_user_list(results);
                gtk_widget_destroy(select_dialog);
            } else {
                GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                         GTK_DIALOG_MODAL,
                                                         GTK_MESSAGE_INFO,
                                                         GTK_BUTTONS_OK,
                                                         "No users found!");
                gtk_dialog_run(GTK_DIALOG(msg));
                gtk_widget_destroy(msg);
            }
        }
    }
    
    gtk_widget_destroy(dialog);
}

// Accept friend request handler
static void on_accept_friend_request(GtkButton *button, gpointer user_data) {
    GtkWidget *tree = GTK_WIDGET(user_data);
    if (!tree || !is_logged_in || !current_user) return;
    
    GtkTreeSelection *selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    GtkTreeModel *model;
    GtkTreeIter iter;
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        int friendship_id;
        gtk_tree_model_get(model, &iter, 1, &friendship_id, -1);
        if (db_accept_friend_request(db, friendship_id) == 0) {
            GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                     GTK_DIALOG_MODAL,
                                                     GTK_MESSAGE_INFO,
                                                     GTK_BUTTONS_OK,
                                                     "Friend request accepted!");
            gtk_dialog_run(GTK_DIALOG(msg));
            gtk_widget_destroy(msg);
            // Refresh friends panel
            show_friends_panel();
        }
    }
}

// Reject friend request handler
static void on_reject_friend_clicked(GtkButton *button, gpointer user_data) {
    GtkWidget *tree = GTK_WIDGET(user_data);
    if (!tree || !is_logged_in || !current_user) return;
    
    GtkTreeSelection *selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    GtkTreeModel *model;
    GtkTreeIter iter;
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        int friendship_id;
        gtk_tree_model_get(model, &iter, 1, &friendship_id, -1);
        if (db_reject_friend_request(db, friendship_id) == 0) {
            GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                     GTK_DIALOG_MODAL,
                                                     GTK_MESSAGE_INFO,
                                                     GTK_BUTTONS_OK,
                                                     "Friend request rejected.");
            gtk_dialog_run(GTK_DIALOG(msg));
            gtk_widget_destroy(msg);
            // Refresh friends panel
            show_friends_panel();
        }
    }
}

static void show_friends_panel(void) {
    if (!is_logged_in || !current_user) return;
    
    GtkWidget *dialog = gtk_dialog_new_with_buttons("My Friends",
                                                     GTK_WINDOW(main_window),
                                                     GTK_DIALOG_MODAL,
                                                     "_Close", GTK_RESPONSE_CLOSE,
                                                     NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    // Friends list
    GtkListStore *friend_store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT);
    GtkWidget *friend_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(friend_store));
    
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes("Friend", renderer, "text", 0, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(friend_tree), col);
    
    LinkedList *friends = db_get_friends(db, current_user->id);
    GtkTreeIter iter;
    if (friends) {
        for (int i = 0; i < friends->size; i++) {
            User *u = (User*)ll_get(friends, i);
            const char *name = u->username ? u->username : "Unknown";
            char display[256];
            snprintf(display, sizeof(display), "%s%s", u->is_online ? "Online: " : "Offline: ", name);
            gtk_list_store_append(friend_store, &iter);
            gtk_list_store_set(friend_store, &iter, 0, display, 1, u->id, 2, 0, -1);
        }
        // Free friends list properly (User objects, not Track objects)
        free_user_list(friends);
    }
    
    // Pending requests section
    GtkWidget *pending_label = gtk_label_new("Pending Friend Requests:");
    gtk_widget_set_margin_top(pending_label, 15);
    gtk_box_pack_start(GTK_BOX(content), pending_label, FALSE, FALSE, 5);
    
    GtkListStore *pending_store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT);
    GtkWidget *pending_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(pending_store));
    
    GtkCellRenderer *pending_renderer = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *pending_col = gtk_tree_view_column_new_with_attributes("Request From", pending_renderer, "text", 0, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(pending_tree), pending_col);
    
    LinkedList *pending = db_get_pending_requests(db, current_user->id);
    int pending_count = 0;
    if (pending) {
        pending_count = pending->size;
        for (int i = 0; i < pending->size; i++) {
            Friendship *f = (Friendship*)ll_get(pending, i);
            if (f) {
                // Get the username of the requester
                User *requester = db_get_user_by_id(db, f->requested_by);
                char display[256] = {0};
                if (requester && requester->username) {
                    snprintf(display, sizeof(display), "From: %s", requester->username);
                } else {
                    snprintf(display, sizeof(display), "From user ID: %d", f->requested_by);
                }
                if (requester) db_free_user(requester);
                
                gtk_list_store_append(pending_store, &iter);
                gtk_list_store_set(pending_store, &iter, 0, display, 1, f->id, 2, 1, -1);
            }
        }
        // Free pending list properly (Friendship objects, not Track objects)
        LLNode *cur = pending->head;
        while (cur) {
            LLNode *tmp = cur;
            cur = cur->next;
            if (tmp->track) {
                Friendship *f = (Friendship*)tmp->track;
                if (f) db_free_friendship(f);
            }
            free(tmp);
        }
        free(pending);
        pending = NULL;
    }
    
    // Friends list scroll
    GtkWidget *scroll1 = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scroll1), 200);
    gtk_container_add(GTK_CONTAINER(scroll1), friend_tree);
    gtk_box_pack_start(GTK_BOX(content), scroll1, TRUE, TRUE, 5);
    
    // Pending requests scroll
    GtkWidget *scroll2 = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scroll2), 150);
    gtk_container_add(GTK_CONTAINER(scroll2), pending_tree);
    gtk_box_pack_start(GTK_BOX(content), scroll2, TRUE, TRUE, 5);
    
    // Add Accept/Reject buttons for pending requests if any exist
    if (pending_count > 0) {
        GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        GtkWidget *accept_btn = gtk_button_new_with_label("Accept Selected");
        GtkWidget *reject_btn = gtk_button_new_with_label("Reject Selected");
        gtk_box_pack_start(GTK_BOX(button_box), accept_btn, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(button_box), reject_btn, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(content), button_box, FALSE, FALSE, 5);
        
        // Connect accept/reject handlers
        g_signal_connect(accept_btn, "clicked", G_CALLBACK(on_accept_friend_request), pending_tree);
        g_signal_connect(reject_btn, "clicked", G_CALLBACK(on_reject_friend_clicked), pending_tree);
    }
    
    gtk_widget_show_all(content);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void create_blend_playlist_dialog(GtkWidget *widget, gpointer user_data) {
    if (!is_logged_in || !current_user) {
        GtkWidget *msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                 GTK_DIALOG_MODAL,
                                                 GTK_MESSAGE_INFO,
                                                 GTK_BUTTONS_OK,
                                                 "Please login to create a blend playlist!");
        gtk_dialog_run(GTK_DIALOG(msg));
        gtk_widget_destroy(msg);
        return;
    }
    
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Create Blend Playlist",
                                                      GTK_WINDOW(main_window),
                                                      GTK_DIALOG_MODAL,
                                                      "_Cancel", GTK_RESPONSE_CANCEL,
                                                      "_Create", GTK_RESPONSE_OK,
                                                      NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *label = gtk_label_new("Blend Playlist Name:");
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Enter blend playlist name");
    
    // Friend selection
    GtkWidget *friend_label = gtk_label_new("Select Friends to Add:");
    GtkListStore *friend_store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_INT);
    GtkWidget *friend_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(friend_store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(friend_tree), FALSE);
    
    GtkCellRenderer *renderer = gtk_cell_renderer_toggle_new();
    GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes("Add", renderer, "active", 2, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(friend_tree), col);
    
    GtkCellRenderer *name_renderer = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *name_col = gtk_tree_view_column_new_with_attributes("Friend", name_renderer, "text", 0, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(friend_tree), name_col);
    
    LinkedList *friends = db_get_friends(db, current_user->id);
    GtkTreeIter iter;
    if (friends) {
        for (int i = 0; i < friends->size; i++) {
            User *u = (User*)ll_get(friends, i);
            const char *name = u->display_name ? u->display_name : u->username;
            gtk_list_store_append(friend_store, &iter);
            gtk_list_store_set(friend_store, &iter, 0, name, 1, u->id, 2, FALSE, -1);
        }
        // Free friends list properly (User objects, not Track objects)
        free_user_list(friends);
    }
    
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scroll), 150);
    gtk_container_add(GTK_CONTAINER(scroll), friend_tree);
    
    gtk_box_pack_start(GTK_BOX(content), label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), entry, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), friend_label, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(content), scroll, TRUE, TRUE, 5);
    gtk_widget_show_all(content);
    
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    if (response == GTK_RESPONSE_OK) {
        const char *name = gtk_entry_get_text(GTK_ENTRY(entry));
        if (name && strlen(name) > 0) {
            int blend_id = db_create_blend_playlist(db, name, current_user->id);
            if (blend_id > 0) {
                // Add selected friends as contributors
                GtkTreeModel *model = gtk_tree_view_get_model(GTK_TREE_VIEW(friend_tree));
                if (gtk_tree_model_get_iter_first(model, &iter)) {
                    do {
                        gboolean selected;
                        int friend_id;
                        gtk_tree_model_get(model, &iter, 1, &friend_id, 2, &selected, -1);
                        if (selected) {
                            db_add_contributor_to_blend(db, blend_id, friend_id);
                        }
                    } while (gtk_tree_model_iter_next(model, &iter));
                }
                
                printf("Created blend playlist: %s (ID: %d)\n", name, blend_id);
                refresh_playlist_combo();
                refresh_blend_playlist_list();
                
                GtkWidget *success_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                                 GTK_DIALOG_MODAL,
                                                                 GTK_MESSAGE_INFO,
                                                                 GTK_BUTTONS_OK,
                                                                 "Blend playlist created! Friends can now add tracks.");
                gtk_dialog_run(GTK_DIALOG(success_msg));
                gtk_widget_destroy(success_msg);
            }
        }
    }
    
    gtk_widget_destroy(dialog);
}

// --- Control bar ---
static GtkWidget* create_controls(void) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_bottom(box, 10);

    // Timeline section with better layout
    GtkWidget *timeline_section = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_margin_bottom(timeline_section, 8);

    GtkWidget *time_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    time_label_current = gtk_label_new("0:00");
    if (time_label_current) {
        gtk_widget_set_size_request(time_label_current, 50, -1);
        gtk_box_pack_start(GTK_BOX(time_box), time_label_current, FALSE, FALSE, 0);
    }

    timeline_slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 300, 1);
    if (timeline_slider) {
        gtk_range_set_value(GTK_RANGE(timeline_slider), 0);
        gtk_scale_set_draw_value(GTK_SCALE(timeline_slider), FALSE);
        gtk_widget_set_hexpand(timeline_slider, TRUE);
        gtk_box_pack_start(GTK_BOX(time_box), timeline_slider, TRUE, TRUE, 0);
    }

    time_label_total = gtk_label_new("0:00");
    if (time_label_total) {
        gtk_widget_set_size_request(time_label_total, 50, -1);
        gtk_box_pack_start(GTK_BOX(time_box), time_label_total, FALSE, FALSE, 0);
    }

    gtk_box_pack_start(GTK_BOX(timeline_section), time_box, TRUE, TRUE, 0);

    // Playback controls section with better spacing
    GtkWidget *controls_section = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_widget_set_margin_bottom(controls_section, 12);

    // Previous button
    GtkWidget *prev_btn = gtk_button_new_with_label("⏮");
    if (prev_btn) {
        gtk_widget_set_size_request(prev_btn, 60, 40);
        g_signal_connect(prev_btn, "clicked", G_CALLBACK(on_previous_clicked), NULL);
        gtk_box_pack_start(GTK_BOX(controls_section), prev_btn, FALSE, FALSE, 0);
    }

    // Play button
    GtkWidget *play_btn = gtk_button_new_with_label("▶");
    if (play_btn) {
        gtk_widget_set_size_request(play_btn, 80, 40);
        g_signal_connect(play_btn, "clicked", G_CALLBACK(on_play_clicked), NULL);
        gtk_box_pack_start(GTK_BOX(controls_section), play_btn, FALSE, FALSE, 0);
    }

    // Pause button
    GtkWidget *pause_btn = gtk_button_new_with_label("⏸");
    if (pause_btn) {
        gtk_widget_set_size_request(pause_btn, 80, 40);
        g_signal_connect(pause_btn, "clicked", G_CALLBACK(on_pause_clicked), NULL);
        gtk_box_pack_start(GTK_BOX(controls_section), pause_btn, FALSE, FALSE, 0);
    }

    // Next button
    GtkWidget *next_btn = gtk_button_new_with_label("⏭");
    if (next_btn) {
        gtk_widget_set_size_request(next_btn, 60, 40);
        g_signal_connect(next_btn, "clicked", G_CALLBACK(on_next_clicked), NULL);
        gtk_box_pack_start(GTK_BOX(controls_section), next_btn, FALSE, FALSE, 0);
    }

    // Volume section with better layout
    GtkWidget *volume_section = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_bottom(volume_section, 8);

    GtkWidget *volume_label = gtk_label_new("🔊 Volume:");
    if (volume_label) {
        gtk_widget_set_size_request(volume_label, 90, -1);
        gtk_box_pack_start(GTK_BOX(volume_section), volume_label, FALSE, FALSE, 0);
    }

    volume_slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.0, 1.0, 0.01);
    if (volume_slider) {
        gtk_range_set_value(GTK_RANGE(volume_slider), 1.0);
        gtk_scale_set_draw_value(GTK_SCALE(volume_slider), TRUE);
        gtk_scale_set_value_pos(GTK_SCALE(volume_slider), GTK_POS_RIGHT);
        gtk_widget_set_size_request(volume_slider, 200, -1);
        gtk_widget_set_hexpand(volume_slider, TRUE);
        g_signal_connect(volume_slider, "value-changed", G_CALLBACK(on_volume_changed), NULL);
        gtk_box_pack_start(GTK_BOX(volume_section), volume_slider, TRUE, TRUE, 0);
    }

    // Video loop toggle button
    GtkWidget *loop_btn = gtk_toggle_button_new_with_label("🔄 Loop");
    if (loop_btn) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(loop_btn), video_loop_enabled);
        gtk_widget_set_size_request(loop_btn, 100, 40);
        g_signal_connect(loop_btn, "toggled", G_CALLBACK(on_video_loop_toggled), NULL);
        gtk_box_pack_start(GTK_BOX(volume_section), loop_btn, FALSE, FALSE, 0);
    }
    
    // Playback mode controls section
    GtkWidget *mode_section = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_margin_bottom(mode_section, 8);
    
    // Shuffle button
    shuffle_button = gtk_toggle_button_new_with_label("🔀 Shuffle");
    if (shuffle_button) {
        gtk_widget_set_size_request(shuffle_button, 120, 40);
        g_signal_connect(shuffle_button, "toggled", G_CALLBACK(on_shuffle_toggled), NULL);
        gtk_box_pack_start(GTK_BOX(mode_section), shuffle_button, FALSE, FALSE, 0);
    }
    
    // Repeat button
    repeat_button = gtk_button_new_with_label("🔁 Repeat: Off");
    if (repeat_button) {
        gtk_widget_set_size_request(repeat_button, 150, 40);
        g_signal_connect(repeat_button, "clicked", G_CALLBACK(on_repeat_clicked), NULL);
        gtk_box_pack_start(GTK_BOX(mode_section), repeat_button, FALSE, FALSE, 0);
    }
    
    // Crossfade control
    GtkWidget *crossfade_label = gtk_label_new("🎵 Crossfade (s):");
    if (crossfade_label) {
        gtk_widget_set_size_request(crossfade_label, 120, -1);
        gtk_box_pack_start(GTK_BOX(mode_section), crossfade_label, FALSE, FALSE, 0);
    }
    
    crossfade_spin = gtk_spin_button_new_with_range(0.0, 10.0, 0.5);
    if (crossfade_spin) {
        // Set initial value without triggering callback
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(crossfade_spin), 0.0);
        gtk_widget_set_size_request(crossfade_spin, 80, -1);
        g_signal_connect(crossfade_spin, "value-changed", G_CALLBACK(on_crossfade_changed), NULL);
        gtk_box_pack_start(GTK_BOX(mode_section), crossfade_spin, FALSE, FALSE, 0);
    }

    // Pack all sections into main box
    if (timeline_section) gtk_box_pack_start(GTK_BOX(box), timeline_section, FALSE, FALSE, 0);
    if (controls_section) gtk_box_pack_start(GTK_BOX(box), controls_section, FALSE, FALSE, 0);
    if (volume_section) gtk_box_pack_start(GTK_BOX(box), volume_section, FALSE, FALSE, 0);
    if (mode_section) gtk_box_pack_start(GTK_BOX(box), mode_section, FALSE, FALSE, 0);

    return box;
}

// --- Playlist management bar ---
static GtkWidget* create_playlist_bar(void) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    
    GtkWidget *label = gtk_label_new("📋 Playlist:");
    gtk_widget_set_size_request(label, 80, -1);
    gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 0);
    
    GtkListStore *store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_INT);
    playlist_combo = gtk_combo_box_new_with_model(GTK_TREE_MODEL(store));
    g_object_unref(store);
    
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(playlist_combo), renderer, TRUE);
    gtk_cell_layout_set_attributes(GTK_CELL_LAYOUT(playlist_combo), renderer, "text", 0, NULL);
    
    gtk_widget_set_hexpand(playlist_combo, TRUE);
    gtk_box_pack_start(GTK_BOX(box), playlist_combo, TRUE, TRUE, 0);
    
    g_signal_connect(playlist_combo, "changed", G_CALLBACK(on_playlist_changed), NULL);
    
    GtkWidget *new_playlist_btn = gtk_button_new_with_label("➕ New");
    gtk_widget_set_size_request(new_playlist_btn, 100, -1);
    g_signal_connect(new_playlist_btn, "clicked", G_CALLBACK(on_new_playlist_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(box), new_playlist_btn, FALSE, FALSE, 0);
    
    GtkWidget *add_to_playlist_btn = gtk_button_new_with_label("➕ Add Track");
    gtk_widget_set_size_request(add_to_playlist_btn, 100, -1);
    g_signal_connect(add_to_playlist_btn, "clicked", G_CALLBACK(on_add_to_playlist_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(box), add_to_playlist_btn, FALSE, FALSE, 0);
    
    return box;
}

// Global admin panel widgets for real-time updates
static GtkWidget *admin_window = NULL;
static GtkTextBuffer *stack_buffer = NULL;
static GtkTextBuffer *queue_buffer = NULL;
static GtkTextBuffer *list_buffer = NULL;
static GtkTextBuffer *stats_buffer = NULL;

// Refresh admin panel data
static void refresh_admin_panel_data() {
    if (!admin_window || !gtk_widget_get_visible(admin_window)) return;
    
    // Update Stack tab
    if (stack_buffer) {
        char stack_text[4096] = "STACK - Recently Played Songs (LIFO)\n";
        strcat(stack_text, "=========================================\n\n");
        
        if (recently_played_stack && recently_played_stack->size > 0) {
            StackNode *node = recently_played_stack->top;
            int position = 1;
            while (node) {
                Track *t = node->track;
                char line[256];
                snprintf(line, sizeof(line), "%d. %s - %s\n", 
                        position++, t->title, t->artist ? t->artist : "Unknown");
                strcat(stack_text, line);
                node = node->next;
            }
            char size_info[64];
            snprintf(size_info, sizeof(size_info), "\nTotal: %d songs in stack\n", recently_played_stack->size);
            strcat(stack_text, size_info);
        } else {
            strcat(stack_text, "No songs played yet.\n");
        }
        gtk_text_buffer_set_text(stack_buffer, stack_text, -1);
    }
    
    // Update Queue tab
    if (queue_buffer) {
        char queue_text[4096] = "QUEUE - Upcoming Songs (FIFO)\n";
        strcat(queue_text, "=====================================\n\n");
        
        if (upcoming_queue && upcoming_queue->size > 0) {
            QNode *node = upcoming_queue->front;
            int position = 1;
            while (node) {
                Track *t = node->track;
                char line[256];
                snprintf(line, sizeof(line), "%d. %s - %s\n", 
                        position++, t->title, t->artist ? t->artist : "Unknown");
                strcat(queue_text, line);
                node = node->next;
            }
            char size_info[64];
            snprintf(size_info, sizeof(size_info), "\nTotal: %d songs in queue\n", upcoming_queue->size);
            strcat(queue_text, size_info);
        } else {
            strcat(queue_text, "No upcoming songs in queue.\n");
        }
        gtk_text_buffer_set_text(queue_buffer, queue_text, -1);
    }
    
    // Update LinkedList tab
    if (list_buffer) {
        char list_text[4096] = "LINKED LIST - Current Playlist Traversal\n";
        strcat(list_text, "============================================\n\n");
        
        LinkedList *current_list = (current_playlist_id == -1) ? all_tracks : current_playlist_tracks;
        if (current_list && current_list->size > 0) {
            LLNode *node = current_list->head;
            int position = 1;
            while (node) {
                Track *t = node->track;
                char line[256];
                if (position == current_track_index + 1) {
                    snprintf(line, sizeof(line), ">> %d. %s - %s [PLAYING]\n", 
                            position, t->title, t->artist ? t->artist : "Unknown");
                } else {
                    snprintf(line, sizeof(line), "%d. %s - %s\n", 
                            position, t->title, t->artist ? t->artist : "Unknown");
                }
                strcat(list_text, line);
                node = node->next;
                position++;
            }
            char size_info[64];
            snprintf(size_info, sizeof(size_info), "\nTotal: %d tracks in list\n", current_list->size);
            strcat(list_text, size_info);
        } else {
            strcat(list_text, "No tracks in current playlist.\n");
        }
        gtk_text_buffer_set_text(list_buffer, list_text, -1);
    }
    
    // Update Statistics tab
    if (stats_buffer) {
        char stats_text[2048] = "DATABASE STATISTICS\n";
        strcat(stats_text, "======================\n\n");
        
        char line[256];
        snprintf(line, sizeof(line), "Total Tracks: %d\n", all_tracks ? all_tracks->size : 0);
        strcat(stats_text, line);
        
        LinkedList *playlists = db_get_all_playlists(db);
        snprintf(line, sizeof(line), "Total Playlists: %d\n", playlists ? playlists->size : 0);
        strcat(stats_text, line);
        if (playlists) free_playlist_list(playlists);
        
        snprintf(line, sizeof(line), "Recently Played (Stack): %d\n", 
                recently_played_stack ? recently_played_stack->size : 0);
        strcat(stats_text, line);
        
        snprintf(line, sizeof(line), "Upcoming Queue: %d\n", 
                upcoming_queue ? upcoming_queue->size : 0);
        strcat(stats_text, line);
        
        strcat(stats_text, "\n--- Data Structure Info ---\n");
        strcat(stats_text, "Stack: LIFO (Last In First Out)\n");
        strcat(stats_text, "Queue: FIFO (First In First Out)\n");
        strcat(stats_text, "LinkedList: Sequential traversal\n");
        
        strcat(stats_text, "\n--- Refresh ---\n");
        strcat(stats_text, "Press Cmd+R or click Refresh button to update\n");
        
        gtk_text_buffer_set_text(stats_buffer, stats_text, -1);
    }
}

// Refresh button callback
static void on_refresh_admin_clicked(GtkButton *button, gpointer user_data) {
    refresh_admin_panel_data();
}

// Admin window close callback
static void on_admin_window_destroy(GtkWidget *widget, gpointer user_data) {
    admin_window = NULL;
    stack_buffer = NULL;
    queue_buffer = NULL;
    list_buffer = NULL;
    stats_buffer = NULL;
}

// --- Admin Panel: Data Structure Visualization Window ---
static void show_admin_panel(GtkButton *button, gpointer user_data) {
    // If window already exists, just show it and refresh
    if (admin_window) {
        gtk_window_present(GTK_WINDOW(admin_window));
        refresh_admin_panel_data();
        return;
    }
    
    admin_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(admin_window), "Admin Panel - Data Structures Visualization");
    gtk_window_set_default_size(GTK_WINDOW(admin_window), 800, 600);
    g_signal_connect(admin_window, "destroy", G_CALLBACK(on_admin_window_destroy), NULL);
    
    GtkWidget *notebook = gtk_notebook_new();
    gtk_container_add(GTK_CONTAINER(admin_window), notebook);
    
    // Tab 1: Stack - Recently Played
    GtkWidget *stack_scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *stack_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(stack_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(stack_view), GTK_WRAP_WORD);
    gtk_container_add(GTK_CONTAINER(stack_scroll), stack_view);
    
    stack_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(stack_view));
    char stack_text[4096] = "STACK - Recently Played Songs (LIFO)\n";
    strcat(stack_text, "=========================================\n\n");
    
    if (recently_played_stack && recently_played_stack->size > 0) {
        StackNode *node = recently_played_stack->top;
        int position = 1;
        while (node) {
            Track *t = node->track;
            char line[256];
            snprintf(line, sizeof(line), "%d. %s - %s\n", 
                    position++, t->title, t->artist ? t->artist : "Unknown");
            strcat(stack_text, line);
            node = node->next;
        }
        char size_info[64];
        snprintf(size_info, sizeof(size_info), "\nTotal: %d songs in stack\n", recently_played_stack->size);
        strcat(stack_text, size_info);
    } else {
        strcat(stack_text, "No songs played yet.\n");
    }
    gtk_text_buffer_set_text(stack_buffer, stack_text, -1);
    
    GtkWidget *stack_label = gtk_label_new("Stack (Recently Played)");
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), stack_scroll, stack_label);
    
    // Tab 2: Queue - Upcoming Songs
    GtkWidget *queue_scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *queue_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(queue_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(queue_view), GTK_WRAP_WORD);
    gtk_container_add(GTK_CONTAINER(queue_scroll), queue_view);
    
    queue_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(queue_view));
    char queue_text[4096] = "QUEUE - Upcoming Songs (FIFO)\n";
    strcat(queue_text, "=====================================\n\n");
    
    if (upcoming_queue && upcoming_queue->size > 0) {
        QNode *node = upcoming_queue->front;
        int position = 1;
        while (node) {
            Track *t = node->track;
            char line[256];
            snprintf(line, sizeof(line), "%d. %s - %s\n", 
                    position++, t->title, t->artist ? t->artist : "Unknown");
            strcat(queue_text, line);
            node = node->next;
        }
        char size_info[64];
        snprintf(size_info, sizeof(size_info), "\nTotal: %d songs in queue\n", upcoming_queue->size);
        strcat(queue_text, size_info);
    } else {
        strcat(queue_text, "No upcoming songs in queue.\n");
    }
    gtk_text_buffer_set_text(queue_buffer, queue_text, -1);
    
    GtkWidget *queue_label = gtk_label_new("Queue (Upcoming)");
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), queue_scroll, queue_label);
    
    // Tab 3: LinkedList - Current Playlist
    GtkWidget *list_scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *list_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(list_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(list_view), GTK_WRAP_WORD);
    gtk_container_add(GTK_CONTAINER(list_scroll), list_view);
    
    list_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(list_view));
    char list_text[4096] = "LINKED LIST - Current Playlist Traversal\n";
    strcat(list_text, "============================================\n\n");
    
    LinkedList *current_list = (current_playlist_id == -1) ? all_tracks : current_playlist_tracks;
    if (current_list && current_list->size > 0) {
        LLNode *node = current_list->head;
        int position = 1;
        while (node) {
            Track *t = node->track;
            char line[256];
            if (position == current_track_index + 1) {
                snprintf(line, sizeof(line), ">> %d. %s - %s [PLAYING]\n", 
                        position, t->title, t->artist ? t->artist : "Unknown");
            } else {
                snprintf(line, sizeof(line), "%d. %s - %s\n", 
                        position, t->title, t->artist ? t->artist : "Unknown");
            }
            strcat(list_text, line);
            node = node->next;
            position++;
        }
        char size_info[64];
        snprintf(size_info, sizeof(size_info), "\nTotal: %d tracks in list\n", current_list->size);
        strcat(list_text, size_info);
    } else {
        strcat(list_text, "No tracks in current playlist.\n");
    }
    gtk_text_buffer_set_text(list_buffer, list_text, -1);
    
    GtkWidget *list_label = gtk_label_new("LinkedList (Playlist)");
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), list_scroll, list_label);
    
    // Tab 4: Database Statistics
    GtkWidget *stats_scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *stats_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(stats_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(stats_view), GTK_WRAP_WORD);
    gtk_container_add(GTK_CONTAINER(stats_scroll), stats_view);
    
    stats_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(stats_view));
    char stats_text[2048] = "DATABASE STATISTICS\n";
    strcat(stats_text, "======================\n\n");
    
    char line[256];
    snprintf(line, sizeof(line), "Total Tracks: %d\n", all_tracks ? all_tracks->size : 0);
    strcat(stats_text, line);
    
    LinkedList *playlists = db_get_all_playlists(db);
    snprintf(line, sizeof(line), "Total Playlists: %d\n", playlists ? playlists->size : 0);
    strcat(stats_text, line);
    if (playlists) free_playlist_list(playlists);
    
    snprintf(line, sizeof(line), "Recently Played (Stack): %d\n", 
            recently_played_stack ? recently_played_stack->size : 0);
    strcat(stats_text, line);
    
    snprintf(line, sizeof(line), "Upcoming Queue: %d\n", 
            upcoming_queue ? upcoming_queue->size : 0);
    strcat(stats_text, line);
    
    strcat(stats_text, "\n--- Data Structure Info ---\n");
    strcat(stats_text, "Stack: LIFO (Last In First Out)\n");
    strcat(stats_text, "Queue: FIFO (First In First Out)\n");
    strcat(stats_text, "LinkedList: Sequential traversal\n");
    
    strcat(stats_text, "\n--- Refresh ---\n");
    strcat(stats_text, "Press Cmd+R or click Refresh button to update\n");
    
    gtk_text_buffer_set_text(stats_buffer, stats_text, -1);
    
    GtkWidget *stats_label = gtk_label_new("Statistics");
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), stats_scroll, stats_label);
    
    // Add refresh button at the bottom
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(admin_window), main_box);
    gtk_box_pack_start(GTK_BOX(main_box), notebook, TRUE, TRUE, 0);
    
    GtkWidget *refresh_btn = gtk_button_new_with_label("Refresh Data (Cmd+R)");
    g_signal_connect(refresh_btn, "clicked", G_CALLBACK(on_refresh_admin_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(main_box), refresh_btn, FALSE, FALSE, 5);
    
    // Add keyboard shortcut for Cmd+R
    GtkAccelGroup *accel_group = gtk_accel_group_new();
    gtk_window_add_accel_group(GTK_WINDOW(admin_window), accel_group);
    gtk_widget_add_accelerator(refresh_btn, "clicked", accel_group, 
                               GDK_KEY_r, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE);
    
    gtk_widget_show_all(admin_window);
}

// --- Admin Login Dialog ---
static void on_admin_login_clicked(GtkButton *button, gpointer user_data) {
    if (is_admin_logged_in && current_user && current_user->is_admin) {
        show_admin_panel(button, user_data);
        return;
    }
    
    // Use regular login dialog, but check for admin
    if (!is_logged_in) {
        show_login_dialog(NULL, NULL);
        // After login, check if admin
        if (is_logged_in && current_user && current_user->is_admin) {
            show_admin_panel(button, user_data);
        } else if (is_logged_in && current_user && !current_user->is_admin) {
            GtkWidget *error_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                           GTK_DIALOG_MODAL,
                                                           GTK_MESSAGE_ERROR,
                                                           GTK_BUTTONS_OK,
                                                           "Admin access required!");
            gtk_dialog_run(GTK_DIALOG(error_msg));
            gtk_widget_destroy(error_msg);
        }
    } else if (current_user && current_user->is_admin) {
        show_admin_panel(button, user_data);
    } else {
        GtkWidget *error_msg = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                                       GTK_DIALOG_MODAL,
                                                       GTK_MESSAGE_ERROR,
                                                       GTK_BUTTONS_OK,
                                                       "Admin access required! Please login as admin.");
        gtk_dialog_run(GTK_DIALOG(error_msg));
        gtk_widget_destroy(error_msg);
    }
}

int gui_start(int argc, char **argv) {
    gtk_init(&argc, &argv);
    
    // Initialize database
    if (db_init("datatune.db", &db) != 0) {
        fprintf(stderr, "Failed to open database\n");
        return 1;
    }
    
    // Load all tracks
    all_tracks = db_get_all_tracks(db);
    if (!all_tracks || all_tracks->size == 0) {
        fprintf(stderr, "No tracks found in database\n");
    }
    
    // Initialize data structures for admin visualization
    recently_played_stack = stack_create();
    upcoming_queue = q_create();
    
    // Pre-populate queue with all tracks for demonstration
    if (all_tracks) {
        for (int i = 0; i < all_tracks->size; i++) {
            Track *t = ll_get(all_tracks, i);
            if (t) {
                Track *track_copy = malloc(sizeof(Track));
                track_copy->id = t->id;
                track_copy->title = strdup(t->title);
                track_copy->artist = t->artist ? strdup(t->artist) : NULL;
                track_copy->filename = strdup(t->filename);
                track_copy->play_count = t->play_count;
                track_copy->album_art = t->album_art ? strdup(t->album_art) : NULL;
                q_enqueue(upcoming_queue, track_copy);
            }
        }
    }

    main_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(main_window), "DataTune - Music Management System");
    gtk_window_set_default_size(GTK_WINDOW(main_window), 1200, 800);
    gtk_window_set_resizable(GTK_WINDOW(main_window), TRUE);
    g_signal_connect(main_window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    // Professional, formal styling
    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider,
        "* { background: #f5f5f5; color: #333333; font-family: 'Helvetica Neue', 'Arial', sans-serif; }"
        "window { background: #f5f5f5; }"
        "window#login_screen { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); }"
        "frame { background: #ffffff; border: 1px solid #d0d0d0; border-radius: 4px; }"
        "frame > label { color: #555555; font-weight: bold; font-size: 13px; margin: 8px; }"
        "treeview { background: #ffffff; color: #333333; border: 1px solid #d0d0d0; }"
        "treeview row { background: #ffffff; color: #333333; }"
        "treeview row:hover { background: #f0f0f0; }"
        "treeview:selected { background: #4a90e2; color: #ffffff; }"
        "treeview:selected:hover { background: #357abd; }"
        "button { background: #4a90e2; color: #ffffff; border-radius: 4px; padding: 10px 18px; margin: 4px; border: none; font-weight: 500; font-size: 13px; }"
        "button:hover { background: #357abd; }"
        "button:active { background: #2a6ba0; }"
        "#login_button { background: #28a745; font-size: 14px; padding: 12px 24px; }"
        "#login_button:hover { background: #218838; }"
        "#register_button { background: #17a2b8; font-size: 14px; padding: 12px 24px; }"
        "#register_button:hover { background: #138496; }"
        "scale { background: #e0e0e0; color: #333333; }"
        "scale slider { background: #4a90e2; border-radius: 50%; min-width: 18px; min-height: 18px; }"
        "scale trough { background: #d0d0d0; border-radius: 4px; }"
        "combobox { background: #ffffff; color: #333333; border: 1px solid #d0d0d0; border-radius: 4px; padding: 8px; }"
        "entry { background: #ffffff; color: #333333; border: 1px solid #d0d0d0; border-radius: 4px; padding: 10px 14px; font-size: 13px; }"
        "entry:focus { border-color: #4a90e2; box-shadow: 0 0 0 2px rgba(74, 144, 226, 0.2); }"
        "label { color: #555555; font-weight: 500; }"
        "#user_label { color: #4a90e2; font-weight: 600; font-size: 14px; }"
        "scrolledwindow { background: #ffffff; border: 1px solid #d0d0d0; }"
        "textview { background: #ffffff; color: #333333; font-family: 'Courier New', monospace; }"
        "notebook tab { background: #e8e8e8; color: #555555; }"
        "notebook tab:checked { background: #4a90e2; color: #ffffff; }"
        "#sidebar { background: #ffffff; border-right: 2px solid #e0e0e0; }"
        "#sidebar label { color: #555555; font-size: 12px; font-weight: 500; }"
        "#sidebar button { background: #f8f8f8; border: 1px solid #d0d0d0; border-radius: 4px; padding: 8px 12px; font-size: 12px; }"
        "#sidebar button:hover { background: #e8e8e8; }"
        "#login_screen { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); }"
        "#login_box { background: #ffffff; border-radius: 8px; padding: 40px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }"
        "#app_title { color: #333333; font-weight: bold; }"
        "#subtitle_label { color: #666666; }",
        -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

    // Create main container - this holds both login and main content
    GtkWidget *main_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_set_border_width(GTK_CONTAINER(main_container), 0);
    gtk_container_add(GTK_CONTAINER(main_window), main_container);

    // Create login screen (shown first) - ONLY visible when not logged in
    login_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_name(login_container, "login_screen");
    gtk_widget_set_vexpand(login_container, TRUE);
    gtk_widget_set_hexpand(login_container, TRUE);
    gtk_widget_set_visible(login_container, TRUE); // Visible by default
    
    GtkWidget *login_center = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_halign(login_center, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(login_center, GTK_ALIGN_CENTER);
    gtk_widget_set_name(login_center, "login_box");
    gtk_widget_set_size_request(login_center, 400, -1);
    
    GtkWidget *app_title = gtk_label_new("DataTune");
    gtk_widget_set_name(app_title, "app_title");
    PangoAttrList *attrs = pango_attr_list_new();
    PangoAttribute *size = pango_attr_size_new(36 * PANGO_SCALE);
    pango_attr_list_insert(attrs, size);
    gtk_label_set_attributes(GTK_LABEL(app_title), attrs);
    gtk_label_set_markup(GTK_LABEL(app_title), "<b>DataTune</b>");
    gtk_widget_set_margin_bottom(app_title, 10);
    
    GtkWidget *subtitle = gtk_label_new("Music Management System");
    gtk_widget_set_margin_bottom(subtitle, 30);
    gtk_widget_set_name(subtitle, "subtitle_label");
    
    GtkWidget *login_btn_main = gtk_button_new_with_label("Login");
    gtk_widget_set_name(login_btn_main, "login_button");
    gtk_widget_set_size_request(login_btn_main, 200, 45);
    g_signal_connect(login_btn_main, "clicked", G_CALLBACK(show_login_dialog), NULL);
    
    GtkWidget *register_btn_main = gtk_button_new_with_label("Create Account");
    gtk_widget_set_name(register_btn_main, "register_button");
    gtk_widget_set_size_request(register_btn_main, 200, 45);
    g_signal_connect(register_btn_main, "clicked", G_CALLBACK(show_register_dialog), NULL);
    
    // Pack widgets into login_center
    gtk_box_pack_start(GTK_BOX(login_center), app_title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(login_center), subtitle, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(login_center), login_btn_main, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(login_center), register_btn_main, FALSE, FALSE, 10);
    
    // Make sure all login_center children are visible
    gtk_widget_set_visible(login_center, TRUE);
    gtk_widget_show_all(login_center);
    
    // Pack login_center into login_container
    gtk_box_pack_start(GTK_BOX(login_container), login_center, TRUE, TRUE, 0);
    
    // Pack login_container into main_container
    gtk_box_pack_start(GTK_BOX(main_container), login_container, TRUE, TRUE, 0);
    
    // Ensure login container and all its children are visible
    gtk_widget_set_visible(login_container, TRUE);
    gtk_widget_show_all(login_container);

    // Create main content container (hidden until login) - NOT visible by default
    main_content_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_visible(main_content_container, FALSE);
    gtk_widget_hide(main_content_container); // Explicitly hide
    
    // Header with user info
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_margin_start(header, 15);
    gtk_widget_set_margin_end(header, 15);
    gtk_widget_set_margin_top(header, 10);
    gtk_widget_set_margin_bottom(header, 10);
    
    GtkWidget *app_title_header = gtk_label_new("DataTune - Music Management System");
    PangoAttrList *header_attrs = pango_attr_list_new();
    PangoAttribute *header_size = pango_attr_size_new(20 * PANGO_SCALE);
    pango_attr_list_insert(header_attrs, header_size);
    gtk_label_set_attributes(GTK_LABEL(app_title_header), header_attrs);
    gtk_widget_set_hexpand(app_title_header, TRUE);
    gtk_widget_set_halign(app_title_header, GTK_ALIGN_START);
    
    user_name_label = gtk_label_new("Not logged in");
    gtk_widget_set_name(user_name_label, "user_label");
    gtk_widget_set_halign(user_name_label, GTK_ALIGN_END);

    theme_toggle_button = gtk_toggle_button_new_with_label("🌙 Dark Theme");
    gtk_widget_set_size_request(theme_toggle_button, 130, 35);
    g_signal_connect(theme_toggle_button, "toggled", G_CALLBACK(on_theme_toggle), NULL);
    sync_theme_toggle_button();
    
    GtkWidget *logout_btn_header = gtk_button_new_with_label("Logout");
    gtk_widget_set_size_request(logout_btn_header, 80, 35);
    g_signal_connect(logout_btn_header, "clicked", G_CALLBACK(on_user_logout), NULL);
    
    gtk_box_pack_start(GTK_BOX(header), app_title_header, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(header), logout_btn_header, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(header), theme_toggle_button, FALSE, FALSE, 10);
    gtk_box_pack_end(GTK_BOX(header), user_name_label, FALSE, FALSE, 10);
    
    gtk_box_pack_start(GTK_BOX(main_content_container), header, FALSE, FALSE, 0);

    // Create main grid layout for better responsive design
    GtkWidget *main_grid = gtk_grid_new();
    if (!main_grid) {
        fprintf(stderr, "Failed to create main grid\n");
        return 1;
    }
    gtk_grid_set_row_spacing(GTK_GRID(main_grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(main_grid), 10);
    gtk_widget_set_margin_start(main_grid, 15);
    gtk_widget_set_margin_end(main_grid, 15);
    gtk_widget_set_margin_top(main_grid, 10);
    gtk_widget_set_margin_bottom(main_grid, 15);
    gtk_box_pack_start(GTK_BOX(main_content_container), main_grid, TRUE, TRUE, 0);

    // Left sidebar
    GtkWidget *left_sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    if (left_sidebar) {
        gtk_widget_set_size_request(left_sidebar, 250, -1);
        gtk_widget_set_margin_end(left_sidebar, 10);
        gtk_widget_set_name(left_sidebar, "sidebar");

        // Sidebar title
        GtkWidget *sidebar_title = gtk_label_new("Library");
        if (sidebar_title) {
            gtk_widget_set_halign(sidebar_title, GTK_ALIGN_START);
            gtk_widget_set_margin_bottom(sidebar_title, 10);
            gtk_box_pack_start(GTK_BOX(left_sidebar), sidebar_title, FALSE, FALSE, 0);
        }

        // Playlist selection in sidebar
        GtkWidget *sidebar_playlist_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
        if (sidebar_playlist_box) {
            GtkWidget *playlist_label = gtk_label_new("Playlists:");
            if (playlist_label) {
                gtk_widget_set_halign(playlist_label, GTK_ALIGN_START);
                gtk_widget_set_margin_bottom(playlist_label, 5);
                gtk_box_pack_start(GTK_BOX(sidebar_playlist_box), playlist_label, FALSE, FALSE, 0);
            }

            GtkListStore *playlist_store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_INT, G_TYPE_BOOLEAN);
            playlist_combo = gtk_combo_box_new_with_model(GTK_TREE_MODEL(playlist_store));
            g_object_unref(playlist_store);

            GtkCellRenderer *playlist_renderer = gtk_cell_renderer_text_new();
            gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(playlist_combo), playlist_renderer, TRUE);
            gtk_cell_layout_set_attributes(GTK_CELL_LAYOUT(playlist_combo), playlist_renderer, "text", 0, NULL);

            gtk_widget_set_hexpand(playlist_combo, TRUE);
            gtk_box_pack_start(GTK_BOX(sidebar_playlist_box), playlist_combo, FALSE, FALSE, 0);

            g_signal_connect(playlist_combo, "changed", G_CALLBACK(on_playlist_changed), NULL);

            // Playlist management buttons
            GtkWidget *playlist_buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
            if (playlist_buttons) {
                GtkWidget *new_playlist_btn = gtk_button_new_with_label("New");
                if (new_playlist_btn) {
                    gtk_widget_set_size_request(new_playlist_btn, 80, 30);
                    g_signal_connect(new_playlist_btn, "clicked", G_CALLBACK(on_new_playlist_clicked), NULL);
                    gtk_box_pack_start(GTK_BOX(playlist_buttons), new_playlist_btn, TRUE, TRUE, 0);
                }

                GtkWidget *add_to_playlist_btn = gtk_button_new_with_label("Add Track");
                if (add_to_playlist_btn) {
                    gtk_widget_set_size_request(add_to_playlist_btn, 100, 30);
                    g_signal_connect(add_to_playlist_btn, "clicked", G_CALLBACK(on_add_to_playlist_clicked), NULL);
                    gtk_box_pack_start(GTK_BOX(playlist_buttons), add_to_playlist_btn, TRUE, TRUE, 0);
                }

                gtk_box_pack_start(GTK_BOX(sidebar_playlist_box), playlist_buttons, FALSE, FALSE, 0);
            }

            gtk_box_pack_start(GTK_BOX(left_sidebar), sidebar_playlist_box, FALSE, FALSE, 0);
        }

        // Online Users Panel (only shown when logged in)
        GtkWidget *online_section = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
        if (online_section) {
            GtkWidget *online_label = gtk_label_new("Online Users:");
            if (online_label) {
                gtk_widget_set_halign(online_label, GTK_ALIGN_START);
                gtk_widget_set_margin_bottom(online_label, 5);
                gtk_box_pack_start(GTK_BOX(online_section), online_label, FALSE, FALSE, 0);
            }
            
            // Create scrolled window for online users list
            GtkWidget *online_scroll = gtk_scrolled_window_new(NULL, NULL);
            gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(online_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
            gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(online_scroll), 150);
            
            // Create list store for online users
            GtkListStore *online_store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT);
            online_users_list = gtk_tree_view_new_with_model(GTK_TREE_MODEL(online_store));
            gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(online_users_list), FALSE);
            
            // User name column
            GtkCellRenderer *user_renderer = gtk_cell_renderer_text_new();
            GtkTreeViewColumn *user_column = gtk_tree_view_column_new_with_attributes("User", user_renderer, "text", 0, NULL);
            gtk_tree_view_append_column(GTK_TREE_VIEW(online_users_list), user_column);
            
            gtk_container_add(GTK_CONTAINER(online_scroll), online_users_list);
            gtk_box_pack_start(GTK_BOX(online_section), online_scroll, TRUE, TRUE, 0);
            
            // Add Friend button
            GtkWidget *add_friend_btn = gtk_button_new_with_label("Add Friend");
            if (add_friend_btn) {
                gtk_widget_set_size_request(add_friend_btn, 120, 30);
                g_signal_connect(add_friend_btn, "clicked", G_CALLBACK(on_add_friend_clicked), NULL);
                gtk_box_pack_start(GTK_BOX(online_section), add_friend_btn, FALSE, FALSE, 0);
            }
            
            // Friends button
            GtkWidget *friends_btn = gtk_button_new_with_label("My Friends");
            if (friends_btn) {
                gtk_widget_set_size_request(friends_btn, 120, 30);
                g_signal_connect(friends_btn, "clicked", G_CALLBACK(show_friends_panel), NULL);
                gtk_box_pack_start(GTK_BOX(online_section), friends_btn, FALSE, FALSE, 0);
            }
            
            online_users_panel = online_section;
            gtk_box_pack_start(GTK_BOX(left_sidebar), online_section, FALSE, FALSE, 0);
            gtk_widget_set_visible(online_section, FALSE); // Hidden until login
        }

        // Spacer
        GtkWidget *spacer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        if (spacer) {
            gtk_widget_set_vexpand(spacer, TRUE);
            gtk_box_pack_start(GTK_BOX(left_sidebar), spacer, TRUE, TRUE, 0);
        }

        // User account buttons (only shown when logged in)
        GtkWidget *user_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
        if (user_box) {
            GtkWidget *blend_btn = gtk_button_new_with_label("Create Blend Playlist");
            if (blend_btn) {
                gtk_widget_set_size_request(blend_btn, 200, 35);
                g_signal_connect(blend_btn, "clicked", G_CALLBACK(create_blend_playlist_dialog), NULL);
                gtk_box_pack_start(GTK_BOX(user_box), blend_btn, FALSE, FALSE, 0);
            }
            
            // Admin button (only for admins)
            GtkWidget *admin_btn_sidebar = gtk_button_new_with_label("Admin Panel");
            if (admin_btn_sidebar) {
                gtk_widget_set_size_request(admin_btn_sidebar, 200, 35);
                g_signal_connect(admin_btn_sidebar, "clicked", G_CALLBACK(on_admin_login_clicked), NULL);
                gtk_box_pack_start(GTK_BOX(user_box), admin_btn_sidebar, FALSE, FALSE, 0);
            }
            
            gtk_box_pack_end(GTK_BOX(left_sidebar), user_box, FALSE, FALSE, 0);
        }

        gtk_grid_attach(GTK_GRID(main_grid), left_sidebar, 0, 0, 1, 4);
    }

    // Main content area (search, album art, video, controls, track list)
    GtkWidget *main_content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    if (main_content) {
        gtk_widget_set_hexpand(main_content, TRUE);
        gtk_widget_set_vexpand(main_content, TRUE);
        gtk_widget_set_margin_start(main_content, 10);

        // Search section
        GtkWidget *search_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        if (search_box) {
            gtk_widget_set_margin_bottom(search_box, 8);

            GtkWidget *search_label = gtk_label_new("Search:");
            if (search_label) {
                gtk_widget_set_size_request(search_label, 80, -1);
                gtk_box_pack_start(GTK_BOX(search_box), search_label, FALSE, FALSE, 0);
            }

            search_entry = gtk_entry_new();
            if (search_entry) {
                gtk_entry_set_placeholder_text(GTK_ENTRY(search_entry), "Search songs or artists...");
                gtk_widget_set_hexpand(search_entry, TRUE);
                gtk_box_pack_start(GTK_BOX(search_box), search_entry, TRUE, TRUE, 0);
            }

            search_button = gtk_button_new_with_label("Clear");
            if (search_button) {
                gtk_widget_set_size_request(search_button, 100, -1);
                gtk_box_pack_start(GTK_BOX(search_box), search_button, FALSE, FALSE, 0);
            }

            gtk_box_pack_start(GTK_BOX(main_content), search_box, FALSE, FALSE, 0);

            // Connect search functionality
            if (search_entry && search_button) {
                g_signal_connect(search_entry, "changed", G_CALLBACK(on_search_changed), NULL);
                g_signal_connect(search_button, "clicked", G_CALLBACK(on_clear_search_clicked), NULL);
            }
        }

        // Album art and video section (horizontal layout)
        GtkWidget *media_section = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
        if (media_section) {
            gtk_widget_set_margin_bottom(media_section, 10);

            // Left panel (album art and video)
            GtkWidget *left_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
            if (left_panel) {
                gtk_widget_set_size_request(left_panel, 400, -1);

                // Album art - HIDDEN (user doesn't want duplicate images)
                // image_widget = gtk_image_new_from_file("images/song1.jpg");
                // if (image_widget) {
                //     gtk_widget_set_hexpand(image_widget, TRUE);
                //     gtk_widget_set_halign(image_widget, GTK_ALIGN_CENTER);
                //     gtk_widget_set_size_request(image_widget, 350, 250);
                //     gtk_box_pack_start(GTK_BOX(left_panel), image_widget, FALSE, FALSE, 0);
                // }

                // Video widget - now takes full space since album art is hidden
                video_widget = gtk_image_new_from_file("images/song1.jpg");
                if (video_widget) {
                    gtk_widget_set_hexpand(video_widget, TRUE);
                    gtk_widget_set_halign(video_widget, GTK_ALIGN_CENTER);
                    gtk_widget_set_size_request(video_widget, 450, 300); // Larger size since it takes full space now
                    gtk_box_pack_start(GTK_BOX(left_panel), video_widget, FALSE, FALSE, 0);
                }

                gtk_box_pack_start(GTK_BOX(media_section), left_panel, TRUE, TRUE, 0);
            }

            // Right panel (controls and track list)
            GtkWidget *right_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
            if (right_panel) {
                gtk_widget_set_size_request(right_panel, 400, -1);

                // Controls
                GtkWidget *controls = create_controls();
                if (controls) {
                    gtk_box_pack_start(GTK_BOX(right_panel), controls, FALSE, FALSE, 0);
                }

                // Track list with scrolling
                GtkWidget *track_list = create_track_list();
                if (track_list) {
                    gtk_widget_set_vexpand(track_list, TRUE);
                    gtk_box_pack_start(GTK_BOX(right_panel), track_list, TRUE, TRUE, 0);
                }

                gtk_box_pack_start(GTK_BOX(media_section), right_panel, TRUE, TRUE, 0);
            }

            gtk_box_pack_start(GTK_BOX(main_content), media_section, TRUE, TRUE, 0);
        }

        gtk_grid_attach(GTK_GRID(main_grid), main_content, 1, 0, 3, 4);
    }
    
    gtk_box_pack_start(GTK_BOX(main_container), main_content_container, TRUE, TRUE, 0);

    // Don't initialize anything that requires database access or user data
    // Everything will be initialized when user logs in
    
    // Initialize random seed for shuffle
    srand((unsigned int)time(NULL));
    
    // Only start timeline update after login (will be started in show_main_interface)
    // Don't start online users refresh until logged in

    // Show login screen initially - ensure only login is visible
    show_login_screen();
    
    // Make sure login container is visible and main content is hidden
    if (login_container) {
        gtk_widget_set_visible(login_container, TRUE);
        gtk_widget_show_all(login_container);
    }
    if (main_content_container) {
        gtk_widget_set_visible(main_content_container, FALSE);
        gtk_widget_hide(main_content_container);
    }
    
    // Show the window and all its children (but main_content_container is hidden)
    gtk_widget_show_all(main_window);
    
    // Force hide main content again after show_all (show_all might have shown it)
    if (main_content_container) {
        gtk_widget_hide(main_content_container);
    }
    
    gtk_main();
    
    // Cleanup
    stop_video();
    if (all_tracks) ll_destroy(all_tracks);
    if (current_playlist_tracks) ll_destroy(current_playlist_tracks);
    if (filtered_tracks) ll_destroy(filtered_tracks);
    if (shuffled_tracks) ll_destroy(shuffled_tracks);
    if (recently_played_stack) stack_destroy(recently_played_stack);
    if (upcoming_queue) q_destroy(upcoming_queue);
    if (current_user) db_free_user(current_user);
    if (user_prefs) db_free_preferences(user_prefs);
    if (db) db_close(db);
    
    return 0;
}
