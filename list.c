#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "list.h"
#include <unistd.h>

/************************************************************
 * GLOBALS
 ************************************************************/
User *user_head = NULL;
Room *room_head = NULL;

pthread_rwlock_t rwlock;

/************************************************************
 * Helper: Add string to dynamic array
 ************************************************************/
static char **add_string(char **arr, int count, const char *str) {
    arr = realloc(arr, sizeof(char *) * (count + 1));
    arr[count] = strdup(str);
    return arr;
}

/************************************************************
 * Helper: Remove string from dynamic array
 ************************************************************/
static char **remove_string(char **arr, int *count, const char *str) {
    for (int i = 0; i < *count; i++) {
        if (strcmp(arr[i], str) == 0) {
            free(arr[i]);
            for (int j = i; j < *count - 1; j++) {
                arr[j] = arr[j + 1];
            }
            (*count)--;
            if (*count == 0) {
                free(arr);
                return NULL;
            }
            arr = realloc(arr, sizeof(char *) * (*count));
            return arr;
        }
    }
    return arr;
}

/************************************************************
 * INIT / DESTROY
 ************************************************************/
void init_data_structures() {
    pthread_rwlock_init(&rwlock, NULL);

    // Create default room
    add_room("Lobby");
}

void destroy_data_structures() {
    free_all_users();   // list.c function
    free_all_rooms();   // list.c function
    pthread_rwlock_destroy(&rwlock);
}

/************************************************************
 * USERS
 ************************************************************/
User* insert_user(int socket, const char *username) {
    // pthread_rwlock_wrlock(&rwlock);

    // User *u = malloc(sizeof(User));
    // if (!u) {
    //     pthread_rwlock_unlock(&rwlock);
    //     return NULL;
    // }

    // u->socket = socket;
    // strncpy(u->username, username, sizeof(u->username)-1);
    // u->username[sizeof(u->username)-1] = '\0';

    // // Allocate room + DM lists up front (start empty but valid)
    // u->rooms = malloc(sizeof(char *) * MAX_ROOMS_PER_USER);
    // u->room_count = 0;

    // u->dm_list = malloc(sizeof(char *) * MAX_DMS_PER_USER);
    // u->dm_count = 0;

    // u->next = user_head;
    // user_head = u;

    // // auto join Lobby
    // join_room_nolock(u->username, "Lobby");

    // pthread_rwlock_unlock(&rwlock);

    // return u;

    pthread_rwlock_wrlock(&rwlock);
    User *u = insert_user_nolock(socket, username);
    // auto join Lobby using nolock while still holding lock
    join_room_nolock(username, DEFAULT_ROOM);
    pthread_rwlock_unlock(&rwlock);
    return u;

}

User* find_user(const char *username) {
    // pthread_rwlock_rdlock(&rwlock);

    // User *curr = user_head;
    // while (curr) {
    //     if (strcmp(curr->username, username) == 0) {
    //         pthread_rwlock_unlock(&rwlock);
    //         return curr;
    //     }
    //     curr = curr->next;
    // }

    // pthread_rwlock_unlock(&rwlock);
    // return NULL;

    pthread_rwlock_rdlock(&rwlock);
    User *r = find_user_nolock(username);
    pthread_rwlock_unlock(&rwlock);
    return r;
}

User* find_user_by_socket(int socket) {
    // pthread_rwlock_rdlock(&rwlock);

    // User *curr = user_head;
    // while (curr) {
    //     if (curr->socket == socket) {
    //         pthread_rwlock_unlock(&rwlock);
    //         return curr;
    //     }
    //     curr = curr->next;
    // }

    // pthread_rwlock_unlock(&rwlock);
    // return NULL;

    pthread_rwlock_rdlock(&rwlock);
    User *r = find_user_by_socket_nolock(socket);
    pthread_rwlock_unlock(&rwlock);
    return r;
}

