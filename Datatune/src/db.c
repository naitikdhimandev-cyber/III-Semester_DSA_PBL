#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "db.h"

// Simple hash function for passwords (djb2 algorithm)
static unsigned long hash_password(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    return hash;
}

// Convert hash to string
static void hash_to_string(unsigned long hash, char *buffer, size_t size) {
    snprintf(buffer, size, "%lu", hash);
}

int db_init(const char *filename, sqlite3 **db) {
    int rc = sqlite3_open(filename, db);
    if (rc) {
        fprintf(stderr, "Can't open DB: %s\n", sqlite3_errmsg(*db));
        return rc;
    }
    // Apply schema
    db_apply_schema(*db);
    return 0;
}

int db_apply_schema(sqlite3 *db) {
    // First, migrate existing database if needed
    // Check if users table exists and has old schema
    const char *check_users = "PRAGMA table_info(users);";
    sqlite3_stmt *check_stmt;
    int has_password_hash = 0;
    int has_email = 0;
    int has_created_at = 0;
    
    if (sqlite3_prepare_v2(db, check_users, -1, &check_stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(check_stmt) == SQLITE_ROW) {
            const char *col_name = (const char*)sqlite3_column_text(check_stmt, 1);
            if (col_name && strcmp(col_name, "password_hash") == 0) {
                has_password_hash = 1;
            }
            if (col_name && strcmp(col_name, "email") == 0) {
                has_email = 1;
            }
            if (col_name && strcmp(col_name, "created_at") == 0) {
                has_created_at = 1;
            }
        }
        sqlite3_finalize(check_stmt);
    }
    
    // Migrate users table if needed
    if (!has_password_hash) {
        // Old schema detected - need to migrate
        fprintf(stderr, "Migrating users table to new schema...\n");
        
        // Create new users table with correct schema
        sqlite3_exec(db, 
            "CREATE TABLE IF NOT EXISTS users_new ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "username TEXT UNIQUE NOT NULL, "
            "password_hash TEXT NOT NULL, "
            "email TEXT, "
            "is_admin INTEGER DEFAULT 0, "
            "created_at DATETIME DEFAULT CURRENT_TIMESTAMP);", NULL, NULL, NULL);
        
        // Copy existing data if users table exists
        sqlite3_exec(db, 
            "INSERT INTO users_new (id, username, password_hash, email, is_admin) "
            "SELECT id, username, '', '', is_admin FROM users;", NULL, NULL, NULL);
        
        // Drop old table and rename new one
        sqlite3_exec(db, "DROP TABLE IF EXISTS users;", NULL, NULL, NULL);
        sqlite3_exec(db, "ALTER TABLE users_new RENAME TO users;", NULL, NULL, NULL);
        
        fprintf(stderr, "Users table migration complete.\n");
    } else if (!has_email || !has_created_at) {
        // Add missing columns
        sqlite3_exec(db, "ALTER TABLE users ADD COLUMN email TEXT;", NULL, NULL, NULL);
        sqlite3_exec(db, "ALTER TABLE users ADD COLUMN created_at DATETIME DEFAULT CURRENT_TIMESTAMP;", NULL, NULL, NULL);
    }
    
    FILE *schema_file = fopen("schema.sql", "r");
    if (!schema_file) {
        fprintf(stderr, "Warning: Could not open schema.sql, using default schema\n");
        // Apply basic schema inline
        // Note: We continue here, don't return early
        const char *basic_schema = 
            "CREATE TABLE IF NOT EXISTS tracks (id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, artist TEXT, filename TEXT NOT NULL, play_count INTEGER DEFAULT 0, album_art TEXT);"
            "CREATE TABLE IF NOT EXISTS playlists (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL);"
            "CREATE TABLE IF NOT EXISTS playlist_tracks (playlist_id INTEGER, track_id INTEGER, position INTEGER, PRIMARY KEY (playlist_id, track_id), FOREIGN KEY (playlist_id) REFERENCES playlists(id), FOREIGN KEY (track_id) REFERENCES tracks(id));"
            "CREATE TABLE IF NOT EXISTS users (id INTEGER PRIMARY KEY AUTOINCREMENT, username TEXT UNIQUE NOT NULL, password_hash TEXT NOT NULL, email TEXT, is_admin INTEGER DEFAULT 0, created_at DATETIME DEFAULT CURRENT_TIMESTAMP);"
            "CREATE TABLE IF NOT EXISTS user_preferences (user_id INTEGER PRIMARY KEY, shuffle_enabled INTEGER DEFAULT 0, repeat_mode INTEGER DEFAULT 0, crossfade_duration REAL DEFAULT 0.0, FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE);"
            "CREATE TABLE IF NOT EXISTS blend_playlists (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, created_by INTEGER NOT NULL, created_at DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (created_by) REFERENCES users(id));"
            "CREATE TABLE IF NOT EXISTS blend_contributors (blend_id INTEGER, user_id INTEGER, PRIMARY KEY (blend_id, user_id), FOREIGN KEY (blend_id) REFERENCES blend_playlists(id) ON DELETE CASCADE, FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE);"
            "CREATE TABLE IF NOT EXISTS blend_tracks (blend_id INTEGER, track_id INTEGER, position INTEGER, added_by INTEGER, PRIMARY KEY (blend_id, track_id), FOREIGN KEY (blend_id) REFERENCES blend_playlists(id) ON DELETE CASCADE, FOREIGN KEY (track_id) REFERENCES tracks(id), FOREIGN KEY (added_by) REFERENCES users(id));"
            "CREATE TABLE IF NOT EXISTS friendships (id INTEGER PRIMARY KEY AUTOINCREMENT, user1_id INTEGER NOT NULL, user2_id INTEGER NOT NULL, status TEXT DEFAULT 'pending', requested_by INTEGER NOT NULL, created_at DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (user1_id) REFERENCES users(id) ON DELETE CASCADE, FOREIGN KEY (user2_id) REFERENCES users(id) ON DELETE CASCADE, FOREIGN KEY (requested_by) REFERENCES users(id), UNIQUE(user1_id, user2_id), CHECK(user1_id != user2_id));"
            "CREATE TABLE IF NOT EXISTS user_sessions (user_id INTEGER PRIMARY KEY, last_seen DATETIME DEFAULT CURRENT_TIMESTAMP, is_online INTEGER DEFAULT 0, FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE);"
            "CREATE TABLE IF NOT EXISTS user_profiles (user_id INTEGER PRIMARY KEY, display_name TEXT, bio TEXT, avatar_path TEXT, favorite_genre TEXT, FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE);";
        
        char *err_msg = NULL;
        if (sqlite3_exec(db, basic_schema, NULL, NULL, &err_msg) != SQLITE_OK) {
            fprintf(stderr, "Schema error: %s\n", err_msg);
            sqlite3_free(err_msg);
            return -1;
        }
        
        // Try to add columns to existing playlists table if they don't exist (ignore errors)
        sqlite3_exec(db, "ALTER TABLE playlists ADD COLUMN user_id INTEGER DEFAULT NULL;", NULL, NULL, NULL);
        sqlite3_exec(db, "ALTER TABLE playlists ADD COLUMN is_blend INTEGER DEFAULT 0;", NULL, NULL, NULL);
        
        return 0;
    }
    
    char *sql = NULL;
    long length;
    if (fseek(schema_file, 0, SEEK_END) != 0) {
        fclose(schema_file);
        return -1;
    }
    length = ftell(schema_file);
    if (length < 0) {
        fclose(schema_file);
        return -1;
    }
    if (fseek(schema_file, 0, SEEK_SET) != 0) {
        fclose(schema_file);
        return -1;
    }
    sql = malloc(length + 1);
    if (sql) {
        size_t read = fread(sql, 1, length, schema_file);
        if (read == 0 && length > 0) {
            free(sql);
            fclose(schema_file);
            return -1;
        }
        sql[read] = '\0';
        fclose(schema_file);
        
        // Execute the SQL, but ignore errors for ALTER TABLE statements
        char *err_msg = NULL;
        int rc = sqlite3_exec(db, sql, NULL, NULL, &err_msg);
        
        // If there's an error, check if it's just duplicate column (which is OK)
        if (rc != SQLITE_OK && err_msg) {
            // Check if error is about duplicate column - this is OK, ignore it
            if (strstr(err_msg, "duplicate column") == NULL) {
                // Real error, report it
                fprintf(stderr, "Schema error: %s\n", err_msg);
                sqlite3_free(err_msg);
                free(sql);
                return -1;
            }
            // It's just a duplicate column error, ignore it
            sqlite3_free(err_msg);
        }
        
        free(sql);
    } else {
        fclose(schema_file);
        return -1;
    }
    
    // Always ensure social tables exist (even if schema.sql was read)
    sqlite3_exec(db, 
        "CREATE TABLE IF NOT EXISTS friendships ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "user1_id INTEGER NOT NULL, "
        "user2_id INTEGER NOT NULL, "
        "status TEXT DEFAULT 'pending', "
        "requested_by INTEGER NOT NULL, "
        "created_at DATETIME DEFAULT CURRENT_TIMESTAMP, "
        "FOREIGN KEY (user1_id) REFERENCES users(id) ON DELETE CASCADE, "
        "FOREIGN KEY (user2_id) REFERENCES users(id) ON DELETE CASCADE, "
        "FOREIGN KEY (requested_by) REFERENCES users(id), "
        "UNIQUE(user1_id, user2_id), "
        "CHECK(user1_id != user2_id));", NULL, NULL, NULL);
    
    sqlite3_exec(db,
        "CREATE TABLE IF NOT EXISTS user_sessions ("
        "user_id INTEGER PRIMARY KEY, "
        "last_seen DATETIME DEFAULT CURRENT_TIMESTAMP, "
        "is_online INTEGER DEFAULT 0, "
        "FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE);", NULL, NULL, NULL);
    
    sqlite3_exec(db,
        "CREATE TABLE IF NOT EXISTS user_profiles ("
        "user_id INTEGER PRIMARY KEY, "
        "display_name TEXT, "
        "bio TEXT, "
        "avatar_path TEXT, "
        "favorite_genre TEXT, "
        "FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE);", NULL, NULL, NULL);
    
    // Ensure playlists table has new columns
    sqlite3_exec(db, "ALTER TABLE playlists ADD COLUMN user_id INTEGER DEFAULT NULL;", NULL, NULL, NULL);
    sqlite3_exec(db, "ALTER TABLE playlists ADD COLUMN is_blend INTEGER DEFAULT 0;", NULL, NULL, NULL);
    
    return 0;
}

