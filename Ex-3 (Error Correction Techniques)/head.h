#ifndef HEAD_H
#define HEAD_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern int data_count;

void readInputFile(const char* file);
void HammingSender(const char* ipfile);
void HammingReceiver(const char* ipfile);

#endif