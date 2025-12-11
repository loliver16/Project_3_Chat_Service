#include "server.h"
#include "list.h"
#include <errno.h>

// #define SEND(client, msg) do { send_to_sock(client, msg); send_prompt(client); } while(0)



static void send_to_sock(int sock, const char *msg);
void send_prompt(int sock);

// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE
extern int numReaders;
extern volatile sig_atomic_t server_running;

// extern struct node *head;

extern char *server_MOTD;


// helper function for username prompt
void send_prompt(int sock) {
    User *u = find_user_by_socket(sock);
    if (u) {
        char pbuf[128];
        snprintf(pbuf, sizeof(pbuf), "%s> ", u->username);
        send_to_sock(sock, pbuf);
    } else {
        send_to_sock(sock, "> ");   // fallback
    }
}

/*
 *Main thread for each client.  Receives all messages
 *and passes the data off to the correct function.  Receives
 *a pointer to the file descriptor for the socket the thread
 *should listen on
 */

char *trimwhitespace(char *str)
{
  char *end;

  // Trim leading space
  while(isspace((unsigned char)*str)) str++;

  if(*str == 0)  // All spaces?
    return str;

  // Trim trailing space
  end = str + strlen(str) - 1;
  while(end > str && isspace((unsigned char)*end)) end--;

  // Write new null terminator character
  end[1] = '\0';

  return str;
}

/* helper: send a null-terminated string to a socket (best-effort) */
static void send_to_sock(int sock, const char *msg) {
    if (sock < 0 || msg == NULL) return;
    ssize_t n = send(sock, msg, strlen(msg), 0);
    (void)n;
}

/* helper: receive a line from socket (simple wrapper around read) */
static ssize_t safe_recv_line(int sock, char *buf, size_t bufsize) {
    ssize_t n = recv(sock, buf, bufsize - 1, 0);
    if (n > 0) {
        buf[n] = '\0';
    }
    return n;
}

/* Broadcast message to all members of a room (room->members are strings) */
static void broadcast_to_room(const char *roomname, const char *from, const char *msg) {
    Room *r = find_room(roomname);
    if (!r) return;
    char out[MAXBUFF];
    snprintf(out, sizeof(out), "[%s] %s: %s\n", roomname, from, msg);
    for (int i = 0; i < r->member_count; ++i) {
        const char *member = r->members[i];
        User *u = find_user(member);
        if (u && u->socket >= 0) {
            send_to_sock(u->socket, out);
        }
    }
}

/* Send a message to all DM peers of a user (user->dm_list are usernames) */
static void send_to_dms(User *u, const char *msg) {
    if (!u) return;
    char out[MAXBUFF];
    snprintf(out, sizeof(out), "[DM] %s: %s\n", u->username, msg);
    for (int i = 0; i < u->dm_count; ++i) {
        const char *peername = u->dm_list[i];
        User *peer = find_user(peername);
        if (peer && peer->socket >= 0) {
            send_to_sock(peer->socket, out);
        }
    }
}

/* send message to all rooms the user belongs to (will send duplicate copies if user in multiple rooms that share members) */
static void send_to_user_rooms(User *u, const char *msg) {
    if (!u) return;
    for (int i = 0; i < u->room_count; ++i) {
        const char *roomname = u->rooms[i];
        broadcast_to_room(roomname, u->username, msg);
    }
}