int db_close(sqlite3 *db) {
    return sqlite3_close(db);
}

int db_insert_track(sqlite3 *db, Track *t) {
    const char *sql = "INSERT INTO tracks(title, artist, filename, play_count, album_art) VALUES(?,?,?,?,?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_text(stmt, 1, t->title, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, t->artist? t->artist : "", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, t->filename, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 4, t->play_count);
    sqlite3_bind_text(stmt, 5, t->album_art? t->album_art : "", -1, SQLITE_STATIC);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

Track* db_get_track_by_id(sqlite3 *db, int id) {
    const char *sql = "SELECT id,title,artist,filename,play_count,album_art FROM tracks WHERE id=?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, id);
    Track *t = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        t = malloc(sizeof(Track));
        if (!t) {
            sqlite3_finalize(stmt);
            return NULL;
        }
        t->id = sqlite3_column_int(stmt, 0);
        const char *title = (const char*)sqlite3_column_text(stmt, 1);
        const char *artist = (const char*)sqlite3_column_text(stmt, 2);
        const char *filename = (const char*)sqlite3_column_text(stmt, 3);
        const char *album_art = (const char*)sqlite3_column_text(stmt, 5);
        t->title = title ? strdup(title) : strdup("");
        t->artist = artist ? strdup(artist) : NULL;
        t->filename = filename ? strdup(filename) : strdup("");
        t->play_count = sqlite3_column_int(stmt, 4);
        t->album_art = album_art ? strdup(album_art) : NULL;
    }
    sqlite3_finalize(stmt);
    return t;
}

