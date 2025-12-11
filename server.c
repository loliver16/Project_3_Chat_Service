#include "server.h"
#include "list.h"
#include <stdatomic.h>

volatile sig_atomic_t server_running = 1;

int chat_serv_sock_fd; //server socket

/////////////////////////////////////////////
// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE

int numReaders = 0; // keep count of the number of readers

/////////////////////////////////////////////


char const *server_MOTD = "Thanks for connecting to the BisonChat Server.\n\n";

/******************************************************
 * PROTOTYPES (ensure these exist in server.h)
 *****************************************************/
void free_all_rooms();
void free_all_users();
void close_all_user_sockets();


int main(int argc, char **argv) {

   signal(SIGINT, sigintHandler);

    // Default room 
    add_room("Lobby");
    printf("[INIT] Default room 'Lobby' created.\n");

   // Open server socket
   chat_serv_sock_fd = get_server_socket();

   // step 3: get ready to accept connections
   if(start_server(chat_serv_sock_fd, BACKLOG) == -1) {
      printf("start server error\n");
      exit(1);
   }
   
   printf("Server Launched! Listening on PORT: %d\n", PORT);
    
   //Main execution loop
   while(server_running) {
      //Accept a connection, start a thread
      int new_client = accept_client(chat_serv_sock_fd);
      if(new_client != -1) {
         pthread_t new_client_thread;
         pthread_create(&new_client_thread, NULL, client_receive, (void *)&new_client);
         pthread_detach(new_client_thread);
      }
   }

   close(chat_serv_sock_fd);
   return 0;
}


int get_server_socket() {
    int opt = TRUE;   
    int master_socket;
    struct sockaddr_in address; 
    
    //create a master socket  
    if( (master_socket = socket(AF_INET , SOCK_STREAM , 0)) == 0)   
    {   
        perror("socket failed");   
        exit(EXIT_FAILURE);   
    }   
     
    //set master socket to allow multiple connections ,  
    //this is just a good habit, it will work without this  
    if( setsockopt(master_socket, SOL_SOCKET, SO_REUSEADDR, (char *)&opt,  
          sizeof(opt)) < 0 )   
    {   
        perror("setsockopt");   
        exit(EXIT_FAILURE);   
    }   
     
    //type of socket created  
    address.sin_family = AF_INET;   
    address.sin_addr.s_addr = INADDR_ANY;   
    address.sin_port = htons( PORT );   
         
    //bind the socket to localhost port 8888  
    if (bind(master_socket, (struct sockaddr *)&address, sizeof(address))<0)   
    {   
        perror("bind failed");   
        exit(EXIT_FAILURE);   
    }   

   return master_socket;
}


int start_server(int serv_socket, int backlog) {
   int status = 0;
   if ((status = listen(serv_socket, backlog)) == -1) {
      printf("socket listen error\n");
   }
   return status;
}


int accept_client(int serv_sock) {
   int reply_sock_fd = -1;
   socklen_t sin_size = sizeof(struct sockaddr_storage);
   struct sockaddr_storage client_addr;
   //char client_printable_addr[INET6_ADDRSTRLEN];

   // accept a connection request from a client
   // the returned file descriptor from accept will be used
   // to communicate with this client.
   if ((reply_sock_fd = accept(serv_sock,(struct sockaddr *)&client_addr, &sin_size)) == -1) {
      printf("socket accept error\n");
   }
   return reply_sock_fd;
}

void free_all_users_and_rooms() {
    pthread_rwlock_wrlock(&rwlock);
    free_all_users();   // provided by list.c
    free_all_rooms();   // provided by list.c
    pthread_rwlock_unlock(&rwlock);
}

/* Handle SIGINT (CTRL+C) */
void sigintHandler(int sig_num) {
    signal(SIGINT, SIG_IGN);

    printf("\n[SIGINT] Shutting down server gracefully...\n");

    server_running = 0;

    // Close server socket to unblock accept()
    close(chat_serv_sock_fd);

    // Close all client sockets to unblock recv()
    close_all_user_sockets();

    // Lock for writing and clean up structures
    free_all_users_and_rooms();

    printf("[DONE] Server terminated cleanly.\n");
    exit(0);
}

/***********************
 * Free all rooms
 ************************/
void free_all_rooms() {
    Room *curr = room_head;
    while (curr) {
        Room *tmp = curr;
        curr = curr->next;
        free(tmp);
    }
    room_head = NULL;
}

/***********************
 * Close ALL user sockets
 ************************/
void close_all_user_sockets() {
    pthread_rwlock_rdlock(&rwlock);

    User *curr = user_head;
    while (curr) {
        close(curr->socket);
        curr = curr->next;
    }

    pthread_rwlock_unlock(&rwlock);
}

/***********************
 * Free all users
 ************************/
void free_all_users() {
    User *curr = user_head;
    while (curr) {
        User *tmp = curr;
        curr = curr->next;
        free(tmp);
    }
    user_head = NULL;
}