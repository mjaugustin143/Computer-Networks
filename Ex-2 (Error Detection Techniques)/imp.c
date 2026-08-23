#include "head.h"

int nparity = 0;
int nchecksum = 0;
int count;

void readFile(char* file) {
    FILE* fp = fopen(file, "r");
    if (fp == NULL) {
        printf("file is empty");
        return;
    }
    count = 0;
    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        if (ch != '\n' && ch != '\r') {
            count++;
        }
    }
    fseek(fp, 0, SEEK_SET);
    nparity = count / PARITYBYTE;
    if (count % PARITYBYTE != 0) {
        nparity = nparity + 1;
    }
    nchecksum = count / CHECKSUMBYTE;
    if (count % CHECKSUMBYTE != 0) {
        nchecksum = nchecksum + 1;
    }
    fclose(fp);
}

void twoDParitySender(char* ipfile) {
    FILE *fp = fopen(ipfile, "r");
    if (fp == NULL) {
        printf("File not exist\n");
        return;
    }
    char* data = (char*)malloc((count * 2 + 1) * sizeof(char));
    if (data == NULL) {
        fclose(fp);
        printf("Memory allocation failed\n");
        return;
    }
    if (fgets(data, count * 2, fp) == NULL) {
        fclose(fp);
        free(data);
        return;
    }
    data[strcspn(data, "\n")] = '\0';
    fclose(fp);
    int len = strlen(data);
    int i;
    char *parityData = (char*)malloc((count * 2 + 1) * sizeof(char));
    int p = 0;
    int ones = 0;
    int bits = 0;
    for (i = 0; i < len; i++) {
        parityData[p++] = data[i];
        if (data[i] == '1') {
            ones = ones + 1;
        }
        bits++;
        if (bits == 7) {
            if (ones % 2 == 0)
                parityData[p++] = '1';
            else
                parityData[p++] = '0';
            ones = 0;
            bits = 0;
        }
    }
    if (bits != 0) {
        while (bits < 7) {
            parityData[p++] = '0';
            bits++;
        }
        if (ones % 2 == 0)
            parityData[p++] = '1';
        else
            parityData[p++] = '0';
    }
    parityData[p] = '\0';
    int col, row;
    for (col = 0; col < 8; col++) {
        int ones = 0;
        for (row = 0; row < nparity; row++) {
            if (parityData[row * 8 + col] == '1') {
                ones++;
            }
        }
        if (ones % 2 == 0) {
            parityData[p++] = '1';
        } else {
            parityData[p++] = '0';
        }
    }
    parityData[p] = '\0';
    FILE *fp1 = fopen("twodsent.txt", "w");
    if (fp1 == NULL) {
        printf("Cannot create output file\n");
        free(data);
        free(parityData);
        return;
    }
    fputs(parityData, fp1);
    fclose(fp1);
    free(data);
    free(parityData);
    return;
}

void twoDParityReceiver(char* ipfile) {
    FILE* fp = fopen(ipfile, "r");
    if (fp == NULL) {
        printf("File not exist\n");
        return;
    }
    char* data = (char*)malloc((count * 2 + 1) * sizeof(char));
    if (data == NULL) {
        printf("Memory is not allocated\n");
        fclose(fp);
        return;
    }
    if (fgets(data, count * 2, fp) == NULL) {
        printf("Cannot read file\n");
        fclose(fp);
        free(data);
        return;
    }
    fclose(fp);
    data[strcspn(data, "\n")] = '\0';
    int row, col;
    int rowError = 0;
    int colError = 0;
    for (row = 0; row < nparity; row++) {
        int ones = 0;
        for (col = 0; col < 8; col++) {
            if (data[row * 8 + col] == '1') {
                ones++;
            }
        }
        if (ones % 2 == 0) {
            rowError = 1;
            printf("Row %d parity error\n", row + 1);
        }
    }
    for (col = 0; col < 8; col++) {
        int ones = 0;
        for (row = 0; row < nparity + 1; row++) {
            if (data[row * 8 + col] == '1') {
                ones++;
            }
        }
        if (ones % 2 == 0) {
            colError = 1;
            printf("column %d parity error\n", col + 1);
        }
    }
    if (rowError == 0 && colError == 0) {
        printf("No Error Detected\n");
    } else {
        printf("Error Detected\n");
    }
    free(data);
}

