#include <netinet/in.h>   // sockaddr_in
#include <arpa/inet.h>    // inet_pton
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>       // close
#include <sys/socket.h>
#include <sys/types.h>

#define PORT 9001
#define MAX_COMMAND_LINE_LEN 1024

// Read a non-empty line, strip trailing '\n'
static char* getCommandLine(char *command_line) {
    do {
        if ((fgets(command_line, MAX_COMMAND_LINE_LEN, stdin) == NULL) && ferror(stdin)) {
            perror("fgets");
            exit(1);
        }
        if (feof(stdin)) {  // Ctrl+D
            // behave like "exit"
            strcpy(command_line, "exit");
            break;
        }
    } while (command_line[0] == '\n');  // ignore blank line

    size_t len = strlen(command_line);
    if (len > 0 && command_line[len - 1] == '\n') command_line[len - 1] = '\0';
    return command_line;
}

int main(void) {
    int sockID = socket(AF_INET, SOCK_STREAM, 0);
    if (sockID < 0) { perror("socket"); return 1; }

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port   = htons(PORT);

    // Connect to localhost
    if (inet_pton(AF_INET, "127.0.0.1", &servAddr.sin_addr) != 1) {
        fprintf(stderr, "inet_pton failed\n");
        return 1;
    }

    if (connect(sockID, (struct sockaddr*)&servAddr, sizeof(servAddr)) == -1) {
        perror("connect");
        close(sockID);
        return 1;
    }

    char input[MAX_COMMAND_LINE_LEN];
    char parseBuf[MAX_COMMAND_LINE_LEN];
    char responseData[MAX_COMMAND_LINE_LEN];

    puts("Type 'menu' to see commands. Type 'exit' to quit.");

    for (;;) {
        printf("Enter Command (or menu): ");
        fflush(stdout);

        getCommandLine(input);

        // Make a parsing copy so we don't destroy the original to send
        strncpy(parseBuf, input, sizeof(parseBuf) - 1);
        parseBuf[sizeof(parseBuf) - 1] = '\0';

        char *tok = strtok(parseBuf, " ");
        if (!tok) continue;

        if (strcmp(tok, "menu") == 0) {
            printf(
                "COMMANDS:\n"
                "---------\n"
                "1. print\n"
                "2. get_length\n"
                "3. add_back <value>\n"
                "4. add_front <value>\n"
                "5. add_position <index> <value>\n"
                "6. remove_back\n"
                "7. remove_front\n"
                "8. remove_position <index>\n"
                "9. get <index>\n"
                "10. exit\n"
            );
            continue; // don't send 'menu' to server
        }

        if (strcmp(tok, "exit") == 0) {
            // tell server to clean up, then quit
            ssize_t s = send(sockID, "exit", 4, 0);
            if (s < 0) perror("send");
            break;
        }

        // Send the original command line to the server
        ssize_t sent = send(sockID, input, strlen(input), 0);
        if (sent < 0) { perror("send"); break; }

        // Receive server response
        ssize_t n = recv(sockID, responseData, sizeof(responseData) - 1, 0);
        if (n < 0) { perror("recv"); break; }
        if (n == 0) { puts("\nServer closed connection."); break; }
        responseData[n] = '\0';

        printf("\nSERVER RESPONSE: %s\n", responseData);
    }

    close(sockID);
    return 0;
}