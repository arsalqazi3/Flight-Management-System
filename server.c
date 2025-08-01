#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 12345
#define MAX_FLIGHTS 5
#define MAX_SEATS 10
#define MAX_LOGS 100

typedef struct {
    char seat_id[10];
    int is_booked;
    pthread_mutex_t seat_mutex;
} Seat;

typedef struct {
    char flight_id[10];
    Seat seats[MAX_SEATS];
    int available_seats;
} Flight;

typedef struct {
    char action[10];
    char flight_id[10];
    char seat_id[10];
    char customer_name[100];
} LogEntry;

Flight flights[MAX_FLIGHTS];
LogEntry logs[MAX_LOGS];
int log_index = 0;

sem_t flight_sem;
pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void initialize_flights();
void book_ticket(const char*, const char*, const char*, char*);
void cancel_ticket(const char*, const char*, char*);
void view_all_flights(char*);
void advanced_seat_booking(const char*, int, const char*, char*);
void rebook_waiting_list(const char*, const char*, char*);
void view_logs_response(char*);
void* client_handler(void*);

void initialize_flights() {
    for (int i = 0; i < MAX_FLIGHTS; i++) {
        sprintf(flights[i].flight_id, "FLIGHT%d", i + 1);
        flights[i].available_seats = MAX_SEATS;
        for (int j = 0; j < MAX_SEATS; j++) {
            sprintf(flights[i].seats[j].seat_id, "A%d", j + 1);
            flights[i].seats[j].is_booked = 0;
            pthread_mutex_init(&flights[i].seats[j].seat_mutex, NULL);
        }
    }
    sem_init(&flight_sem, 0, 1);
}

void book_ticket(const char* flight_id, const char* seat_id, const char* customer_name, char* response) {
    sem_wait(&flight_sem);
    int found = 0;

    for (int i = 0; i < MAX_FLIGHTS; i++) {
        if (strcmp(flights[i].flight_id, flight_id) == 0) {
            for (int j = 0; j < MAX_SEATS; j++) {
                if (strcmp(flights[i].seats[j].seat_id, seat_id) == 0) {
                    pthread_mutex_lock(&flights[i].seats[j].seat_mutex);
                    if (!flights[i].seats[j].is_booked) {
                        flights[i].seats[j].is_booked = 1;
                        flights[i].available_seats--;
                        sprintf(response, "Booking Successful: %s booked %s on %s.\n", customer_name, seat_id, flight_id);
                        pthread_mutex_lock(&log_mutex);
                        strcpy(logs[log_index].action, "Book");
                        strcpy(logs[log_index].flight_id, flight_id);
                        strcpy(logs[log_index].seat_id, seat_id);
                        strcpy(logs[log_index].customer_name, customer_name);
                        log_index++;
                        pthread_mutex_unlock(&log_mutex);
                    } else {
                        sprintf(response, "Booking Failed: Seat %s on %s already booked.\n", seat_id, flight_id);
                    }
                    pthread_mutex_unlock(&flights[i].seats[j].seat_mutex);
                    found = 1;
                    break;
                }
            }
            break;
        }
    }

    if (!found) {
        sprintf(response, "Flight %s or Seat %s not found.\n", flight_id, seat_id);
    }
    sem_post(&flight_sem);
}