int rename_user(const char *oldname, const char *newname) {
    // pthread_rwlock_wrlock(&rwlock);

    // if (find_user(newname)) {
    //     pthread_rwlock_unlock(&rwlock);
    //     return -1; // new username already exists
    // }

    // User *u = find_user(oldname);
    // if (!u) {
    //     pthread_rwlock_unlock(&rwlock);
    //     return -2; // old user not found
    // }

    // strcpy(u->username, newname);

    // // Update username within rooms
    // for (int i = 0; i < u->room_count; i++) {
    //     Room *r = find_room(u->rooms[i]);
    //     if (r) {
    //         // Remove old username
    //         r->members = remove_string(r->members, &r->member_count, oldname);

    //         // Add new username
    //         r->members = add_string(r->members, r->member_count, newname);
    //         r->member_count++;  // add_string does not change the count, so increment here
    //     }
    // }

    // // Update DM lists
    // User *curr = user_head;
    // while (curr) {
    //     for (int i = 0; i < curr->dm_count; i++) {
    //         if (strcmp(curr->dm_list[i], oldname) == 0) {
    //             free(curr->dm_list[i]);
    //             curr->dm_list[i] = strdup(newname);
    //         }
    //     }
    //     curr = curr->next;
    // }

    // pthread_rwlock_unlock(&rwlock);
    // return 0;

    pthread_rwlock_wrlock(&rwlock);
    int rc = rename_user_nolock(oldname, newname);
    pthread_rwlock_unlock(&rwlock);
    return rc;
}

void remove_user_by_socket(int socket) {
    // pthread_rwlock_wrlock(&rwlock);

    // User *prev = NULL, *curr = user_head;

    // while (curr) {
    //     if (curr->socket == socket) {

    //         // Remove from rooms
    //         for (int i = 0; i < curr->room_count; i++) {
    //             leave_room(curr->username, curr->rooms[i]);
    //         }

    //         // Remove from other users' DM lists
    //         User *u2 = user_head;
    //         while (u2) {
    //             u2->dm_list = remove_string(u2->dm_list, &u2->dm_count, curr->username);
    //             u2 = u2->next;
    //         }

    //         // Remove from linked list
    //         if (prev) prev->next = curr->next;
    //         else user_head = curr->next;

    //         // Free memory
    //         for (int i = 0; i < curr->room_count; i++)
    //             free(curr->rooms[i]);
    //         free(curr->rooms);

    //         for (int i = 0; i < curr->dm_count; i++)
    //             free(curr->dm_list[i]);
    //         free(curr->dm_list);

    //         free(curr);
    //         close(socket);

    //         pthread_rwlock_unlock(&rwlock);
    //         return;
    //     }
    //     prev = curr;
    //     curr = curr->next;
    // }

    // pthread_rwlock_unlock(&rwlock);
    pthread_rwlock_wrlock(&rwlock);
    remove_user_by_socket_nolock(socket);
    pthread_rwlock_unlock(&rwlock);
}

/************************************************************
 * ROOMS
 ************************************************************/
Room* add_room(const char *room_name) {
    // pthread_rwlock_wrlock(&rwlock);

    // Room *existing = find_room(room_name);
    // if (existing) {
    //     pthread_rwlock_unlock(&rwlock);
    //     return existing;
    // }

    // Room *r = malloc(sizeof(Room));
    // strcpy(r->name, room_name);
    // r->member_count = 0;
    // r->members = NULL;
    // r->next = room_head;
    // room_head = r;

    // pthread_rwlock_unlock(&rwlock);
    // return r;
    pthread_rwlock_wrlock(&rwlock);
    Room *r = add_room_nolock(room_name);
    pthread_rwlock_unlock(&rwlock);
    return r;
}

Room* find_room(const char *room_name) {
    Room *curr = room_head;
    while (curr) {
        if (strcmp(curr->name, room_name) == 0)
            return curr;
        curr = curr->next;
    }
    return NULL;
}

