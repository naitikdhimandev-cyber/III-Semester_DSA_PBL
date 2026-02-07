// #include <gtk/gtk.h>
// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include "player.h"

// typedef struct {
//     const char *title;
//     const char *filepath;
//     const char *imagepath;
// } Song;

// static Song songs[] = {
//     { "Thodi Si Daaru - AP Dhillon", "songs/song1.mp3", "images/song1.jpg" },
//     { "For A Reason - Karan Aujla", "songs/song2.mp3", "images/song2.jpg" },
//     { "Check It Out - Parmish Verma", "songs/song3.mp3", "images/song3.jpg" }
// };
// static const int NUM_SONGS = sizeof(songs) / sizeof(songs[0]);

// // Global state
// static GtkWidget *image_widget;
// static GtkWidget *time_label_current;
// static GtkWidget *time_label_total;
// static GtkWidget *timeline_slider;
// static GtkWidget *volume_slider;
// static int current_song = -1;
// static int song_duration = 0;
// static int current_position = 0;
// static gboolean is_playing = FALSE;
// static double current_volume = 1.0;

// // Forward declaration
// static void play_song_index(int index);


// static int get_song_duration(const char *filepath) {
//     char cmd[512];
//     snprintf(cmd, sizeof(cmd), "afinfo \"%s\" 2>/dev/null | grep 'estimated duration' | awk '{print int($3)}'", filepath);
//     FILE *fp = popen(cmd, "r");
//     if (!fp) return 0;
//     int duration = 0;
//     fscanf(fp, "%d", &duration);
//     pclose(fp);
//     return duration;
// }


// static void format_time(int seconds, char *buffer) {
//     int min = seconds / 60;
//     int sec = seconds % 60;
//     sprintf(buffer, "%d:%02d", min, sec);
// }

// // --- update timeline every 1 second ---
// static gboolean update_timeline(gpointer data) {
//     if (!is_playing) return TRUE;
//     current_position++;
//     if (current_position >= song_duration) {
//         // Auto-play next song when current song ends
//         int next_index = (current_song + 1) % NUM_SONGS;
//         play_song_index(next_index);
//         return TRUE;
//     }

//     char curbuf[10], totalbuf[10];
//     format_time(current_position, curbuf);
//     format_time(song_duration, totalbuf);

//     gtk_label_set_text(GTK_LABEL(time_label_current), curbuf);
//     gtk_label_set_text(GTK_LABEL(time_label_total), totalbuf);
//     gtk_range_set_value(GTK_RANGE(timeline_slider), (double)current_position);

//     return TRUE; // keep the timer running
// }

// // --- Play song by index ---
// static void play_song_index(int index) {
//     if (index < 0 || index >= NUM_SONGS) return;
//     stop_song();
//     play_song(songs[index].filepath);
//     gtk_image_set_from_file(GTK_IMAGE(image_widget), songs[index].imagepath);
//     current_song = index;
//     current_position = 0;
//     song_duration = get_song_duration(songs[index].filepath);
    
//     // Update slider range to match actual song duration
//     gtk_range_set_range(GTK_RANGE(timeline_slider), 0, (double)song_duration);
//     gtk_range_set_value(GTK_RANGE(timeline_slider), 0);
    
//     is_playing = TRUE;
// }

// // --- Previous Song ---
// static void on_previous_clicked(GtkButton *button, gpointer user_data) {
//     if (current_song == -1) return;
//     int prev_index = (current_song - 1 + NUM_SONGS) % NUM_SONGS;
//     play_song_index(prev_index);
// }

// // --- Next Song ---
// static void on_next_clicked(GtkButton *button, gpointer user_data) {
//     if (current_song == -1) return;
//     int next_index = (current_song + 1) % NUM_SONGS;
//     play_song_index(next_index);
// }

// // --- Playlist activation ---
// static void on_song_selected(GtkTreeView *tree_view, GtkTreePath *path, GtkTreeViewColumn *col, gpointer user_data) {
//     GtkTreeModel *model = gtk_tree_view_get_model(tree_view);
//     GtkTreeIter iter;
//     if (gtk_tree_model_get_iter(model, &iter, path)) {
//         int index;
//         gtk_tree_model_get(model, &iter, 1, &index, -1);
//         play_song_index(index);
//     }
// }

// // --- Playlist UI ---
// static GtkWidget* create_playlist(void) {
//     GtkListStore *store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_INT);
//     GtkWidget *tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
//     gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(tree), FALSE);

//     GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
//     g_object_set(renderer, "foreground", "white", "weight", PANGO_WEIGHT_BOLD, NULL);
//     GtkTreeViewColumn *column = gtk_tree_view_column_new_with_attributes("Title", renderer, "text", 0, NULL);
//     gtk_tree_view_append_column(GTK_TREE_VIEW(tree), column);

//     GtkTreeIter iter;
//     for (int i = 0; i < NUM_SONGS; i++) {
//         gtk_list_store_append(store, &iter);
//         gtk_list_store_set(store, &iter, 0, songs[i].title, 1, i, -1);
//     }

//     GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
//     gtk_container_add(GTK_CONTAINER(scroll), tree);
//     gtk_widget_set_size_request(scroll, -1, 150);

//     g_signal_connect(tree, "row-activated", G_CALLBACK(on_song_selected), NULL);
//     g_object_unref(store);

//     return scroll;
// }

// // --- Play button click handler ---
// static void on_play_clicked(GtkButton *btn, gpointer d) {
//     if (current_song == -1) current_song = 0;
//     play_song_index(current_song);
// }

// // --- Pause button click handler ---
// static void on_pause_clicked(GtkButton *btn, gpointer d) {
//     stop_song();
//     is_playing = FALSE;
// }

