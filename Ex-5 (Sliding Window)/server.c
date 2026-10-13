
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>

#define PORT 5000
#define MAX 1024
#define BACKLOG 5

typedef struct {
    int choice;
    int length;
    int window;
    int lostData;
    int lostACK;
    int outOfOrder;
    char message[MAX];
} Request;

typedef struct {
    int seq;
    int absolute;
    char data;
} Frame;

typedef struct {
    int type;
    int seq;
    int absolute;
} Ack;

int send_all(int sock, const void *data, size_t size)
{
    const char *p = data;
    size_t sent = 0;

    while (sent < size) {
        ssize_t n = send(sock, p + sent, size - sent, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return 0;

        sent += n;
    }

    return 1;
}

int recv_all(int sock, void *data, size_t size)
{
    char *p = data;
    size_t received = 0;

    while (received < size) {
        ssize_t n = recv(sock, p + received,
                         size - received, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return 0;

        received += n;
    }

    return 1;
}

int process_window(int sock, Request *r, int count,
                   int *expected, int *lostDataDone,
                   int *lostACKDone, int *outOfOrderDone)
{
    if (count < 1 || count > MAX)
        return 0;

    for (int i = 0; i < count; i++) {
        Frame f;

        if (!recv_all(sock, &f, sizeof(f)))
            return 0;

        int sendAck = 1;
        Ack a;

        if (r->choice == 1) {
            if (f.absolute == r->lostData &&
                !*lostDataDone) {

                *lostDataDone = 1;
                printf("Data lost: Frame %d\n", f.seq);

            } else if (f.absolute == r->outOfOrder &&
                       !*outOfOrderDone) {

                *outOfOrderDone = 1;
                printf("Out-of-order frame discarded: %d\n",
                       f.seq);

            } else if (f.absolute == *expected) {

                printf("Frame %d received: %c\n",
                       f.seq, f.data);

                (*expected)++;

            } else if (f.absolute < *expected) {

                printf("Duplicate frame received: %d\n",
                       f.seq);

            } else {

                printf("Frame %d discarded; expected %d\n",
                       f.seq, *expected % r->window);
            }

            a.type = 1;
            a.absolute = *expected;
            a.seq = *expected % r->window;

            printf("Cumulative ACK sent: %d\n", a.seq);

        } else {

            if (f.absolute == r->lostData &&
                !*lostDataDone) {

                *lostDataDone = 1;
                printf("Data lost: Frame %d\n", f.seq);
                sendAck = 0;

            } else {

                if (f.absolute == r->outOfOrder &&
                    !*outOfOrderDone) {

                    *outOfOrderDone = 1;
                    printf("Out-of-order frame received: %d\n",
                           f.seq);

                } else {

                    printf("Frame %d received: %c\n",
                           f.seq, f.data);
                }

                a.type = 1;
                a.seq = f.seq;
                a.absolute = f.absolute;

                printf("ACK sent: Frame %d\n", a.seq);
            }
        }

        if (sendAck &&
            f.absolute == r->lostACK &&
            !*lostACKDone) {

            *lostACKDone = 1;

            printf("ACK for Frame %d deliberately lost.\n",
                   f.seq);

            sendAck = 0;
        }

        if (sendAck && !send_all(sock, &a, sizeof(a)))
            return 0;
    }

    printf("\n");
    return 1;
}

int main(void)
{
    int server_fd, client_fd;
    struct sockaddr_in address;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("Socket");
        return 1;
    }

    int opt = 1;

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&address, 0, sizeof(address));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) < 0) {

        perror("Bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, BACKLOG) < 0) {
        perror("Listen");
        close(server_fd);
        return 1;
    }

    printf("Server listening on port %d...\n", PORT);

    socklen_t addrlen = sizeof(address);

    client_fd = accept(server_fd,
                       (struct sockaddr *)&address, &addrlen);

    if (client_fd < 0) {
        perror("Accept");
        close(server_fd);
        return 1;
    }

    printf("Client connected.\n");

    while (1) {
        Request r;

        if (!recv_all(client_fd, &r, sizeof(r)))
            break;

        if (r.choice == 3) {
            printf("Client selected Exit.\n");
            break;
        }

        if (r.choice != 1 && r.choice != 2) {
            printf("Invalid choice received.\n");
            break;
        }

        printf("\nSelected algorithm: %s\n",
               r.choice == 1 ? "Go-Back-N ARQ" :
                               "Selective Repeat ARQ");

        fflush(stdout);

        if (!recv_all(client_fd, &r, sizeof(r)))
            break;

        r.message[MAX - 1] = '\0';

        int expected = 0;
        int lostDataDone = 0;
        int lostACKDone = 0;
        int outOfOrderDone = 0;
        int valid = 1;

        while (1) {
            int count;

            if (!recv_all(client_fd, &count, sizeof(count))) {
                valid = 0;
                break;
            }

            if (count == 0)
                break;

            if (!process_window(client_fd, &r, count,
                                &expected, &lostDataDone,
                                &lostACKDone, &outOfOrderDone)) {
                valid = 0;
                break;
            }
        }

        if (!valid) {
            printf("Connection closed or transmission failed.\n");
            break;
        }

        printf("Transmission completed.\n");
    }

    close(client_fd);
    close(server_fd);

    printf("Server stopped.\n");

    return 0;
}