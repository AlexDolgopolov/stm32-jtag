#ifndef ENDPOINTS_H
#define ENDPOINTS_H

#include "usb.h"
#include "stdint.h"
typedef enum {
    EP_DIR_OUT = 0,
    EP_DIR_IN  = 1
} EP_Direction;

typedef enum {
    EP_TYPE_CONTROL     = 0,
    EP_TYPE_ISOCHRONOUS = 1,
    EP_TYPE_BULK        = 2,
    EP_TYPE_INTERRUPT   = 3
} EP_Type;

typedef struct {
    uint8_t      number;      // Номер endpoint (0-3)
    EP_Direction direction;   // IN или OUT
    EP_Type      type;        // Control, Bulk, Interrupt, Isochronous
    uint16_t     max_packet;  // Максимальный размер пакета (8, 16, 32, 64)
    uint8_t      tx_fifo;     // Номер TX FIFO (только для IN, 0-3)
} EP_Config;



void USB_ConfigureEndpoint(EP_Config *cfg);
void USB_PrepareOutEP(uint8_t ep_num, uint16_t size);
void USB_SendAudio();
void USB_SetStall(uint8_t ep_num, EP_Direction dir);
void USB_ClearStall(uint8_t ep_num, EP_Direction dir);

#endif