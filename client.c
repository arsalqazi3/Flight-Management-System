#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 12345

int main() {
    struct sockaddr_in server_addr;

    // Fill server address once
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // or replace with server IP

    while (1) {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock == -1) {
            perror("Socket creation failed");
            exit(EXIT_FAILURE);
        }

        if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            perror("Connection failed");
            close(sock);
            exit(EXIT_FAILURE);
        }

        // Menu
        printf("\n--- Server Flight Management ---\n");
        printf("1. Book Ticket\n");
        printf("2. Cancel Ticket\n");
        printf("3. View Flights\n");
        printf("4. Advanced Seat Selection\n");
        printf("5. Rebook (Waiting List)\n");
        printf("6. View Logs\n");
        printf("7. Exit\n");
        printf("Enter your choice: ");

        int choice;
        scanf("%d", &choice);

        char message[1024] = {0};

        if (choice == 1) {
            char flight_id[10], seat_id[10], name[100];
            printf("Enter Flight ID: ");
            scanf("%s", flight_id);
            printf("Enter Seat ID: ");
            scanf("%s", seat_id);
            printf("Enter Customer Name: ");
            scanf(" %[^\n]", name);
            sprintf(message, "BOOK %s %s %s", flight_id, seat_id, name);
        } 
        else if (choice == 2) {
            char flight_id[10], seat_id[10];
            printf("Enter Flight ID: ");
            scanf("%s", flight_id);
            printf("Enter Seat ID: ");
            scanf("%s", seat_id);
            sprintf(message, "CANCEL %s %s", flight_id, seat_id);
        } 
        else if (choice == 3) {
            strcpy(message, "VIEW");
        } 
        else if (choice == 4) {
            char flight_id[10], name[100];
            int class_choice;
            printf("Enter Flight ID: ");
            scanf("%s", flight_id);
            printf("Enter Customer Name: ");
            scanf(" %[^\n]", name);
            printf("Select Class: 1. Business (Seats A1-A3), 2. Economy (Seats A4-A10): ");
            scanf("%d", &class_choice);
            sprintf(message, "ADVANCE %s %d %s", flight_id, class_choice, name);
        } 
        else if (choice == 5) {
            char flight_id[10], name[100];
            printf("Enter Flight ID: ");
            scanf("%s", flight_id);
            printf("Enter Customer Name: ");
            scanf(" %[^\n]", name);
            sprintf(message, "REBOOK %s %s", flight_id, name);
        } 
        else if (choice == 6) {
            strcpy(message, "VIEWLOGS");
        } 
        else if (choice == 7) {
            printf("Exiting...\n");
            close(sock);
            exit(0);
        } 
        else {
            printf("Invalid choice!\n");
            close(sock);
            continue;
        }

        // Send the request
        send(sock, message, strlen(message), 0);
        printf("Request Sent: %s\n", message);

        // Step 1: Receive ACK
        char ack[1024] = {0};
        int ack_received = recv(sock, ack, sizeof(ack) - 1, 0);
        if (ack_received <= 0) {
            printf("Error: No ACK received from server.\n");
            close(sock);
            continue;
        }
        ack[ack_received] = '\0';
        printf("Server ACK: %s\n", ack);

        // Step 2: Receive full server response
        char response[4096] = {0};
        int total_received = 0;
        int bytes_received = 0;

        while ((bytes_received = recv(sock, response + total_received, sizeof(response) - total_received - 1, 0)) > 0) {
            total_received += bytes_received;
        }

        response[total_received] = '\0';

        if (total_received > 0) {
            printf("\nServer Response:\n%s\n", response);
        } else {
            //printf("\nError: No final response received from server.\n");
        }

        // Close socket after this request
        close(sock);
    }

    return 0;
}