int join_room(const char *username, const char *room_name) {
    // pthread_rwlock_wrlock(&rwlock);

    // Room *r = add_room(room_name);

    // pthread_rwlock_wrlock(&rwlock);

    // User *u = find_user(username);
    // if (!u) {
    //     pthread_rwlock_unlock(&rwlock);
    //     return -1;
    // }

    // // Add to room
    // r->members = add_string(r->members, r->member_count, username);
    // r->member_count++;

    // // Add room to user
    // u->rooms = add_string(u->rooms, u->room_count, room_name);
    // u->room_count++;

    // pthread_rwlock_unlock(&rwlock);
    // return 0;

    pthread_rwlock_wrlock(&rwlock);
    int rc = join_room_nolock(username, room_name);
    pthread_rwlock_unlock(&rwlock);
    return rc;
}

int leave_room(const char *username, const char *room_name) {
    // pthread_rwlock_wrlock(&rwlock);

    // Room *r = find_room(room_name);
    // User *u = find_user(username);
    // if (!r || !u) {
    //     pthread_rwlock_unlock(&rwlock);
    //     return -1;
    // }

    // // Remove from room
    // r->members = remove_string(r->members, &r->member_count, username);

    // // Remove from user
    // u->rooms = remove_string(u->rooms, &u->room_count, room_name);

    // pthread_rwlock_unlock(&rwlock);
    // return 0;

    pthread_rwlock_wrlock(&rwlock);
    int rc = leave_room_nolock(username, room_name);
    pthread_rwlock_unlock(&rwlock);
    return rc;
}

/************************************************************
 * DM CONNECTIONS
 ************************************************************/
int connect_dm(const char *user1, const char *user2) {
    pthread_rwlock_wrlock(&rwlock);

    User *u1 = find_user(user1);
    User *u2 = find_user(user2);

    if (!u1 || !u2) {
        pthread_rwlock_unlock(&rwlock);
        return -1;
    }

    u1->dm_list = add_string(u1->dm_list, u1->dm_count, user2);
    u1->dm_count++;

    pthread_rwlock_unlock(&rwlock);
    return 0;
}

int disconnect_dm(const char *user1, const char *user2) {
    pthread_rwlock_wrlock(&rwlock);

    User *u1 = find_user(user1);

    if (!u1) {
        pthread_rwlock_unlock(&rwlock);
        return -1;
    }

    u1->dm_list = remove_string(u1->dm_list, &u1->dm_count, user2);

    pthread_rwlock_unlock(&rwlock);
    return 0;
}

/************************************************************
 * LISTING FUNCTIONS
 ************************************************************/
char *list_users() {
    pthread_rwlock_rdlock(&rwlock);

    char *buf = malloc(2048);
    buf[0] = '\0';

    User *curr = user_head;
    while (curr) {
        strcat(buf, curr->username);
        strcat(buf, "\n");
        curr = curr->next;
    }

    pthread_rwlock_unlock(&rwlock);
    return buf;
}

char *list_rooms() {
    pthread_rwlock_rdlock(&rwlock);

    char *buf = malloc(2048);
    buf[0] = '\0';

    Room *curr = room_head;
    while (curr) {
        strcat(buf, curr->name);
        strcat(buf, "\n");
        curr = curr->next;
    }

    pthread_rwlock_unlock(&rwlock);
    return buf;
}


/************************************************************
 * Nolock Implementation (caller must hold write lock)
 ************************************************************/

User* insert_user_nolock(int socket, const char *username) {
    User *u = malloc(sizeof(User));
    if (!u) return NULL;
    u->socket = socket;
    strncpy(u->username, username, MAX_NAME_LEN-1);
    u->username[MAX_NAME_LEN-1] = '\0';
    u->rooms = NULL; u->room_count = 0;
    u->dm_list = NULL; u->dm_count = 0;

    u->next = user_head;
    user_head = u;
    return u;
}

Room* add_room_nolock(const char *room_name) {
    Room *r = find_room_nolock(room_name);
    if (r) return r;
    r = malloc(sizeof(Room));
    if (!r) return NULL;
    strncpy(r->name, room_name, MAX_NAME_LEN-1);
    r->name[MAX_NAME_LEN-1] = '\0';
    r->members = NULL;
    r->member_count = 0;
    r->next = room_head;
    room_head = r;
    return r;
}

