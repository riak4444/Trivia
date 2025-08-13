/*******************************************************************************
 * Name        : client.c
 * Author      : Ria Konar
 * Pledge      : I pledge my honor that I have abided by the Stevens Honor System.
 ******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/select.h>

void parse_connect(int argc, char** argv, int *server_fd) {
    char* ip_address = "127.0.0.1";
    int port_number = 25555;
    int opt;

    // parse arguments from command line using getopt()
    while((opt = getopt(argc, argv, "i:p:h")) != -1) {
        switch(opt) {
            case 'i':
                // [-i IP_address]
                ip_address = optarg;
                break;
            case 'p':
                // [-p port_number]
                port_number = atoi(optarg); // string input number to int
                break;
            case 'h':
                // [-h] (help message)
                printf("Usage: %s [-i IP_address] [-p port_number] [-h]\n\n", argv[0]);
                printf("  -f question_file   Default to \"qshort.txt;\"\n");
                printf("  -i IP_address      Default to \"127.0.0.1;\"\n");
                printf("  -p port_number     Default to 25555;\n");
                printf("  -h                 Display this help info.\n");
                exit(EXIT_SUCCESS);
            case '?':
                // unknown flag passed
                printf("Error: Unknown option '-%c' receivved.\n", optopt);
                exit(EXIT_FAILURE);
        } // end switch
    } // end while

    // create a socket and connect it to the server
    // create socket to talk to the server
    *server_fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in server_addr;
    socklen_t addr_size = sizeof(server_addr);

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port_number);
    server_addr.sin_addr.s_addr = inet_addr(ip_address);
    
    // try to connect to the server
    connect(*server_fd, (struct sockaddr*) &server_addr, addr_size);
} // end parse_connect


int main(int argc, char** argv) {
    int server_fd;
    parse_connect(argc, argv, &server_fd);

    // player has to type their name
    char buffer[1024];
    ssize_t recvbytes = recv(server_fd, buffer, 1024, 0);
    buffer[recvbytes] = '\0';
    printf("%s", buffer);

    fgets(buffer, sizeof(buffer), stdin);
    buffer[strcspn(buffer, "\r\n")] = '\0'; // get rid of the new line (same as i did in the server)
    strcat(buffer, "\n");
    send(server_fd, buffer, strlen(buffer), 0);

    // game
    while(1) {
        fd_set active_fds;
        FD_ZERO(&active_fds);
        FD_SET(STDIN_FILENO, &active_fds);
        FD_SET(server_fd, &active_fds);

        int max_fd;
        if(server_fd > STDIN_FILENO) max_fd = server_fd;
        else max_fd = STDIN_FILENO;

        int ready = select(max_fd + 1, &active_fds, NULL, NULL, NULL);


        // server sent clinet
        if(FD_ISSET(server_fd, &active_fds)) {
            ssize_t recvbytes2 = recv(server_fd, buffer, 1024, 0);
            if(recvbytes2 <= 0) {
                break;
            }
            buffer[recvbytes2] = '\0';
            printf("%s", buffer); // print what was sent
            fflush(stdout);
            continue;
        }

        // user sent
        if(FD_ISSET(STDIN_FILENO, &active_fds)) {
            fgets(buffer, sizeof(buffer), stdin);
            buffer[strcspn(buffer, "\r\n")] = '\0'; // get rid of new line like in server.c
            size_t len = strlen(buffer);
            buffer[len]   = '\n'; // add newline character
            buffer[len+1] = '\0'; // null terminate
    
            (send(server_fd, buffer, len+1, 0) < 0);
        }
    } // end while

    close(server_fd);
    return 0;
} // end main