int db_increment_playcount(sqlite3 *db, int track_id) {
    const char *sql = "UPDATE tracks SET play_count = play_count + 1 WHERE id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, track_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

LinkedList* db_get_all_tracks(sqlite3 *db) {
    const char *sql = "SELECT id,title,artist,filename,play_count,album_art FROM tracks ORDER BY id;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    
    LinkedList *list = ll_create();
    if (!list) {
        sqlite3_finalize(stmt);
        return NULL;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Track *t = malloc(sizeof(Track));
        if (!t) continue; // Skip if allocation fails
        t->id = sqlite3_column_int(stmt, 0);
        const char *title = (const char*)sqlite3_column_text(stmt, 1);
        const char *artist = (const char*)sqlite3_column_text(stmt, 2);
        const char *filename = (const char*)sqlite3_column_text(stmt, 3);
        const char *album_art = (const char*)sqlite3_column_text(stmt, 5);
        t->title = title ? strdup(title) : strdup("");
        t->artist = artist ? strdup(artist) : NULL;
        t->filename = filename ? strdup(filename) : strdup("");
        t->play_count = sqlite3_column_int(stmt, 4);
        t->album_art = album_art ? strdup(album_art) : NULL;
        ll_append(list, t);
    }
    sqlite3_finalize(stmt);
    return list;
}

/* Playlist operations */
int db_create_playlist(sqlite3 *db, const char *name) {
    const char *sql = "INSERT INTO playlists(name, user_id, is_blend) VALUES(?, NULL, 0);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? (int)sqlite3_last_insert_rowid(db) : -1;
}

int db_create_user_playlist(sqlite3 *db, const char *name, int user_id) {
    const char *sql = "INSERT INTO playlists(name, user_id, is_blend) VALUES(?, ?, 0);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, user_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? (int)sqlite3_last_insert_rowid(db) : -1;
}

Playlist* db_get_playlist_by_id(sqlite3 *db, int id) {
    if (!db || id <= 0) return NULL;
    
    const char *sql = "SELECT id, name FROM playlists WHERE id=?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, id);
    Playlist *p = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        p = malloc(sizeof(Playlist));
        if (p) {
            p->id = sqlite3_column_int(stmt, 0);
            const char *name = (const char*)sqlite3_column_text(stmt, 1);
            p->name = name ? strdup(name) : strdup("");
            p->user_id = 0;
            p->is_blend = 0;
        }
    }
    sqlite3_finalize(stmt);
    return p;
}

LinkedList* db_get_all_playlists(sqlite3 *db) {
    if (!db) return NULL;
    
    const char *sql = "SELECT id, name FROM playlists ORDER BY id;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    
    LinkedList *list = ll_create();
    if (!list) {
        sqlite3_finalize(stmt);
        return NULL;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Playlist *p = malloc(sizeof(Playlist));
        if (!p) continue; // Skip if allocation fails
        p->id = sqlite3_column_int(stmt, 0);
        const char *name = (const char*)sqlite3_column_text(stmt, 1);
        p->name = name ? strdup(name) : strdup("");
        p->user_id = 0;
        p->is_blend = 0;
        // Store playlist as Track pointer (we'll cast it properly in GUI)
        ll_append(list, (Track*)p);
    }
    sqlite3_finalize(stmt);
    return list;
}

