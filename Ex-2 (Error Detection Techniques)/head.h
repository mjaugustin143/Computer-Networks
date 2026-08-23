#ifndef HEAD_H
#define HEAD_H

#define PARITYBYTE 7
#define CHECKSUMBYTE 8

#include<stdio.h>
#include<string.h>
#include<stdlib.h>

extern int nparity;
extern int nchecksum;

void readFile(char* file);

void twoDParitySender(char* file);
void twoDParityReceiver(char* file);

void CheckSumSender(char* file);
void CheckSumReceiver(char* file);

void CRCSender(char* file);
void CRCReceiver(char* file);

#endif