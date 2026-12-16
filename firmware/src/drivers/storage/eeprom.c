#include "drivers/storage/eeprom.h"
#include <avr/eeprom.h>

uint8_t EEPROM_ReadByte(uint16_t address)
{
    return eeprom_read_byte((const uint8_t *)address);
}

void EEPROM_WriteByte(uint16_t address, uint8_t data)
{
    eeprom_update_byte((uint8_t *)address, data);
}

void EEPROM_ReadBlock(
    uint16_t address,
    void *data,
    uint8_t length
)
{
    eeprom_read_block(
        data,
        (const void *)address,
        length
    );
}

void EEPROM_WriteBlock(
    uint16_t address,
    const void *data,
    uint8_t length
)
{
    eeprom_update_block(
        data,
        (void *)address,
        length
    );
}