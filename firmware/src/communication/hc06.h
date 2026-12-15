#ifndef HC06_H
#define HC06_H

#include "common.h"

void HC06_Init(void);

void HC06_SendChar(char data);
void HC06_SendString(const char *str);

uint8_t HC06_ReadByte(char *data);

#endif