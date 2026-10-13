#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 5000
#define BUFFER_SIZE 256

int main() {
    int socid, ac;
    struct sockaddr_in addr;

    socid = socket(AF_INET, SOCK_STREAM, 0);
    if (socid < 0) {
        printf("Socket not created\n");
        return 1;
    }

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(socid, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        printf("Bind failed\n");
        return 1;
    }

    if (listen(socid, 5) < 0) {
        printf("Listen failed\n");
        return 1;
    }

    printf("Listening to Port %d...\n", PORT);

    while (1) {
        ac = accept(socid, NULL, NULL);
        if (ac < 0) {
            printf("Client not connected\n");
            continue;
        }

        int p = fork();
        if (p < 0) {
            perror("Fork failed");
            close(ac);
            continue;
        }

        if (p == 0) { // Child process
            close(socid); // Child doesn't need the listening socket

            int ch;
            if (recv(ac, &ch, sizeof(ch), 0) <= 0) {
                close(ac);
                exit(0);
            }

            char msg[BUFFER_SIZE];
            memset(msg, 0, BUFFER_SIZE);

            if (recv(ac, msg, BUFFER_SIZE, 0) <= 0) {
                close(ac);
                exit(0);
            }

            if (ch == 1) { // Server to Client (Retrieve)
                FILE *fp1 = fopen(msg, "r");
                if (!fp1) {
                    send(ac, "nofile", sizeof("nofile"), 0);
                    close(ac);
                    exit(0);
                }

                int c;
                while ((c = fgetc(fp1)) != EOF) {
                    char temp = (char)c;
                    send(ac, &temp, 1, 0);
                }
                send(ac, "end", sizeof("end"), 0);
                fclose(fp1);
                printf("File transferred to client.\n");

            } else if (ch == 2) { // Client to Server (Upload)
                FILE *fp2 = fopen(msg, "w");
                if (fp2) {
                    char c;
                    while (recv(ac, &c, 1, 0) > 0) {
                        if (c == '\0') break;
                        fputc(c, fp2);
                    }
                    fclose(fp2);
                    printf("File retrieved from client.\n");
                }
            }

            close(ac);
            exit(0);
        }
        else { // Parent process
            close(ac); // Parent closes the accepted socket and loops back to accept
        }
    }

    close(socid);
    return 0;
}