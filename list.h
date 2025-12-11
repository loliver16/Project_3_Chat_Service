#ifndef LIST_H
#define LIST_H

#include <stdbool.h>
#include <pthread.h>

#define MAX_NAME_LEN 50
#define MAX_ROOM_NAME_LEN 50
#define MAX_MESSAGE_LEN 512

#define MAX_ROOMS_PER_USER 20
#define MAX_DMS_PER_USER 50

#define MAX_USERS 100
#define DEFAULT_ROOM "Lobby"


/************************************************************
 * User Structure
 ************************************************************/
typedef struct user {
    int socket;
    char username[MAX_NAME_LEN];

    // Dynamic array of rooms (strings)
    char **rooms;
    int room_count;

    // Dynamic array of DM usernames
    char **dm_list;
    int dm_count;

    struct user *next;
} User;

/************************************************************
 * Room Structure
 ************************************************************/
typedef struct room {
    char name[MAX_NAME_LEN];

    // Dynamic array of usernames (“members”)
    char **members;
    int member_count;

    struct room *next;
} Room;

Room* add_room(const char *room_name);

/************************************************************
 * GLOBALS (Shared Across Threads)
 ************************************************************/
extern User *user_head;
extern Room *room_head;

// Reader-writer lock for thread-safe structure access
extern pthread_rwlock_t rwlock;

/************************************************************
 * FUNCTIONS — USERS
 ************************************************************/
void init_data_structures();
void destroy_data_structures();

User* insert_user(int socket, const char *username);
User* find_user(const char *username);
User* find_user_by_socket(int socket);

int rename_user(const char *oldname, const char *newname);

void remove_user_by_socket(int socket);

/************************************************************
 * FUNCTIONS — ROOMS
 ************************************************************/
Room* add_room(const char *room_name);
Room* find_room(const char *room_name);

int join_room(const char *username, const char *room_name);
int leave_room(const char *username, const char *room_name);

/************************************************************
 * FUNCTIONS — DIRECT MESSAGES
 ************************************************************/
int connect_dm(const char *user1, const char *user2);
int disconnect_dm(const char *user1, const char *user2);

/************************************************************
 * LISTING FUNCTIONS
 ************************************************************/
char *list_users();
char *list_rooms();
char *list_room_members(const char *room);

/************************************************************
 * CLEANUP
 ************************************************************/
void free_all_users_and_rooms();
void close_all_user_sockets();


/************************************************************
 * Internal No_Lock Helpers
 ************************************************************/
User* insert_user_nolock(int socket, const char *username);
int join_room_nolock(const char *username, const char *room_name);
Room* add_room_nolock(const char *room_name);
Room* find_room_nolock(const char *room_name);
User* find_user_nolock(const char *username);
User* find_user_by_socket_nolock(int socket);
int leave_room_nolock(const char *username, const char *room_name);
void remove_user_by_socket_nolock(int socket);
int rename_user_nolock(const char *oldname, const char *newname);


// cleanup functions implemented in list.c
void free_all_users();
void free_all_rooms();


#endif