void cancel_ticket(const char* flight_id, const char* seat_id, char* response) {
    sem_wait(&flight_sem);
    int found = 0;

    for (int i = 0; i < MAX_FLIGHTS; i++) {
        if (strcmp(flights[i].flight_id, flight_id) == 0) {
            for (int j = 0; j < MAX_SEATS; j++) {
                if (strcmp(flights[i].seats[j].seat_id, seat_id) == 0) {
                    pthread_mutex_lock(&flights[i].seats[j].seat_mutex);
                    if (flights[i].seats[j].is_booked) {
                        flights[i].seats[j].is_booked = 0;
                        flights[i].available_seats++;
                        sprintf(response, "Cancellation Successful: Seat %s on %s is now available.\n", seat_id, flight_id);
                        pthread_mutex_lock(&log_mutex);
                        strcpy(logs[log_index].action, "Cancel");
                        strcpy(logs[log_index].flight_id, flight_id);
                        strcpy(logs[log_index].seat_id, seat_id);
                        strcpy(logs[log_index].customer_name, "N/A");
                        log_index++;
                        pthread_mutex_unlock(&log_mutex);
                    } else {
                        sprintf(response, "Cancellation Failed: Seat %s on %s was not booked.\n", seat_id, flight_id);
                    }
                    pthread_mutex_unlock(&flights[i].seats[j].seat_mutex);
                    found = 1;
                    break;
                }
            }
            break;
        }
    }

    if (!found) {
        sprintf(response, "Flight %s or Seat %s not found.\n", flight_id, seat_id);
    }
    sem_post(&flight_sem);
}

void view_all_flights(char* response) {
    sem_wait(&flight_sem);
    char temp[4096] = {0};
    for (int i = 0; i < MAX_FLIGHTS; i++) {
        char line[256];
        sprintf(line, "Flight: %s - Available Seats: %d\n", flights[i].flight_id, flights[i].available_seats);
        strcat(temp, line);
        for (int j = 0; j < MAX_SEATS; j++) {
            sprintf(line, "  Seat %s: %s\n", flights[i].seats[j].seat_id, flights[i].seats[j].is_booked ? "Booked" : "Available");
            strcat(temp, line);
        }
    }
    strcpy(response, temp);
    sem_post(&flight_sem);
}

void advanced_seat_booking(const char* flight_id, int class_choice, const char* customer_name, char* response) {
    sem_wait(&flight_sem);
    int booked = 0;

    for (int i = 0; i < MAX_FLIGHTS; i++) {
        if (strcmp(flights[i].flight_id, flight_id) == 0) {
            int start = (class_choice == 1) ? 0 : 3;
            int end = (class_choice == 1) ? 3 : MAX_SEATS;
            for (int j = start; j < end; j++) {
                pthread_mutex_lock(&flights[i].seats[j].seat_mutex);
                if (!flights[i].seats[j].is_booked) {
                    flights[i].seats[j].is_booked = 1;
                    flights[i].available_seats--;
                    sprintf(response, "Advanced Booking Successful: %s booked %s on %s.\n", customer_name, flights[i].seats[j].seat_id, flight_id);
                    pthread_mutex_lock(&log_mutex);
                    strcpy(logs[log_index].action, "AdvBook");
                    strcpy(logs[log_index].flight_id, flight_id);
                    strcpy(logs[log_index].seat_id, flights[i].seats[j].seat_id);
                    strcpy(logs[log_index].customer_name, customer_name);
                    log_index++;
                    pthread_mutex_unlock(&log_mutex);
                    booked = 1;
                    pthread_mutex_unlock(&flights[i].seats[j].seat_mutex);
                    break;
                }
                pthread_mutex_unlock(&flights[i].seats[j].seat_mutex);
            }
            break;
        }
    }

    if (!booked) {
        sprintf(response, "No available seats found in the selected class for flight %s.\n", flight_id);
    }
    sem_post(&flight_sem);
}

void rebook_waiting_list(const char* flight_id, const char* customer_name, char* response) {
    sem_wait(&flight_sem);
    int booked = 0;

    for (int i = 0; i < MAX_FLIGHTS; i++) {
        if (strcmp(flights[i].flight_id, flight_id) == 0) {
            for (int j = 0; j < MAX_SEATS; j++) {
                pthread_mutex_lock(&flights[i].seats[j].seat_mutex);
                if (!flights[i].seats[j].is_booked) {
                    flights[i].seats[j].is_booked = 1;
                    flights[i].available_seats--;
                    sprintf(response, "Rebooking Successful: %s booked Seat %s on %s\n", customer_name, flights[i].seats[j].seat_id, flight_id);
                    pthread_mutex_lock(&log_mutex);
                    strcpy(logs[log_index].action, "Rebook");
                    strcpy(logs[log_index].flight_id, flight_id);
                    strcpy(logs[log_index].seat_id, flights[i].seats[j].seat_id);
                    strcpy(logs[log_index].customer_name, customer_name);
                    log_index++;
                    pthread_mutex_unlock(&log_mutex);
                    booked = 1;
                    pthread_mutex_unlock(&flights[i].seats[j].seat_mutex);
                    break;
                }
                pthread_mutex_unlock(&flights[i].seats[j].seat_mutex);
            }
            break;
        }
    }

    if (!booked) {
        sprintf(response, "No seats available to rebook on flight %s.\n", flight_id);
    }
    sem_post(&flight_sem);
}

