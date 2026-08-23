#include "head.h"

int main() {
    int choice;

    while (1) {
        printf("\n=========================================\n");
        printf("   ERROR DETECTION ALGORITHMS MENU\n");
        printf("=========================================\n");
        printf(" 1. Run 2D Parity Sender\n");
        printf(" 2. Run 2D Parity Receiver (twodsent.txt)\n");
        printf("-----------------------------------------\n");
        printf(" 3. Run Checksum Sender\n");
        printf(" 4. Run Checksum Receiver (checksumsent.txt)\n");
        printf("-----------------------------------------\n");
        printf(" 5. Run CRC-16 Sender\n");
        printf(" 6. Run CRC-16 Receiver (crcsent.txt)\n");
        printf("-----------------------------------------\n");
        printf(" 7. Exit\n");
        printf("=========================================\n");
        printf("Enter your choice (1-7): ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Exiting...\n");
            break;
        }

        switch (choice) {
            case 1:
                readFile("input.txt");
                twoDParitySender("input.txt");
                printf("\n[SUCCESS] 2D Parity generated and saved to 'twodsent.txt'.\n");
                break;

            case 2:
                readFile("input.txt");
                printf("\n--- Running 2D Parity Receiver ---\n");
                twoDParityReceiver("twodsent.txt");
                break;

            case 3:
                readFile("input.txt");
                CheckSumSender("input.txt");
                printf("\n[SUCCESS] Checksum generated and saved to 'checksumsent.txt'.\n");
                break;

            case 4:
                readFile("input.txt");
                printf("\n--- Running Checksum Receiver ---\n");
                CheckSumReceiver("checksumsent.txt");
                break;

            case 5:
                CRCSender("frames.txt");
                printf("\n[SUCCESS] CRC calculated and saved to 'crcsent.txt'.\n");
                break;

            case 6:
                printf("\n--- Running CRC Receiver ---\n");
                CRCReceiver("crcsent.txt");
                break;

            case 7:
                printf("\nExiting program.\n");
                return 0;

            default:
                printf("\nInvalid choice! Please select an option between 1 and 7.\n");
        }
    }

    return 0;
}