void CheckSumSender(char* ipfile) {
    FILE *fp = fopen(ipfile, "r");
    if (fp == NULL) {
        printf("File does not exist\n");
        return;
    }

    char* data = (char*)malloc((count + 1) * sizeof(char));
    if (data == NULL) {
        fclose(fp);
        printf("Memory allocation failed\n");
        return;
    }

    int idx = 0, ch;
    while ((ch = fgetc(fp)) != EOF && idx < count) {
        if (ch != '\n' && ch != '\r') {
            data[idx++] = ch;
        }
    }
    data[idx] = '\0';
    fclose(fp);

    int current_sum = 0;
    int block, bit;

    for (block = 0; block < nchecksum; block++) {
        int block_val = 0;
        for (bit = 0; bit < 8; bit++) {
            int pos = block * 8 + bit;
            char b = (pos < count) ? data[pos] : '0';
            block_val = (block_val << 1) | (b - '0');
        }

        current_sum += block_val;

        while (current_sum > 255) {
            current_sum = (current_sum & 0xFF) + (current_sum >> 8);
        }
    }

    int checksum_val = (~current_sum) & 0xFF;

    FILE *fp_out = fopen("checksumsent.txt", "w");
    if (fp_out == NULL) {
        printf("Cannot create output file\n");
        free(data);
        return;
    }

    fputs(data, fp_out);

    int total_data_bits = nchecksum * 8;
    for (int p = count; p < total_data_bits; p++) {
        fputc('0', fp_out);
    }

    for (bit = 7; bit >= 0; bit--) {
        char checksum_bit = ((checksum_val >> bit) & 1) ? '1' : '0';
        fputc(checksum_bit, fp_out);
    }

    fclose(fp_out);
    free(data);
}

void CheckSumReceiver(char* ipfile) {
    FILE *fp = fopen(ipfile, "r");
    if (fp == NULL) {
        printf("File does not exist\n");
        return;
    }

    int total_bits = (nchecksum + 1) * 8;
    char* data = (char*)malloc((total_bits + 1) * sizeof(char));

    if (data == NULL) {
        printf("Memory allocation failed\n");
        fclose(fp);
        return;
    }

    int idx = 0, ch;
    while ((ch = fgetc(fp)) != EOF && idx < total_bits) {
        if (ch != '\n' && ch != '\r') {
            data[idx++] = ch;
        }
    }
    data[idx] = '\0';
    fclose(fp);

    int current_sum = 0;
    int block, bit;
    int total_blocks = nchecksum + 1;

    for (block = 0; block < total_blocks; block++) {
        int block_val = 0;
        for (bit = 0; bit < 8; bit++) {
            int pos = block * 8 + bit;
            block_val = (block_val << 1) | (data[pos] - '0');
        }

        current_sum += block_val;

        while (current_sum > 255) {
            current_sum = (current_sum & 0xFF) + (current_sum >> 8);
        }
    }

    int final_result = (~current_sum) & 0xFF;

    if (final_result == 0) {
        printf("Checksum: No Error Detected\n");
    } else {
        printf("Checksum: Error Detected\n");
    }

    free(data);
}

static void computeCRC16(const char *data_str, char *remainder_out) {
    const char poly[] = "10001000000100001";
    int data_len = strlen(data_str);

    char *temp = (char*)malloc(data_len + 1);
    strcpy(temp, data_str);

    for (int i = 0; i <= data_len - 16 - 1; i++) {
        if (temp[i] == '1') {
            for (int j = 0; j < 17; j++) {
                temp[i + j] = (temp[i + j] == poly[j]) ? '0' : '1';
            }
        }
    }

    strncpy(remainder_out, &temp[data_len - 16], 16);
    remainder_out[16] = '\0';

    free(temp);
}

void CRCSender(char* ipfile) {
    FILE *fp = fopen(ipfile, "r");
    if (fp == NULL) {
        printf("File does not exist\n");
        return;
    }

    FILE *fp_out = fopen("crcsent.txt", "w");
    if (fp_out == NULL) {
        printf("Cannot create output file crcsent.txt\n");
        fclose(fp);
        return;
    }

    char frame[1024];
    while (fscanf(fp, "%1023s", frame) == 1) {
        int total_len = strlen(frame);

        if (total_len < 48) continue;

        int payload_len = total_len - 16;
        char *payload = (char*)malloc(payload_len + 1);

        strncpy(payload, frame + 8, payload_len);
        payload[payload_len] = '\0';

        char remainder[17];
        computeCRC16(payload, remainder);

        int fcs_start = total_len - 24;
        strncpy(frame + fcs_start, remainder, 16);

        fprintf(fp_out, "%s\n", frame);

        free(payload);
    }

    fclose(fp);
    fclose(fp_out);
}

void CRCReceiver(char* ipfile) {
    FILE *fp = fopen(ipfile, "r");
    if (fp == NULL) {
        printf("File does not exist\n");
        return;
    }

    char frame[1024];
    int frame_num = 1;

    while (fscanf(fp, "%1023s", frame) == 1) {
        int total_len = strlen(frame);
        if (total_len < 48) continue;

        int payload_len = total_len - 16;
        char *payload = (char*)malloc(payload_len + 1);

        strncpy(payload, frame + 8, payload_len);
        payload[payload_len] = '\0';

        char remainder[17];
        computeCRC16(payload, remainder);

        int error = 0;
        for (int i = 0; i < 16; i++) {
            if (remainder[i] != '0') {
                error = 1;
                break;
            }
        }

        if (error == 0) {
            printf("CRC Frame %d: No Error Detected\n", frame_num);
        } else {
            printf("CRC Frame %d: Error Detected\n", frame_num);
        }

        free(payload);
        frame_num++;
    }

    fclose(fp);
}