
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <time.h>
#include <errno.h>

#define PORT 5000
#define MAX 1024
#define TIMEOUT 2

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

int recv_timeout(int sock, void *data, size_t size,
                 int seconds)
{
    char *p = data;
    size_t received = 0;
    struct timespec start, now;

    clock_gettime(CLOCK_MONOTONIC, &start);

    while (received < size) {
        clock_gettime(CLOCK_MONOTONIC, &now);

        long elapsed =
            (now.tv_sec - start.tv_sec) * 1000000L
            + (now.tv_nsec - start.tv_nsec) / 1000L;

        long remaining = seconds * 1000000L - elapsed;

        if (remaining <= 0)
            return 0;

        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sock, &readfds);

        struct timeval tv;

        tv.tv_sec = remaining / 1000000L;
        tv.tv_usec = remaining % 1000000L;

        int result = select(sock + 1, &readfds,
                            NULL, NULL, &tv);

        if (result < 0) {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (result == 0)
            return 0;

        ssize_t n = recv(sock, p + received,
                         size - received, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        received += n;
    }

    return 1;
}

int send_batch(int sock, Request *r, int count,
               const int indices[])
{
    if (!send_all(sock, &count, sizeof(count)))
        return 0;

    for (int i = 0; i < count; i++) {
        int absolute = indices[i];

        Frame f;

        f.seq = absolute % r->window;
        f.absolute = absolute;
        f.data = r->message[absolute];

        printf("Data sent: Frame %d, Message: %c\n",
               f.seq, f.data);

        if (!send_all(sock, &f, sizeof(f)))
            return 0;
    }

    return 1;
}

int run_go_back_n(int sock, Request *r)
{
    int base = 0;

    while (base < r->length) {
        int windowEnd = base + r->window;

        if (windowEnd > r->length)
            windowEnd = r->length;

        int count = windowEnd - base;
        int indices[MAX];

        for (int i = 0; i < count; i++)
            indices[i] = base + i;

        int acknowledged = 0;

        while (!acknowledged) {
            if (!send_batch(sock, r, count, indices))
                return 0;

            int received = 0;

            while (received < count) {
                Ack a;

                int result = recv_timeout(sock, &a,
                                          sizeof(a), TIMEOUT);

                if (result < 0) {
                    printf("Connection lost while waiting for ACK.\n");
                    return 0;
                }

                if (result == 0) {
                    printf("Timeout after %d seconds.\n",
                           TIMEOUT);
                    break;
                }

                received++;

                if (a.type == 1 &&
                    a.absolute > base &&
                    a.absolute <= windowEnd) {

                    printf("Cumulative ACK received: %d\n",
                           a.seq);

                    base = a.absolute;

                } else if (a.type == 1) {

                    printf("Duplicate ACK received: %d\n",
                           a.seq);
                }
            }

            if (base >= windowEnd) {
                acknowledged = 1;

                printf("Window acknowledged successfully.\n\n");

            } else {

                printf("Retransmitting outstanding frames.\n\n");
            }

            if (!acknowledged) {
                windowEnd = base + r->window;

                if (windowEnd > r->length)
                    windowEnd = r->length;

                count = windowEnd - base;

                for (int i = 0; i < count; i++)
                    indices[i] = base + i;
            }
        }
    }

    return 1;
}

int run_selective_repeat(int sock, Request *r)
{
    int start = 0;

    while (start < r->length) {
        int count = r->window;

        if (start + count > r->length)
            count = r->length - start;

        int pending[MAX];
        int pendingCount = count;

        for (int i = 0; i < count; i++)
            pending[i] = start + i;

        while (pendingCount > 0) {
            if (!send_batch(sock, r, pendingCount, pending))
                return 0;

            int acked[MAX] = {0};
            int received = 0;

            while (received < pendingCount) {
                Ack a;

                int result = recv_timeout(sock, &a,
                                          sizeof(a), TIMEOUT);

                if (result < 0) {
                    printf("Connection lost while waiting for ACK.\n");
                    return 0;
                }

                if (result == 0) {
                    printf("Timeout after %d seconds.\n",
                           TIMEOUT);
                    break;
                }

                received++;

                for (int i = 0; i < pendingCount; i++) {
                    if (!acked[i] && a.type == 1 &&
                        a.absolute == pending[i]) {

                        acked[i] = 1;

                        printf("ACK received: Frame %d\n",
                               a.seq);

                        break;
                    }
                }
            }

            int retryList[MAX];
            int retryCount = 0;

            for (int i = 0; i < pendingCount; i++) {
                if (!acked[i]) {
                    printf("Frame %d not acknowledged.\n",
                           pending[i] % r->window);

                    retryList[retryCount++] = pending[i];
                }
            }

            pendingCount = retryCount;

            for (int i = 0; i < retryCount; i++)
                pending[i] = retryList[i];

            if (pendingCount > 0)
                printf("Retransmitting only unacknowledged frames.\n\n");
        }

        printf("Window acknowledged successfully.\n\n");

        start += count;
    }

    return 1;
}

int main(void)
{
    int sock;
    struct sockaddr_in server;
    Request r;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("Socket");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0) {

        perror("Connection failed");
        close(sock);
        return 1;
    }

    printf("Connected to server.\n");

    while (1) {
        memset(&r, 0, sizeof(r));

        printf("\n1. Go-Back-N ARQ\n");
        printf("2. Selective Repeat ARQ\n");
        printf("3. Exit\n");
        printf("Enter choice: ");

        fflush(stdout);

        if (scanf("%d", &r.choice) != 1) {
            int ch;

            while ((ch = getchar()) != '\n' && ch != EOF)
                ;

            printf("Invalid choice.\n");
            continue;
        }

        if (r.choice < 1 || r.choice > 3) {
            printf("Invalid choice. Try again.\n");
            continue;
        }

        if (!send_all(sock, &r, sizeof(r))) {
            printf("Failed to send choice.\n");
            break;
        }

        if (r.choice == 3) {
            printf("Exiting.\n");
            break;
        }

        getchar();

        printf("Enter message: ");

        if (!fgets(r.message, sizeof(r.message), stdin))
            break;

        r.message[strcspn(r.message, "\n")] = '\0';
        r.length = (int)strlen(r.message);

        if (r.length == 0) {
            printf("Message cannot be empty.\n");
            break;
        }

        printf("Enter window size: ");

        if (scanf("%d", &r.window) != 1 ||
            r.window < 1 || r.window > 100) {

            printf("Invalid window size.\n");
            break;
        }

        printf("Enter position of data loss (-1 for none): ");

        if (scanf("%d", &r.lostData) != 1 ||
            r.lostData < -1 || r.lostData >= r.length) {

            printf("Invalid data-loss position.\n");
            break;
        }

        printf("Enter position of ACK loss (-1 for none): ");

        if (scanf("%d", &r.lostACK) != 1 ||
            r.lostACK < -1 || r.lostACK >= r.length) {

            printf("Invalid ACK-loss position.\n");
            break;
        }

        printf("Enter position of out-of-order frame (-1 for none): ");

        if (scanf("%d", &r.outOfOrder) != 1 ||
            r.outOfOrder < -1 ||
            r.outOfOrder >= r.length) {

            printf("Invalid out-of-order position.\n");
            break;
        }

        if (!send_all(sock, &r, sizeof(r))) {
            printf("Failed to send request.\n");
            break;
        }

        printf("\n%s ARQ started. Timeout: %d seconds.\n\n",
               r.choice == 1 ? "Go-Back-N" : "Selective Repeat",
               TIMEOUT);

        int success;

        if (r.choice == 1)
            success = run_go_back_n(sock, &r);
        else
            success = run_selective_repeat(sock, &r);

        int end = 0;

        if (!send_all(sock, &end, sizeof(end))) {
            printf("Failed to finish transmission.\n");
            break;
        }

        if (!success) {
            printf("Connection lost or transmission failed.\n");
            break;
        }

        printf("Transmission completed successfully.\n");
    }

    close(sock);

    return 0;
}