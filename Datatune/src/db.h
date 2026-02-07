#ifndef DB_H
#define DB_H

#include "ds_linkedlist.h"
#include <sqlite3.h>

typedef struct Playlist {
    int id;
    char *name;
    int user_id;
    int is_blend;
} Playlist;

typedef struct User {
    int id;
    char *username;
    char *email;
    int is_admin;
    int is_online;
    char *display_name;
    char *bio;
    char *avatar_path;
} User;

typedef struct Friendship {
    int id;
    int user1_id;
    int user2_id;
    char *status; // 'pending', 'accepted', 'blocked'
    int requested_by;
} Friendship;

typedef struct UserPreferences {
    int user_id;
    int shuffle_enabled;
    int repeat_mode; // 0=none, 1=one, 2=all
    double crossfade_duration; // seconds, 0 = disabled
} UserPreferences;

typedef struct BlendPlaylist {
    int id;
    char *name;
    int created_by;
    LinkedList *contributors; // List of user IDs
} BlendPlaylist;

int db_init(const char *filename, sqlite3 **db);
int db_close(sqlite3 *db);
int db_apply_schema(sqlite3 *db);

/* Track operations */
int db_insert_track(sqlite3 *db, Track *t);
Track* db_get_track_by_id(sqlite3 *db, int id);
LinkedList* db_get_all_tracks(sqlite3 *db);
int db_increment_playcount(sqlite3 *db, int track_id);

/* Playlist operations */
int db_create_playlist(sqlite3 *db, const char *name);
int db_create_user_playlist(sqlite3 *db, const char *name, int user_id);
Playlist* db_get_playlist_by_id(sqlite3 *db, int id);
LinkedList* db_get_all_playlists(sqlite3 *db);
int db_delete_playlist(sqlite3 *db, int playlist_id);

/* Playlist-Track operations */
int db_add_track_to_playlist(sqlite3 *db, int playlist_id, int track_id, int position);
int db_remove_track_from_playlist(sqlite3 *db, int playlist_id, int track_id);
LinkedList* db_get_playlist_tracks(sqlite3 *db, int playlist_id);
LinkedList* db_get_user_playlists(sqlite3 *db, int user_id);

/* User operations */
int db_register_user(sqlite3 *db, const char *username, const char *password, const char *email);
User* db_authenticate_user(sqlite3 *db, const char *username, const char *password);
User* db_get_user_by_id(sqlite3 *db, int user_id);
int db_update_user_password(sqlite3 *db, int user_id, const char *new_password);
void db_free_user(User *user);

/* User Preferences operations */
int db_save_user_preferences(sqlite3 *db, UserPreferences *prefs);
UserPreferences* db_get_user_preferences(sqlite3 *db, int user_id);
int db_create_default_preferences(sqlite3 *db, int user_id);
void db_free_preferences(UserPreferences *prefs);

/* Blend Playlist operations */
int db_create_blend_playlist(sqlite3 *db, const char *name, int created_by);
int db_add_contributor_to_blend(sqlite3 *db, int blend_id, int user_id);
int db_add_track_to_blend(sqlite3 *db, int blend_id, int track_id, int position, int added_by);
LinkedList* db_get_user_blend_playlists(sqlite3 *db, int user_id);
LinkedList* db_get_blend_tracks(sqlite3 *db, int blend_id);
int db_delete_blend_playlist(sqlite3 *db, int blend_id);

/* Friend operations */
int db_send_friend_request(sqlite3 *db, int from_user_id, int to_user_id);
int db_accept_friend_request(sqlite3 *db, int friendship_id);
int db_reject_friend_request(sqlite3 *db, int friendship_id);
int db_remove_friend(sqlite3 *db, int user1_id, int user2_id);
LinkedList* db_get_friends(sqlite3 *db, int user_id);
LinkedList* db_get_pending_requests(sqlite3 *db, int user_id);
Friendship* db_get_friendship(sqlite3 *db, int user1_id, int user2_id);
void db_free_friendship(Friendship *f);

/* Online status operations */
int db_update_user_online_status(sqlite3 *db, int user_id, int is_online);
LinkedList* db_get_online_users(sqlite3 *db, int exclude_user_id);
int db_get_user_online_status(sqlite3 *db, int user_id);

/* User Profile operations */
int db_create_user_profile(sqlite3 *db, int user_id);
int db_update_user_profile(sqlite3 *db, int user_id, const char *display_name, const char *bio, const char *avatar_path);
User* db_get_user_with_profile(sqlite3 *db, int user_id);
LinkedList* db_search_users(sqlite3 *db, const char *query, int exclude_user_id);

#endif // DB_H