// // --- Volume slider change handler ---
// static void on_volume_changed(GtkRange *range, gpointer user_data) {
//     current_volume = gtk_range_get_value(range);
//     set_volume(current_volume);
    
//     // If a song is currently playing, restart it with new volume
//     if (is_playing && current_song >= 0) {
//         int saved_position = current_position;
//         play_song_index(current_song);
//         current_position = saved_position;
//     }
// }

// // --- Control bar with timeline ---
// static GtkWidget* create_controls(void) {
//     GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);

//     // Timeline
//     GtkWidget *timeline_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
//     time_label_current = gtk_label_new("0:00");
//     time_label_total = gtk_label_new("0:00");
//     timeline_slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 300, 1);
//     gtk_range_set_value(GTK_RANGE(timeline_slider), 0);
//     gtk_scale_set_draw_value(GTK_SCALE(timeline_slider), FALSE);
//     gtk_widget_set_sensitive(timeline_slider, FALSE); // Disable manual seeking for now

//     gtk_box_pack_start(GTK_BOX(timeline_box), time_label_current, FALSE, FALSE, 2);
//     gtk_box_pack_start(GTK_BOX(timeline_box), timeline_slider, TRUE, TRUE, 2);
//     gtk_box_pack_start(GTK_BOX(timeline_box), time_label_total, FALSE, FALSE, 2);

//     // Playback control buttons
//     GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);

//     GtkWidget *prev_btn = gtk_button_new_with_label("⏮ Previous");
//     g_signal_connect(prev_btn, "clicked", G_CALLBACK(on_previous_clicked), NULL);

//     GtkWidget *play_btn = gtk_button_new_with_label("▶ Play");
//     g_signal_connect(play_btn, "clicked", G_CALLBACK(on_play_clicked), NULL);

//     GtkWidget *pause_btn = gtk_button_new_with_label("⏸ Pause");
//     g_signal_connect(pause_btn, "clicked", G_CALLBACK(on_pause_clicked), NULL);

//     GtkWidget *next_btn = gtk_button_new_with_label("⏭ Next");
//     g_signal_connect(next_btn, "clicked", G_CALLBACK(on_next_clicked), NULL);

//     gtk_box_pack_start(GTK_BOX(button_box), prev_btn, TRUE, TRUE, 5);
//     gtk_box_pack_start(GTK_BOX(button_box), play_btn, TRUE, TRUE, 5);
//     gtk_box_pack_start(GTK_BOX(button_box), pause_btn, TRUE, TRUE, 5);
//     gtk_box_pack_start(GTK_BOX(button_box), next_btn, TRUE, TRUE, 5);

//     // Volume control
//     GtkWidget *volume_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
//     GtkWidget *volume_label = gtk_label_new("🔊 Volume:");
//     volume_slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.0, 1.0, 0.01);
//     gtk_range_set_value(GTK_RANGE(volume_slider), 1.0);
//     gtk_scale_set_draw_value(GTK_SCALE(volume_slider), TRUE);
//     gtk_scale_set_value_pos(GTK_SCALE(volume_slider), GTK_POS_RIGHT);
//     gtk_widget_set_size_request(volume_slider, 200, -1);
//     g_signal_connect(volume_slider, "value-changed", G_CALLBACK(on_volume_changed), NULL);

//     gtk_box_pack_start(GTK_BOX(volume_box), volume_label, FALSE, FALSE, 5);
//     gtk_box_pack_start(GTK_BOX(volume_box), volume_slider, TRUE, TRUE, 5);

//     gtk_box_pack_start(GTK_BOX(box), timeline_box, FALSE, FALSE, 5);
//     gtk_box_pack_start(GTK_BOX(box), button_box, FALSE, FALSE, 5);
//     gtk_box_pack_start(GTK_BOX(box), volume_box, FALSE, FALSE, 5);

//     return box;
// }

// int gui_start(int argc, char **argv) {
//     gtk_init(&argc, &argv);

//     GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
//     gtk_window_set_title(GTK_WINDOW(window), "🎧 DataTune Player");
//     gtk_window_set_default_size(GTK_WINDOW(window), 500, 600);
//     g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

//     GtkCssProvider *provider = gtk_css_provider_new();
//     gtk_css_provider_load_from_data(provider,
//         "* { background: #1e1e1e; color: white; }"
//         "treeview { background: #2a2a2a; }"
//         "button { background: #444; color: white; border-radius: 10px; padding: 6px; }"
//         "button:hover { background: #666; }",
//         -1, NULL);
//     gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
//         GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

//     GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
//     gtk_container_add(GTK_CONTAINER(window), main_box);

//     GtkWidget *title = gtk_label_new("🎶 DataTune Music Player");
//     gtk_widget_set_halign(title, GTK_ALIGN_CENTER);
//     gtk_box_pack_start(GTK_BOX(main_box), title, FALSE, FALSE, 5);

//     image_widget = gtk_image_new_from_file(songs[0].imagepath);
//     gtk_widget_set_size_request(image_widget, 300, 300);
//     gtk_box_pack_start(GTK_BOX(main_box), image_widget, FALSE, FALSE, 5);

//     GtkWidget *controls = create_controls();
//     gtk_box_pack_start(GTK_BOX(main_box), controls, FALSE, FALSE, 5);

//     GtkWidget *playlist = create_playlist();
//     gtk_box_pack_start(GTK_BOX(main_box), playlist, TRUE, TRUE, 5);

//     g_timeout_add(1000, update_timeline, NULL);

//     gtk_widget_show_all(window);
//     gtk_main();
//     return 0;
// }