Room* find_room_nolock(const char *room_name) {
    Room *curr = room_head;
    while (curr) {
        if (strcmp(curr->name, room_name) == 0) return curr;
        curr = curr->next;
    }
    return NULL;
}

User* find_user_nolock(const char *username) {
    User *curr = user_head;
    while (curr) {
        if (strcmp(curr->username, username) == 0) return curr;
        curr = curr->next;
    }
    return NULL;
}

User* find_user_by_socket_nolock(int socket) {
    User *curr = user_head;
    while (curr) {
        if (curr->socket == socket) return curr;
        curr = curr->next;
    }
    return NULL;
}

int join_room_nolock(const char *username, const char *room_name) {
    Room *r = add_room_nolock(room_name);
    if (!r) return -1;
    User *u = find_user_nolock(username);
    if (!u) return -1;
    // prevent duplicate membership
    for (int i = 0; i < r->member_count; ++i)
        if (strcmp(r->members[i], username) == 0) return 0;

    r->members = add_string(r->members, r->member_count, username);
    r->member_count++;

    u->rooms = add_string(u->rooms, u->room_count, room_name);
    u->room_count++;
    return 0;
}

int leave_room_nolock(const char *username, const char *room_name) {
    Room *r = find_room_nolock(room_name);
    User *u = find_user_nolock(username);
    if (!r || !u) return -1;

    r->members = remove_string(r->members, &r->member_count, username);
    u->rooms = remove_string(u->rooms, &u->room_count, room_name);
    return 0;
}

int rename_user_nolock(const char *oldname, const char *newname) {
    User *u = find_user_nolock(oldname);
    if (!u) return -2;
    if (find_user_nolock(newname)) return -1; // newname exists
    // update user struct
    strncpy(u->username, newname, MAX_NAME_LEN-1);
    u->username[MAX_NAME_LEN-1] = '\0';
    // update room members lists
    for (Room *r = room_head; r; r = r->next) {
        for (int i = 0; i < r->member_count; ++i) {
            if (strcmp(r->members[i], oldname) == 0) {
                free(r->members[i]);
                r->members[i] = strdup(newname);
            }
        }
    }
    // update DM lists
    for (User *x = user_head; x; x = x->next) {
        for (int i = 0; i < x->dm_count; ++i) {
            if (strcmp(x->dm_list[i], oldname) == 0) {
                free(x->dm_list[i]);
                x->dm_list[i] = strdup(newname);
            }
        }
    }
    return 0;
}

static int remove_user_from_room_nolock(const char *username, const char *roomname) {
    Room *room = find_room_nolock(roomname);
    if (room == NULL) return -1;

    for (int i = 0; i < room->member_count; i++) {
        if (strcmp(room->members[i], username) == 0) {

            // free the username string
            free(room->members[i]);

            // shift elements left
            for (int j = i; j < room->member_count - 1; j++) {
                room->members[j] = room->members[j + 1];
            }

            room->member_count--;
            return 0;
        }
    }

    return -1;  // user not found
}

void remove_user_by_socket_nolock(int socket)
{
   User *prev = NULL;
    User *curr = user_head;

    while (curr) {
        if (curr->socket == socket) {

            // Remove user from all rooms they belong to
            for (int i = 0; i < curr->room_count; i++) {
                if (curr->rooms[i] != NULL) {
                    remove_user_from_room_nolock(curr->username, curr->rooms[i]);
                    free(curr->rooms[i]);
                }
            }
            free(curr->rooms);

            // Remove from all DM partners (if you store any)
            for (int i = 0; i < curr->dm_count; i++) {
                free(curr->dm_list[i]);
            }
            free(curr->dm_list);

            // unlink user from list
            if (prev == NULL) {
                user_head = curr->next;
            } else {
                prev->next = curr->next;
            }

            close(curr->socket);
            free(curr);
            return;
        }

        prev = curr;
        curr = curr->next;
    }
}