int db_delete_playlist(sqlite3 *db, int playlist_id) {
    // First delete all playlist_tracks entries
    const char *sql1 = "DELETE FROM playlist_tracks WHERE playlist_id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql1, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, playlist_id);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    // Then delete the playlist
    const char *sql2 = "DELETE FROM playlists WHERE id = ?;";
    if (sqlite3_prepare_v2(db, sql2, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, playlist_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

/* Playlist-Track operations */
int db_add_track_to_playlist(sqlite3 *db, int playlist_id, int track_id, int position) {
    const char *sql = "INSERT OR REPLACE INTO playlist_tracks(playlist_id, track_id, position) VALUES(?,?,?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, playlist_id);
    sqlite3_bind_int(stmt, 2, track_id);
    sqlite3_bind_int(stmt, 3, position);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

int db_remove_track_from_playlist(sqlite3 *db, int playlist_id, int track_id) {
    const char *sql = "DELETE FROM playlist_tracks WHERE playlist_id = ? AND track_id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, playlist_id);
    sqlite3_bind_int(stmt, 2, track_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

LinkedList* db_get_playlist_tracks(sqlite3 *db, int playlist_id) {
    const char *sql = "SELECT t.id, t.title, t.artist, t.filename, t.play_count, t.album_art "
                      "FROM tracks t "
                      "JOIN playlist_tracks pt ON t.id = pt.track_id "
                      "WHERE pt.playlist_id = ? "
                      "ORDER BY pt.position;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, playlist_id);
    
    LinkedList *list = ll_create();
    if (!list) {
        sqlite3_finalize(stmt);
        return NULL;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Track *t = malloc(sizeof(Track));
        if (!t) continue; // Skip if allocation fails
        t->id = sqlite3_column_int(stmt, 0);
        const char *title = (const char*)sqlite3_column_text(stmt, 1);
        const char *artist = (const char*)sqlite3_column_text(stmt, 2);
        const char *filename = (const char*)sqlite3_column_text(stmt, 3);
        const char *album_art = (const char*)sqlite3_column_text(stmt, 5);
        t->title = title ? strdup(title) : strdup("");
        t->artist = artist ? strdup(artist) : NULL;
        t->filename = filename ? strdup(filename) : strdup("");
        t->play_count = sqlite3_column_int(stmt, 4);
        t->album_art = album_art ? strdup(album_art) : NULL;
        ll_append(list, t);
    }
    sqlite3_finalize(stmt);
    return list;
}

LinkedList* db_get_user_playlists(sqlite3 *db, int user_id) {
    if (!db || user_id <= 0) return NULL;
    
    const char *sql =
        "SELECT id, name, user_id, is_blend "
        "FROM playlists "
        "WHERE user_id = ? AND (is_blend = 0 OR is_blend IS NULL) "
        "ORDER BY id;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, user_id);
    
    LinkedList *list = ll_create();
    if (!list) {
        sqlite3_finalize(stmt);
        return NULL;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Playlist *p = malloc(sizeof(Playlist));
        if (!p) continue; // Skip if allocation fails
        p->id = sqlite3_column_int(stmt, 0);
        const char *name = (const char*)sqlite3_column_text(stmt, 1);
        p->name = name ? strdup(name) : strdup("");
        p->user_id = sqlite3_column_int(stmt, 2);
        p->is_blend = sqlite3_column_int(stmt, 3);
        ll_append(list, (Track*)p);
    }
    sqlite3_finalize(stmt);
    return list;
}

/* User operations */
int db_register_user(sqlite3 *db, const char *username, const char *password, const char *email) {
    if (!db || !username || !password) {
        fprintf(stderr, "db_register_user: Invalid parameters\n");
        return -1;
    }
    
    // Check if username already exists
    const char *check_sql = "SELECT id FROM users WHERE username = ?;";
    sqlite3_stmt *check_stmt;
    if (sqlite3_prepare_v2(db, check_sql, -1, &check_stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "db_register_user: Failed to prepare check statement: %s\n", sqlite3_errmsg(db));
        return -1;
    }
    sqlite3_bind_text(check_stmt, 1, username, -1, SQLITE_STATIC);
    if (sqlite3_step(check_stmt) == SQLITE_ROW) {
        sqlite3_finalize(check_stmt);
        return -2; // Username already exists
    }
    sqlite3_finalize(check_stmt);
    
    // Hash password
    unsigned long hash = hash_password(password);
    char hash_str[64];
    hash_to_string(hash, hash_str, sizeof(hash_str));
    
    // Insert user
    const char *sql = "INSERT INTO users(username, password_hash, email) VALUES(?, ?, ?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "db_register_user: Failed to prepare insert statement: %s\n", sqlite3_errmsg(db));
        return -1;
    }
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, hash_str, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, email ? email : "", -1, SQLITE_STATIC);
    int rc = sqlite3_step(stmt);
    
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "db_register_user: Failed to insert user: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return -1;
    }
    
    int user_id = (int)sqlite3_last_insert_rowid(db);
    sqlite3_finalize(stmt);
    
    // Create default preferences
    if (db_create_default_preferences(db, user_id) != 0) {
        fprintf(stderr, "db_register_user: Warning - failed to create default preferences for user %d\n", user_id);
    }
    
    // Create user profile
    db_create_user_profile(db, user_id);
    
    // Set user as online
    db_update_user_online_status(db, user_id, 1);
    
    return user_id;
}

User* db_authenticate_user(sqlite3 *db, const char *username, const char *password) {
    if (!db || !username || !password) return NULL;
    
    const char *sql = "SELECT id, username, email, is_admin, password_hash FROM users WHERE username = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    
    User *user = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        // Verify password
        const char *stored_hash = (const char*)sqlite3_column_text(stmt, 4);
        if (stored_hash) {
            unsigned long input_hash = hash_password(password);
            char input_hash_str[64];
            hash_to_string(input_hash, input_hash_str, sizeof(input_hash_str));
            
            if (strcmp(stored_hash, input_hash_str) == 0) {
                user = malloc(sizeof(User));
                if (user) {
                    user->id = sqlite3_column_int(stmt, 0);
                    const char *uname = (const char*)sqlite3_column_text(stmt, 1);
                    const char *email = (const char*)sqlite3_column_text(stmt, 2);
                    user->username = uname ? strdup(uname) : strdup("");
                    user->email = email ? strdup(email) : strdup("");
                    user->is_admin = sqlite3_column_int(stmt, 3);
                    user->is_online = 0;
                    user->display_name = NULL;
                    user->bio = NULL;
                    user->avatar_path = NULL;
                }
            }
        }
    }
    sqlite3_finalize(stmt);
    return user;
}

User* db_get_user_by_id(sqlite3 *db, int user_id) {
    if (!db || user_id <= 0) return NULL;
    
    const char *sql = "SELECT id, username, email, is_admin FROM users WHERE id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, user_id);
    
    User *user = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        user = malloc(sizeof(User));
        if (user) {
            user->id = sqlite3_column_int(stmt, 0);
            const char *uname = (const char*)sqlite3_column_text(stmt, 1);
            const char *email = (const char*)sqlite3_column_text(stmt, 2);
            user->username = uname ? strdup(uname) : strdup("");
            user->email = email ? strdup(email) : strdup("");
            user->is_admin = sqlite3_column_int(stmt, 3);
            user->is_online = 0;
            user->display_name = NULL;
            user->bio = NULL;
            user->avatar_path = NULL;
        }
    }
    sqlite3_finalize(stmt);
    return user;
}

int db_update_user_password(sqlite3 *db, int user_id, const char *new_password) {
    unsigned long hash = hash_password(new_password);
    char hash_str[64];
    hash_to_string(hash, hash_str, sizeof(hash_str));
    
    const char *sql = "UPDATE users SET password_hash = ? WHERE id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_text(stmt, 1, hash_str, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, user_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

void db_free_user(User *user) {
    if (user) {
        free(user->username);
        free(user->email);
        if (user->display_name) free(user->display_name);
        if (user->bio) free(user->bio);
        if (user->avatar_path) free(user->avatar_path);
        free(user);
    }
}

/* User Preferences operations */
int db_create_default_preferences(sqlite3 *db, int user_id) {
    const char *sql = "INSERT INTO user_preferences(user_id, shuffle_enabled, repeat_mode, crossfade_duration) VALUES(?, 0, 0, 0.0);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, user_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

int db_save_user_preferences(sqlite3 *db, UserPreferences *prefs) {
    const char *sql = "INSERT OR REPLACE INTO user_preferences(user_id, shuffle_enabled, repeat_mode, crossfade_duration) VALUES(?, ?, ?, ?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, prefs->user_id);
    sqlite3_bind_int(stmt, 2, prefs->shuffle_enabled);
    sqlite3_bind_int(stmt, 3, prefs->repeat_mode);
    sqlite3_bind_double(stmt, 4, prefs->crossfade_duration);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

UserPreferences* db_get_user_preferences(sqlite3 *db, int user_id) {
    const char *sql = "SELECT user_id, shuffle_enabled, repeat_mode, crossfade_duration FROM user_preferences WHERE user_id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, user_id);
    
    UserPreferences *prefs = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        prefs = malloc(sizeof(UserPreferences));
        prefs->user_id = sqlite3_column_int(stmt, 0);
        prefs->shuffle_enabled = sqlite3_column_int(stmt, 1);
        prefs->repeat_mode = sqlite3_column_int(stmt, 2);
        prefs->crossfade_duration = sqlite3_column_double(stmt, 3);
    } else {
        // Create default preferences if they don't exist
        sqlite3_finalize(stmt);
        if (db_create_default_preferences(db, user_id) == 0) {
            return db_get_user_preferences(db, user_id);
        }
    }
    sqlite3_finalize(stmt);
    return prefs;
}

void db_free_preferences(UserPreferences *prefs) {
    free(prefs);
}

/* Blend Playlist operations */
int db_create_blend_playlist(sqlite3 *db, const char *name, int created_by) {
    const char *sql = "INSERT INTO blend_playlists(name, created_by) VALUES(?, ?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, created_by);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc == SQLITE_DONE) {
        int blend_id = (int)sqlite3_last_insert_rowid(db);
        // Add creator as contributor
        db_add_contributor_to_blend(db, blend_id, created_by);
        return blend_id;
    }
    return -1;
}

int db_add_contributor_to_blend(sqlite3 *db, int blend_id, int user_id) {
    const char *sql = "INSERT OR IGNORE INTO blend_contributors(blend_id, user_id) VALUES(?, ?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, blend_id);
    sqlite3_bind_int(stmt, 2, user_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

int db_add_track_to_blend(sqlite3 *db, int blend_id, int track_id, int position, int added_by) {
    const char *sql = "INSERT OR REPLACE INTO blend_tracks(blend_id, track_id, position, added_by) VALUES(?, ?, ?, ?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, blend_id);
    sqlite3_bind_int(stmt, 2, track_id);
    sqlite3_bind_int(stmt, 3, position);
    sqlite3_bind_int(stmt, 4, added_by);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

LinkedList* db_get_user_blend_playlists(sqlite3 *db, int user_id) {
    const char *sql = "SELECT DISTINCT b.id, b.name, b.created_by "
                      "FROM blend_playlists b "
                      "JOIN blend_contributors bc ON b.id = bc.blend_id "
                      "WHERE bc.user_id = ? "
                      "ORDER BY b.id;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, user_id);
    
    LinkedList *list = ll_create();
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BlendPlaylist *bp = malloc(sizeof(BlendPlaylist));
        bp->id = sqlite3_column_int(stmt, 0);
        bp->name = strdup((const char*)sqlite3_column_text(stmt, 1));
        bp->created_by = sqlite3_column_int(stmt, 2);
        bp->contributors = ll_create();
        // Get contributors
        const char *contrib_sql = "SELECT user_id FROM blend_contributors WHERE blend_id = ?;";
        sqlite3_stmt *contrib_stmt;
        if (sqlite3_prepare_v2(db, contrib_sql, -1, &contrib_stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_int(contrib_stmt, 1, bp->id);
            while (sqlite3_step(contrib_stmt) == SQLITE_ROW) {
                int *uid = malloc(sizeof(int));
                *uid = sqlite3_column_int(contrib_stmt, 0);
                ll_append(bp->contributors, (Track*)uid);
            }
            sqlite3_finalize(contrib_stmt);
        }
        ll_append(list, (Track*)bp);
    }
    sqlite3_finalize(stmt);
    return list;
}

LinkedList* db_get_blend_tracks(sqlite3 *db, int blend_id) {
    const char *sql = "SELECT t.id, t.title, t.artist, t.filename, t.play_count, t.album_art, bt.added_by "
                      "FROM tracks t "
                      "JOIN blend_tracks bt ON t.id = bt.track_id "
                      "WHERE bt.blend_id = ? "
                      "ORDER BY bt.position;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, blend_id);
    
    LinkedList *list = ll_create();
    if (!list) {
        sqlite3_finalize(stmt);
        return NULL;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Track *t = malloc(sizeof(Track));
        if (!t) continue; // Skip if allocation fails
        t->id = sqlite3_column_int(stmt, 0);
        const char *title = (const char*)sqlite3_column_text(stmt, 1);
        const char *artist = (const char*)sqlite3_column_text(stmt, 2);
        const char *filename = (const char*)sqlite3_column_text(stmt, 3);
        const char *album_art = (const char*)sqlite3_column_text(stmt, 5);
        t->title = title ? strdup(title) : strdup("");
        t->artist = artist ? strdup(artist) : NULL;
        t->filename = filename ? strdup(filename) : strdup("");
        t->play_count = sqlite3_column_int(stmt, 4);
        t->album_art = album_art ? strdup(album_art) : NULL;
        ll_append(list, t);
    }
    sqlite3_finalize(stmt);
    return list;
}

int db_delete_blend_playlist(sqlite3 *db, int blend_id) {
    // Delete will cascade due to foreign keys
    const char *sql = "DELETE FROM blend_playlists WHERE id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, blend_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

/* Friend operations */
int db_send_friend_request(sqlite3 *db, int from_user_id, int to_user_id) {
    if (from_user_id == to_user_id) return -1;
    
    // Check if friendship already exists
    Friendship *existing = db_get_friendship(db, from_user_id, to_user_id);
    if (existing) {
        db_free_friendship(existing);
        return -2; // Already exists
    }
    
    // Ensure user1_id < user2_id for consistency
    int user1 = from_user_id < to_user_id ? from_user_id : to_user_id;
    int user2 = from_user_id < to_user_id ? to_user_id : from_user_id;
    
    const char *sql = "INSERT INTO friendships(user1_id, user2_id, status, requested_by) VALUES(?, ?, 'pending', ?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, user1);
    sqlite3_bind_int(stmt, 2, user2);
    sqlite3_bind_int(stmt, 3, from_user_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

int db_accept_friend_request(sqlite3 *db, int friendship_id) {
    const char *sql = "UPDATE friendships SET status = 'accepted' WHERE id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, friendship_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

int db_reject_friend_request(sqlite3 *db, int friendship_id) {
    const char *sql = "DELETE FROM friendships WHERE id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, friendship_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

int db_remove_friend(sqlite3 *db, int user1_id, int user2_id) {
    int user1 = user1_id < user2_id ? user1_id : user2_id;
    int user2 = user1_id < user2_id ? user2_id : user1_id;
    
    const char *sql = "DELETE FROM friendships WHERE user1_id = ? AND user2_id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, user1);
    sqlite3_bind_int(stmt, 2, user2);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

LinkedList* db_get_friends(sqlite3 *db, int user_id) {
    const char *sql = "SELECT u.id, u.username, u.email, u.is_admin, "
                      "COALESCE(us.is_online, 0) as is_online, "
                      "COALESCE(up.display_name, u.username) as display_name, "
                      "up.bio, up.avatar_path "
                      "FROM users u "
                      "JOIN friendships f ON (f.user1_id = ? AND f.user2_id = u.id) OR (f.user2_id = ? AND f.user1_id = u.id) "
                      "LEFT JOIN user_sessions us ON u.id = us.user_id "
                      "LEFT JOIN user_profiles up ON u.id = up.user_id "
                      "WHERE f.status = 'accepted' AND u.id != ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, user_id);
    sqlite3_bind_int(stmt, 2, user_id);
    sqlite3_bind_int(stmt, 3, user_id);
    
    LinkedList *list = ll_create();
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        User *u = malloc(sizeof(User));
        u->id = sqlite3_column_int(stmt, 0);
        u->username = strdup((const char*)sqlite3_column_text(stmt, 1));
        u->email = strdup((const char*)sqlite3_column_text(stmt, 2));
        u->is_admin = sqlite3_column_int(stmt, 3);
        u->is_online = sqlite3_column_int(stmt, 4);
        const char *dn = (const char*)sqlite3_column_text(stmt, 5);
        u->display_name = dn ? strdup(dn) : NULL;
        const char *bio = (const char*)sqlite3_column_text(stmt, 6);
        u->bio = bio ? strdup(bio) : NULL;
        const char *avatar = (const char*)sqlite3_column_text(stmt, 7);
        u->avatar_path = avatar ? strdup(avatar) : NULL;
        ll_append(list, (Track*)u);
    }
    sqlite3_finalize(stmt);
    return list;
}

LinkedList* db_get_pending_requests(sqlite3 *db, int user_id) {
    if (!db || user_id <= 0) return NULL;
    
    const char *sql = "SELECT f.id, f.user1_id, f.user2_id, f.status, f.requested_by, "
                      "u.id, u.username, u.email, u.is_admin "
                      "FROM friendships f "
                      "JOIN users u ON (f.user1_id = ? AND f.user2_id = u.id) OR (f.user2_id = ? AND f.user1_id = u.id) "
                      "WHERE f.status = 'pending' AND f.requested_by != ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, user_id);
    sqlite3_bind_int(stmt, 2, user_id);
    sqlite3_bind_int(stmt, 3, user_id);
    
    LinkedList *list = ll_create();
    if (!list) {
        sqlite3_finalize(stmt);
        return NULL;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Friendship *f = malloc(sizeof(Friendship));
        if (!f) continue; // Skip if allocation fails
        f->id = sqlite3_column_int(stmt, 0);
        f->user1_id = sqlite3_column_int(stmt, 1);
        f->user2_id = sqlite3_column_int(stmt, 2);
        const char *status = (const char*)sqlite3_column_text(stmt, 3);
        f->status = status ? strdup(status) : strdup("pending");
        f->requested_by = sqlite3_column_int(stmt, 4);
        ll_append(list, (Track*)f);
    }
    sqlite3_finalize(stmt);
    return list;
}

Friendship* db_get_friendship(sqlite3 *db, int user1_id, int user2_id) {
    if (!db || user1_id <= 0 || user2_id <= 0) return NULL;
    
    int user1 = user1_id < user2_id ? user1_id : user2_id;
    int user2 = user1_id < user2_id ? user2_id : user1_id;
    
    const char *sql = "SELECT id, user1_id, user2_id, status, requested_by FROM friendships WHERE user1_id = ? AND user2_id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, user1);
    sqlite3_bind_int(stmt, 2, user2);
    
    Friendship *f = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        f = malloc(sizeof(Friendship));
        if (f) {
            f->id = sqlite3_column_int(stmt, 0);
            f->user1_id = sqlite3_column_int(stmt, 1);
            f->user2_id = sqlite3_column_int(stmt, 2);
            const char *status = (const char*)sqlite3_column_text(stmt, 3);
            f->status = status ? strdup(status) : strdup("pending");
            f->requested_by = sqlite3_column_int(stmt, 4);
        }
    }
    sqlite3_finalize(stmt);
    return f;
}

void db_free_friendship(Friendship *f) {
    if (f) {
        free(f->status);
        free(f);
    }
}

/* Online status operations */
int db_update_user_online_status(sqlite3 *db, int user_id, int is_online) {
    const char *sql = "INSERT OR REPLACE INTO user_sessions(user_id, is_online, last_seen) VALUES(?, ?, CURRENT_TIMESTAMP);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, user_id);
    sqlite3_bind_int(stmt, 2, is_online ? 1 : 0);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

LinkedList* db_get_online_users(sqlite3 *db, int exclude_user_id) {
    const char *sql = "SELECT u.id, u.username, u.email, u.is_admin, "
                      "COALESCE(up.display_name, u.username) as display_name, "
                      "up.bio, up.avatar_path "
                      "FROM users u "
                      "JOIN user_sessions us ON u.id = us.user_id "
                      "LEFT JOIN user_profiles up ON u.id = up.user_id "
                      "WHERE us.is_online = 1 AND u.id != ? "
                      "ORDER BY us.last_seen DESC;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    sqlite3_bind_int(stmt, 1, exclude_user_id);
    
    LinkedList *list = ll_create();
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        User *u = malloc(sizeof(User));
        u->id = sqlite3_column_int(stmt, 0);
        u->username = strdup((const char*)sqlite3_column_text(stmt, 1));
        u->email = strdup((const char*)sqlite3_column_text(stmt, 2));
        u->is_admin = sqlite3_column_int(stmt, 3);
        u->is_online = 1;
        const char *dn = (const char*)sqlite3_column_text(stmt, 4);
        u->display_name = dn ? strdup(dn) : NULL;
        const char *bio = (const char*)sqlite3_column_text(stmt, 5);
        u->bio = bio ? strdup(bio) : NULL;
        const char *avatar = (const char*)sqlite3_column_text(stmt, 6);
        u->avatar_path = avatar ? strdup(avatar) : NULL;
        ll_append(list, (Track*)u);
    }
    sqlite3_finalize(stmt);
    return list;
}

int db_get_user_online_status(sqlite3 *db, int user_id) {
    const char *sql = "SELECT is_online FROM user_sessions WHERE user_id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return 0;
    sqlite3_bind_int(stmt, 1, user_id);
    
    int is_online = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        is_online = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return is_online;
}

/* User Profile operations */
int db_create_user_profile(sqlite3 *db, int user_id) {
    if (!db || user_id <= 0) {
        fprintf(stderr, "db_create_user_profile: Invalid parameters\n");
        return -1;
    }
    
    const char *sql = "INSERT OR IGNORE INTO user_profiles(user_id, display_name) VALUES(?, ?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "db_create_user_profile: Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        return -1;
    }
    sqlite3_bind_int(stmt, 1, user_id);
    
    // Get username directly from database to avoid memory issues
    const char *get_username_sql = "SELECT username FROM users WHERE id = ?;";
    sqlite3_stmt *username_stmt;
    const char *username = NULL;
    if (sqlite3_prepare_v2(db, get_username_sql, -1, &username_stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(username_stmt, 1, user_id);
        if (sqlite3_step(username_stmt) == SQLITE_ROW) {
            username = (const char*)sqlite3_column_text(username_stmt, 0);
        }
        sqlite3_finalize(username_stmt);
    }
    
    if (username && strlen(username) > 0) {
        sqlite3_bind_text(stmt, 2, username, -1, SQLITE_STATIC);
    } else {
        sqlite3_bind_text(stmt, 2, "", -1, SQLITE_STATIC);
    }
    
    int rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "db_create_user_profile: Failed to insert profile: %s\n", sqlite3_errmsg(db));
    }
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

int db_update_user_profile(sqlite3 *db, int user_id, const char *display_name, const char *bio, const char *avatar_path) {
    const char *sql = "INSERT OR REPLACE INTO user_profiles(user_id, display_name, bio, avatar_path) VALUES(?, ?, ?, ?);";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_int(stmt, 1, user_id);
    sqlite3_bind_text(stmt, 2, display_name ? display_name : "", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, bio ? bio : "", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, avatar_path ? avatar_path : "", -1, SQLITE_STATIC);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : -1;
}

User* db_get_user_with_profile(sqlite3 *db, int user_id) {
    if (!db || user_id <= 0) {
        fprintf(stderr, "db_get_user_with_profile: Invalid parameters\n");
        return NULL;
    }
    
    const char *sql = "SELECT u.id, u.username, u.email, u.is_admin, "
                      "COALESCE(us.is_online, 0) as is_online, "
                      "COALESCE(up.display_name, u.username) as display_name, "
                      "up.bio, up.avatar_path "
                      "FROM users u "
                      "LEFT JOIN user_sessions us ON u.id = us.user_id "
                      "LEFT JOIN user_profiles up ON u.id = up.user_id "
                      "WHERE u.id = ?;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "db_get_user_with_profile: Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        return NULL;
    }
    sqlite3_bind_int(stmt, 1, user_id);
    
    User *u = NULL;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        u = malloc(sizeof(User));
        if (!u) {
            fprintf(stderr, "db_get_user_with_profile: Failed to allocate memory\n");
            sqlite3_finalize(stmt);
            return NULL;
        }
        u->id = sqlite3_column_int(stmt, 0);
        const char *uname = (const char*)sqlite3_column_text(stmt, 1);
        const char *email = (const char*)sqlite3_column_text(stmt, 2);
        u->username = uname ? strdup(uname) : strdup("");
        u->email = email ? strdup(email) : strdup("");
        u->is_admin = sqlite3_column_int(stmt, 3);
        u->is_online = sqlite3_column_int(stmt, 4);
        const char *dn = (const char*)sqlite3_column_text(stmt, 5);
        u->display_name = dn ? strdup(dn) : NULL;
        const char *bio = (const char*)sqlite3_column_text(stmt, 6);
        u->bio = bio ? strdup(bio) : NULL;
        const char *avatar = (const char*)sqlite3_column_text(stmt, 7);
        u->avatar_path = avatar ? strdup(avatar) : NULL;
    } else {
        fprintf(stderr, "db_get_user_with_profile: User with id %d not found\n", user_id);
    }
    sqlite3_finalize(stmt);
    return u;
}

LinkedList* db_search_users(sqlite3 *db, const char *query, int exclude_user_id) {
    const char *sql = "SELECT u.id, u.username, u.email, u.is_admin, "
                      "COALESCE(us.is_online, 0) as is_online, "
                      "COALESCE(up.display_name, u.username) as display_name, "
                      "up.bio, up.avatar_path "
                      "FROM users u "
                      "LEFT JOIN user_sessions us ON u.id = us.user_id "
                      "LEFT JOIN user_profiles up ON u.id = up.user_id "
                      "WHERE (u.username LIKE ? OR COALESCE(up.display_name, '') LIKE ?) AND u.id != ? "
                      "LIMIT 50;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return NULL;
    
    char search_pattern[256];
    snprintf(search_pattern, sizeof(search_pattern), "%%%s%%", query);
    sqlite3_bind_text(stmt, 1, search_pattern, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, search_pattern, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 3, exclude_user_id);
    
    LinkedList *list = ll_create();
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        User *u = malloc(sizeof(User));
        u->id = sqlite3_column_int(stmt, 0);
        u->username = strdup((const char*)sqlite3_column_text(stmt, 1));
        u->email = strdup((const char*)sqlite3_column_text(stmt, 2));
        u->is_admin = sqlite3_column_int(stmt, 3);
        u->is_online = sqlite3_column_int(stmt, 4);
        const char *dn = (const char*)sqlite3_column_text(stmt, 5);
        u->display_name = dn ? strdup(dn) : NULL;
        const char *bio = (const char*)sqlite3_column_text(stmt, 6);
        u->bio = bio ? strdup(bio) : NULL;
        const char *avatar = (const char*)sqlite3_column_text(stmt, 7);
        u->avatar_path = avatar ? strdup(avatar) : NULL;
        ll_append(list, (Track*)u);
    }
    sqlite3_finalize(stmt);
    return list;
}
