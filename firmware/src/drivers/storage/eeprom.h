#ifndef EEPROM_H
#define EEPROM_H

#include "common.h"

uint8_t EEPROM_ReadByte(uint16_t address);
void EEPROM_WriteByte(uint16_t address, uint8_t data);

void EEPROM_ReadBlock(
    uint16_t address,
    void *data,
    uint8_t length
);

void EEPROM_WriteBlock(
    uint16_t address,
    const void *data,
    uint8_t length
);

#endif