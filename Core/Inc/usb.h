#ifndef USB_H
#define USB_H

#include "stm32f411xe.h"
#include "stdint.h"
#include "descriptors.h"
#include "endpoints.h"


#define USB_DEVICE  ((USB_OTG_DeviceTypeDef *)(0x50000000UL + 0x800UL))
#define USB_INEP(n)  ((USB_OTG_INEndpointTypeDef *) (0x50000000UL + 0x900UL + (n)*0x20UL))
#define USB_OUTEP(n) ((USB_OTG_OUTEndpointTypeDef *)(0x50000000UL + 0xB00UL + (n)*0x20UL))
#define USB_FIFO(n) ((volatile uint32_t *)(0x50000000UL + 0x1000UL + (n)*0x1000UL))
#define USB_PCGCCTL *(__IO uint32_t *)(0x50000E00)
#define NULL 0x0
#define MIN(x, y) x < y ? x : y

typedef struct {
    uint8_t  bmRequestType;
    uint8_t  bRequest;
    uint16_t wValue;
    uint16_t wIndex;
    uint16_t wLength;
    uint8_t* data;
} USB_SetupPacket;

typedef struct{
	uint8_t* ptr;
	uint16_t len;
} USB_TracePacket;

void USB_Init(void);
void OTG_FS_IRQHandler(void);
void usb_write_fifo(uint8_t ep_num, const uint8_t *data, uint16_t len);
void usb_read_fifo(uint8_t *dest, uint16_t len);
void handle_setup(uint8_t *data);
void usb_ep0_send(const uint8_t *data, uint16_t len);
void configure_endpoints();
void handle_out_data(uint8_t ep_num, uint8_t* buf, uint16_t bcnt);
void handle_in_complete(uint8_t ep);
void usb_ep0_stall(void);

#endif