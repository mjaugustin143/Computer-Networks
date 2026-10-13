#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 5000
#define BUFFER_SIZE 256

int main() {
    int socid;
    int ch;
    struct sockaddr_in addr;

    socid = socket(AF_INET, SOCK_STREAM, 0);
    if (socid < 0) {
        printf("Socket not created\n");
        return 1;
    }

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);

    // Connect to local server (adjust IP if running on different machines)
    if (inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) <= 0) {
        printf("Invalid address/ Address not supported\n");
        return 1;
    }

    if (connect(socid, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        printf("Connection failed\n");
        return 1;
    }

    printf("Enter your choice:\n");
    printf("1. Retrieve file from server\n");
    printf("2. Transfer file to server\n");
    scanf("%d", &ch);

    // Send choice to server
    send(socid, &ch, sizeof(ch), 0);

    char msg[BUFFER_SIZE];
    printf("Enter file name: ");
    scanf("%s", msg);

    // Send filename to server
    send(socid, msg, BUFFER_SIZE, 0);

    if (ch == 1) { // Retrieve file from server
        FILE *fp1 = fopen(msg, "w");
        if (!fp1) {
            printf("Error opening local file for writing.\n");
            close(socid);
            return 1;
        }

        char c;
        while (recv(socid, &c, 1, 0) > 0) {
            // Check for termination marker or buffer ending
            // (Assumes straightforward byte stream handling)
            fputc(c, fp1);
        }

        printf("File retrieved successfully.\n");
        fclose(fp1);

    } else if (ch == 2) { // Transfer file to server
        FILE *fp2 = fopen(msg, "r");
        if (!fp2) {
            printf("File does not exist locally.\n");
            close(socid);
            return 1;
        }

        int c;
        while ((c = fgetc(fp2)) != EOF) {
            char temp = (char)c;
            send(socid, &temp, 1, 0);
        }

        fclose(fp2);
        printf("File transferred successfully.\n");
    }

    close(socid);
    return 0;
}