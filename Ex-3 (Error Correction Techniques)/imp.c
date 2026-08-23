#include "head.h"

int data_count = 0;

void readInputFile(const char* file) {
    FILE* fp = fopen(file, "r");
    if (fp == NULL) {
        printf("Error: Input file does not exist.\n");
        return;
    }

    data_count = 0;
    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        if (ch == '0' || ch == '1') {
            data_count++;
        }
    }
    fclose(fp);
}

void HammingSender(const char* ipfile) {
    FILE *fp = fopen(ipfile, "r");
    if (fp == NULL) {
        printf("Error: Cannot open input file\n");
        return;
    }

    char *data = (char*)malloc((data_count + 1) * sizeof(char));
    if (data == NULL) {
        printf("Memory allocation failed\n");
        fclose(fp);
        return;
    }

    int idx = 0, ch;
    while ((ch = fgetc(fp)) != EOF && idx < data_count) {
        if (ch == '0' || ch == '1') {
            data[idx++] = ch;
        }
    }
    data[idx] = '\0';
    fclose(fp);

    int m = idx;
    int r = 0;

    while ((1 << r) < (m + r + 1)) {
        r++;
    }

    int total_len = m + r;

    char *code = (char*)malloc((total_len + 1) * sizeof(char));

    int data_idx = 0;
    for (int i = 1; i <= total_len; i++) {
        if ((i & (i - 1)) == 0) {
            code[i] = '0';
        } else {
            code[i] = data[data_idx++];
        }
    }

    for (int i = 0; i < r; i++) {
        int p_pos = 1 << i;
        int ones = 0;

        for (int j = 1; j <= total_len; j++) {
            if (j & p_pos) {
                if (code[j] == '1') {
                    ones++;
                }
            }
        }

        if (ones % 2 != 0) {
            code[p_pos] = '1';
        } else {
            code[p_pos] = '0';
        }
    }

    FILE *fp_out = fopen("hammingsent.txt", "w");
    if (fp_out == NULL) {
        printf("Error: Cannot create output file\n");
        free(data);
        free(code);
        return;
    }

    for (int i = 1; i <= total_len; i++) {
        fputc(code[i], fp_out);
    }
    fclose(fp_out);

    printf("[SENDER SUCCESS]\n");
    printf(" Data Bits (m): %d\n Redundant Bits (r): %d\n Total Frame Length: %d bits\n", m, r, total_len);
    printf(" Encoded message written to 'hammingsent.txt'\n");

    free(data);
    free(code);
}

void HammingReceiver(const char* ipfile) {
    FILE *fp = fopen(ipfile, "r");
    if (fp == NULL) {
        printf("Error: Sent file does not exist\n");
        return;
    }

    char temp_buf[1024];
    int total_len = 0, ch;

    while ((ch = fgetc(fp)) != EOF && total_len < 1023) {
        if (ch == '0' || ch == '1') {
            temp_buf[total_len++] = ch;
        }
    }
    fclose(fp);

    if (total_len == 0) {
        printf("Error: File is empty or has no valid bits\n");
        return;
    }

    char *code = (char*)malloc((total_len + 1) * sizeof(char));
    for (int i = 0; i < total_len; i++) {
        code[i + 1] = temp_buf[i];
    }

    int r = 0;
    while ((1 << r) <= total_len) {
        r++;
    }

    int error_pos = 0;

    for (int i = 0; i < r; i++) {
        int p_pos = 1 << i;
        int ones = 0;

        for (int j = 1; j <= total_len; j++) {
            if (j & p_pos) {
                if (code[j] == '1') {
                    ones++;
                }
            }
        }

        if (ones % 2 != 0) {
            error_pos += p_pos;
        }
    }

    if (error_pos == 0) {
        printf("\n[RECEIVER RESULT]: No Error Detected!\n");
    } else {
        printf("\n[RECEIVER RESULT]: Error detected at Bit Position %d (1-based index)!\n", error_pos);

        char original = code[error_pos];
        code[error_pos] = (original == '1') ? '0' : '1';
        printf(" Corrected Bit %d: '%c' -> '%c'\n", error_pos, original, code[error_pos]);

        FILE *fp_fix = fopen(ipfile, "w");
        if (fp_fix != NULL) {
            for (int i = 1; i <= total_len; i++) {
                fputc(code[i], fp_fix);
            }
            fclose(fp_fix);
            printf(" File '%s' has been updated with corrected data.\n", ipfile);
        }
    }

    free(code);
}