#include "head.h"

int main() {
    int choice;

    while (1) {
        printf("\n=========================================\n");
        printf("        HAMMING CODE MODULE              \n");
        printf("=========================================\n");
        printf(" 1. Run Hamming Sender\n");
        printf(" 2. Run Hamming Receiver (Check/Correct)\n");
        printf(" 3. Exit\n");
        printf("=========================================\n");
        printf("Enter your choice (1-3): ");

        if (scanf("%d", &choice) != 1) {
            break;
        }

        switch (choice) {
            case 1:
                readInputFile("input.txt");
                if (data_count == 0) {
                    printf("Error: 'input.txt' has no valid data bits!\n");
                } else {
                    HammingSender("input.txt");
                }
                break;

            case 2:
                printf("\n--- Reading 'hammingsent.txt' ---\n");
                HammingReceiver("hammingsent.txt");
                break;

            case 3:
                printf("Exiting program.\n");
                return 0;

            default:
                printf("Invalid choice. Please select 1, 2, or 3.\n");
        }
    }

    return 0;
}