/* client thread function */
void *client_receive(void *ptr) {
   int client = *(int *) ptr;  // socket

   ssize_t received;
   char buffer[MAXBUFF], sbuffer[MAXBUFF];  //data buffers
   char tmpbuf[MAXBUFF];
   char *argv[80];
   int argc;

   /* === 1) Auto-assign guest username immediately on connect === */
   {
       char guestname[64];
       snprintf(guestname, sizeof(guestname), "guest%d", client);

       /* If by some odd chance guestname exists, append random suffix (very unlikely) */
       if (find_user(guestname) != NULL) {
           /* try to make a slightly different guest name (rare) */
           snprintf(guestname, sizeof(guestname), "guest%d_%ld", client, (long)time(NULL) % 1000);
       }

       /* Insert user (insert_user should safely add and auto-join Lobby) */
       if (!insert_user(client, guestname)) {
           send_to_sock(client, "Internal server error creating user\n");
           close(client);
           return NULL;
       }

       /* Send MOTD and initial prompt */
       send_to_sock(client, server_MOTD);
       send_prompt(client);
   }

   /* === 2) Main loop: read commands/messages === */
   while (server_running) {
      received = safe_recv_line(client, buffer, sizeof(buffer));
      if (received <= 0 || !server_running) {
        remove_user_by_socket(client);
        close(client);
        return NULL;
      }

      /* Trim and handle empty input */
      char *line = trimwhitespace(buffer);
      if (strlen(line) == 0) {
          /* re-print prompt for empty line */
          send_prompt(client);
          continue;
      }

      /* copy raw message for broadcast */
      strncpy(sbuffer, line, sizeof(sbuffer)-1);
      sbuffer[sizeof(sbuffer)-1] = '\0';

      /* Tokenize */
      argc = 0;
      char *tok = strtok(line, delimiters);
      while (tok != NULL && argc < 79) {
          argv[argc++] = tok;
          tok = strtok(NULL, delimiters);
      }
      argv[argc] = NULL;

      if (argc == 0) {
          send_prompt(client);
          continue;
      }

      /************* COMMAND HANDLING *************/
      if (strcmp(argv[0], "create") == 0) {
          if (argc < 2) {
              send_to_sock(client, "Usage: create <room>\n");
              send_prompt(client);
              continue;
          }
          const char *roomname = argv[1];
          add_room(roomname); // idempotent
          snprintf(tmpbuf, sizeof(tmpbuf), "Room '%s' created (or already exists)\n", roomname);
          send_to_sock(client, tmpbuf);
          send_prompt(client);
      }
      else if (strcmp(argv[0], "join") == 0) {
          if (argc < 2) { send_to_sock(client, "Usage: join <room>\n"); send_prompt(client); continue; }
          const char *roomname = argv[1];
          User *me = find_user_by_socket(client);
          if (!me) { send_to_sock(client, "Internal error: user not found\n"); send_prompt(client); continue; }
          int rc = join_room(me->username, roomname);
          if (rc == 0) {
              snprintf(tmpbuf, sizeof(tmpbuf), "Joined '%s'\n", roomname);
              send_to_sock(client, tmpbuf);
              /* notify room members */
              char notify[MAXBUFF];
              snprintf(notify, sizeof(notify), "%s has joined %s\n", me->username, roomname);
              Room *r = find_room(roomname);
              if (r) {
                  for (int i = 0; i < r->member_count; ++i) {
                      User *u = find_user(r->members[i]);
                      if (u && u->socket != client) send_to_sock(u->socket, notify);
                  }
              }
          } else {
              send_to_sock(client, "Error joining room (maybe not found)\n");
          }
          send_prompt(client);
      }
      else if (strcmp(argv[0], "leave") == 0) {
          if (argc < 2) { send_to_sock(client, "Usage: leave <room>\n"); send_prompt(client); continue; }
          const char *roomname = argv[1];
          User *me = find_user_by_socket(client);
          if (!me) { send_to_sock(client, "Internal error: user not found\n"); send_prompt(client); continue; }
          int rc = leave_room(me->username, roomname);
          if (rc == 0) {
              snprintf(tmpbuf, sizeof(tmpbuf), "Left '%s'\n", roomname);
              send_to_sock(client, tmpbuf);
              /* Optionally move them to Lobby if they are in no rooms */
              if (me->room_count == 0) join_room(me->username, DEFAULT_ROOM);
          } else {
              send_to_sock(client, "Error leaving room (you might not be in it)\n");
          }
          send_prompt(client);
      }
      else if (strcmp(argv[0], "users") == 0) {
          char *list = list_users();
          if (list) {
              send_to_sock(client, list);
              free(list);
          } else {
              send_to_sock(client, "No users\n");
          }
          send_prompt(client);
      }
      else if (strcmp(argv[0], "rooms") == 0) {
          char *list = list_rooms();
          if (list) {
              send_to_sock(client, list);
              free(list);
          } else {
              send_to_sock(client, "No rooms\n");
          }
          send_prompt(client);
      }
      else if (strcmp(argv[0], "connect") == 0) {
          if (argc < 2) { send_to_sock(client, "Usage: connect <user>\n"); send_prompt(client); continue; }
          User *me = find_user_by_socket(client);
          if (!me) { send_to_sock(client, "Internal error: user not found\n"); send_prompt(client); continue; }
          const char *target = argv[1];
          if (strcmp(target, me->username) == 0) { send_to_sock(client, "Cannot DM yourself\n"); send_prompt(client); continue; }
          int rc = connect_dm(me->username, target);
          if (rc == 0) {
              snprintf(tmpbuf, sizeof(tmpbuf), "DM with %s established\n", target);
              send_to_sock(client, tmpbuf);
          } else {
              send_to_sock(client, "Error: cannot create DM (user may not exist)\n");
          }
          send_prompt(client);
      }
      else if (strcmp(argv[0], "disconnect") == 0) {
          if (argc < 2) { send_to_sock(client, "Usage: disconnect <user>\n"); send_prompt(client); continue; }
          User *me = find_user_by_socket(client);
          if (!me) { send_to_sock(client, "Internal error: user not found\n"); send_prompt(client); continue; }
          const char *target = argv[1];
          int rc = disconnect_dm(me->username, target);
          if (rc == 0) send_to_sock(client, "DM disconnected\n");
          else send_to_sock(client, "No such DM connection\n");
          send_prompt(client);
      }
      else if (strcmp(argv[0], "login") == 0) {
          if (argc < 2) { send_to_sock(client, "Usage: login <username>\n"); send_prompt(client); continue; }
          User *me = find_user_by_socket(client);
          if (!me) { send_to_sock(client, "Internal error: user not found\n"); send_prompt(client); continue; }
          const char *newname = argv[1];
          int rc = rename_user(me->username, newname);
          if (rc == 0) {
              send_to_sock(client, "Login successful\n");
          } else if (rc == -1) {
              send_to_sock(client, "Username already exists\n");
          } else {
              send_to_sock(client, "Login error\n");
          }
          send_prompt(client);
      }
      else if (strcmp(argv[0], "help") == 0) {
          send_to_sock(client,
              "login <username> - login with your username\n"
              "create <room> - create a room\n"
              "join <room> - join a room\n"
              "leave <room> - leave a room\n"
              "users - list users\n"
              "rooms - list rooms\n"
              "connect <user> - DM user\n"
              "disconnect <user> - end DM\n"
              "exit/logout - disconnect\n");
          send_prompt(client);
      }
      else if (strcmp(argv[0], "exit") == 0 || strcmp(argv[0], "logout") == 0) {
          send_to_sock(client, "\r\nGoodbye!\r\n");
          remove_user_by_socket(client);
          close(client);
          break;
      }
      else {
          /* Not a command: treat as chat text */
          User *me = find_user_by_socket(client);
          if (!me) { send_to_sock(client, "Internal error: user not found\n"); send_prompt(client); continue; }
          if (me->dm_count > 0) {
              send_to_dms(me, sbuffer);
          }
          send_to_user_rooms(me, sbuffer);
          send_prompt(client);
      }

   } // end while

   return NULL;
}