void view_logs_response(char* response) {
    pthread_mutex_lock(&log_mutex);
    char temp[4096] = {0};
    for (int i = 0; i < log_index; i++) {
        char line[256];
        sprintf(line, "%s: Flight %s, Seat %s, Customer %s\n",
                logs[i].action, logs[i].flight_id, logs[i].seat_id, logs[i].customer_name);
        strcat(temp, line);
    }
    strcpy(response, temp);
    pthread_mutex_unlock(&log_mutex);
}

void* client_handler(void* socket_desc) {
    int sock = *(int*)socket_desc;
    free(socket_desc);

    char buffer[1024] = {0};
    int recv_bytes = recv(sock, buffer, sizeof(buffer), 0);
    if (recv_bytes <= 0) {
        perror("recv failed");
        close(sock);
        pthread_exit(NULL);
    }
    buffer[recv_bytes] = '\0';
    printf("[Request Received]: %s\n", buffer);

    if (send(sock, "REQUEST RECEIVED\n", strlen("REQUEST RECEIVED\n"), 0) == -1) {
        perror("send ACK failed");
        close(sock);
        pthread_exit(NULL);
    }

    char response[4096] = {0};
    char flight_id[10], seat_id[10], name[100];
    int class_choice;

    if (strncmp(buffer, "BOOK", 4) == 0) {
        sscanf(buffer, "BOOK %s %s %[^\n]", flight_id, seat_id, name);
        book_ticket(flight_id, seat_id, name, response);
    } else if (strncmp(buffer, "CANCEL", 6) == 0) {
        sscanf(buffer, "CANCEL %s %s", flight_id, seat_id);
        cancel_ticket(flight_id, seat_id, response);
    } else if (strncmp(buffer, "VIEW", 4) == 0 && strstr(buffer, "VIEWLOGS") == NULL) {
        view_all_flights(response);
    } else if (strncmp(buffer, "ADVANCE", 7) == 0) {
        sscanf(buffer, "ADVANCE %s %d %[^\n]", flight_id, &class_choice, name);
        advanced_seat_booking(flight_id, class_choice, name, response);
    } else if (strncmp(buffer, "REBOOK", 6) == 0) {
        sscanf(buffer, "REBOOK %s %[^\n]", flight_id, name);
        rebook_waiting_list(flight_id, name, response);
    } else if (strncmp(buffer, "VIEWLOGS", 8) == 0) {
        view_logs_response(response);
    } else {
        strcpy(response, "INVALID REQUEST\n");
    }

    send(sock, response, strlen(response), 0);
    close(sock);
    pthread_exit(NULL);
}

int main() {
    int server_socket, new_socket;
    struct sockaddr_in server_addr;
    int opt = 1;
    int addrlen = sizeof(server_addr);

    initialize_flights();

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_socket, 5);
    printf("Server started. Waiting for connections...\n");

    while (1) {
        new_socket = accept(server_socket, (struct sockaddr*)&server_addr, (socklen_t*)&addrlen);
        if (new_socket < 0) {
            perror("Accept failed");
            continue;
        }

        pthread_t tid;
        int* new_sock = malloc(sizeof(int));
        *new_sock = new_socket;
        pthread_create(&tid, NULL, client_handler, (void*)new_sock);
        pthread_detach(tid);
    }

    sem_destroy(&flight_sem);
    close(server_socket);
    return 0;
}