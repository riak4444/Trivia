/*******************************************************************************
 * Name        : server.c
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

#define max_conn 3

// structure to store each question entry
struct Entry {
    char prompt[1024];
    char options[3][50];
    int answer_idx;
};

// structure for player information
struct Player {
    int fd;
    int score;
    char name[128];
};

int read_questions(struct Entry* arr, char* filename) {
    // reads the question database
    // arr: array of question entries
    // filename: path to question database file

    FILE *fp = fopen(filename, "r"); // open file for reading
    if(fp == NULL) {
        fprintf(stderr, "fopen error");
        return -1;
    }

    char* line = NULL; // the line to be read -- memory allocated
    size_t len = 0; // length of the line being read
    ssize_t nread = getline(&line, &len, fp); // for reading each line
    int count = 0; // for number of questions

    while(count < 50) {
        // no more than 50 questions
        // read the prompt (question)
        while(strcmp(line, "\n") == 0 && nread != -1) {
            nread = getline(&line, &len, fp);
        } // end inner while

        if (nread > 0 && line[nread - 1] == '\n') {
            line[nread - 1] = '\0';
        }
        strncpy(arr[count].prompt, line, sizeof(arr[count].prompt));
        arr[count].prompt[sizeof(arr[count].prompt) - 1] = '\0';

        // next line
        // read the options (three answer choices separated by spaces)
        if((nread = getline(&line, &len, fp)) == -1) break;
        if (nread > 0 && line[nread - 1] == '\n') {
            line[nread - 1] = '\0';
        }
        char* tok = strtok(line, " "); // note: more efficient to handle spacing stuff
        for(int i = 0; i < 3; i++) {
            if(tok) {
                strncpy(arr[count].options[i], tok, sizeof(arr[count].options[i]));
                arr[count].options[i][sizeof(arr[count].options[i]) - 1] = '\0';
                tok = strtok(NULL, " ");
            }
            else {
                arr[count].options[i][0] = '\0';
            }
        } // end for

        // next line
        // read answer
        if((nread = getline(&line, &len, fp)) == -1) break;
        if (nread > 0 && line[nread - 1] == '\n') {
            line[nread - 1] = '\0';
        }
        arr[count].answer_idx = 0;
        for(int i = 0; i < 3; i++) {
            if(strcmp(line, arr[count].options[i]) == 0) {
                arr[count].answer_idx = i;
            }
        }
        nread = getline(&line, &len, fp);
        // got through one question entry
        count++; // increment question count
    } // end outer while

    free(line); // free allocated memory for the line
    fclose(fp); // close the file
    return count; // return actual number of question entries read from file
} // end read_questions



int main(int argc, char** argv) {
    char* question_file = "qshort.txt";
    char* ip_address = "127.0.0.1";
    int port_number = 25555;
    int opt;

    // parse arguments from command line using getopt()
    while((opt = getopt(argc, argv, "f:i:p:h")) != -1) {
        switch(opt) {
            case 'f':
                // [-f question_file]
                question_file = optarg;
                break;
                break;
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
                printf("Usage: %s [-f question_file] [-i IP_address] [-p port_number] [-h]\n\n", argv[0]);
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


    // create a server socket, bind it, and listen
    int server_fd;
    int client_fd;
    struct sockaddr_in server_addr;
    struct sockaddr_in in_addr;
    socklen_t addr_size = sizeof(in_addr);

    // create socket and set up socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port_number);
    server_addr.sin_addr.s_addr = inet_addr(ip_address);

    // bind the file descriptor with address structure so clients can find the address
    bind(server_fd, (struct sockadrr *) &server_addr, sizeof(server_addr));

    // listen to at most 3 incoming connections
    if(listen(server_fd, max_conn) == 0) printf("Welcome to 392 Trivia!\n");


    // read the question database (max 50 questions)
    struct Entry questions[50];
    int num_qs = read_questions(questions, question_file);


    // accept players (max 3)
    struct Player players[max_conn];
    int num_pls = 0;

    while(1) {
        struct sockaddr_in pl_addr;
        socklen_t pl_addr_size = sizeof(pl_addr);

        client_fd = accept(server_fd, (struct sockaddr*) &pl_addr, &pl_addr_size);

        if(num_pls >= 3) {
            // maximal number of players has been reached
            printf("Max connection reached!\n");
            close(client_fd);
            continue;
        }

        // still empty spot(s) for players
        printf("New connection detected!\n");

        // send message to the player (asking for their name)
        const char* message = "Please type your name:\n";
        send(client_fd, message, strlen(message), 0);

        // print mesage to screen: Hi <Name>!
        char buffer[1024];
        ssize_t recvbytes = recv(client_fd, buffer, 1024, 0);
        buffer[recvbytes] = '\0';
        if (recvbytes <= 0) {
            // player quits their program
            printf("Lost connection!\n");
            close(client_fd);
            continue;
        }
        
        buffer[strcspn(buffer, "\r\n")] = '\0'; // without this was going to next line
        printf("Hi %s!\n", buffer);

        players[num_pls].fd = client_fd;
        players[num_pls].score = 0;
        strncpy(players[num_pls].name, buffer, sizeof(players[num_pls].name));
        players[num_pls].name[sizeof(players[num_pls].name)-1] = '\0';

        num_pls++;
        if(num_pls == max_conn) {
            // last player has typed their name and has been recieved in server
            //printf("Max connection reached!\n");
            printf("The game starts now!\n");
            break;
        }
    } // end while

    // start the game
    for(int i = 0; i < num_qs; i++) {
        // print question and options to screen (server)
        // question
        printf("Question: %d: %s\n", i+1, questions[i].prompt);
        // options
        for(int p = 0; p < max_conn; p++) {
            printf("%d: %s\n", p+1, questions[i].options[p]);
        }

        // print question and options on player's terminal
        char buf[1024];
        int nbytes = snprintf(buf, sizeof(buf), "Question: %d: %s\nPress 1: %s\nPress 2: %s\nPress 3: %s\n", i+1, questions[i].prompt, questions[i].options[0], questions[i].options[1], questions[i].options[2]);
        // write data to players
        for(int p = 0; p < max_conn; p++) {
            send(players[p].fd, buf, nbytes, 0);
        }

        // get the first player's answer and adjust their score (+1 if right; -1 if wrong)
        // doing it in main instead of in separate function pref_fds() like it textbook
        fd_set active_fds;
        FD_ZERO(&active_fds); // empty
        int max_fd = 0; // to get largest file descriptor value among the ones we are monitoring
        for(int j = 0; j < num_pls; j++) {
            if(players[j].fd > -1) {
                FD_SET(players[j].fd, &active_fds); // add file descriptor to set
                if(players[j].fd > max_fd) max_fd = players[j].fd;
            }
        } // end inner for

        // halts here until one of the monitored file descriptors becomes ready
        select(max_fd + 1, &active_fds, NULL, NULL, NULL);

        int breakout = 0;

        // see which player answered
        for(int j = 0; j < num_pls; j++) {
            if(FD_ISSET(players[j].fd, &active_fds)) {
                // first answered player
                char buf2[1024];
                ssize_t recvbytes2 = recv(players[j].fd, buf2, 1024, 0);
                if (recvbytes2 <= 0) {
                    // player quits their program
                    printf("Lost connection!\n");
                    for(int p = 0; p < max_conn; p++) {
                        close(players[p].fd);
                    }
                    breakout = 1;
                    break;
                }
                else {
                    buf2[recvbytes2] = '\0';
                    int answer = atoi(buf2); // player's answer option number
                    // if player was correct
                    if(answer-1 == questions[i].answer_idx) players[j].score += 1; // increment their score
                    // if player was wrong
                    else {
                        if(players[j].score > 0) players[j].score -= 1; // decrement their score
                    }
                }
                break; // don't have to check the other players
            } // end if
        } // end inner for

        if(breakout) break;

        // display the correct answer of the screen and also broadcase it to all the players
        // display on screen
        char* corr_ans = questions[i].options[questions[i].answer_idx];
        printf("Correct answer: %s\n", corr_ans);
        for(int p = 0; p < max_conn; p++) {
            printf("%s's score: %d\n", players[p].name, players[p].score);
        }

        // display for all players
        char correct_answer[1024];
        int nbytes_ans = snprintf(correct_answer, sizeof(correct_answer), "Correct answer: %s\n", corr_ans);
        for(int p = 0; p < max_conn; p++) {
            send(players[p].fd, correct_answer, nbytes_ans, 0);
        }

        // move on to next question
    } // end for

    // determine the highest score
    int highest = 0;
    for(int i = 0; i < 3; i++) {
        if(players[i].score > highest) {
            highest = players[i].score;
        }
    }

    // print winning message
    for(int i = 0; i < 3; i++) {
        if(players[i].score == highest) {
            printf("Congrats, %s\n", players[i].name);
        }
    }

    // close file descriptors
    for(int p = 0; p < max_conn; p++) {
        close(players[p].fd);
    }

    close(server_fd);
    return 0;
} // end main