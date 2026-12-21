#ifndef DESCRIPTORS_H
#define DESCRIPTORS_H

#include "stdint.h"

#define USB_DESC_SIZE_DEVICE                          18
#define USB_DESC_SIZE_CONFIG                          9
#define USB_DESC_SIZE_INTERFACE                       9
#define USB_DESC_SIZE_ENDPOINT                        9
#define USB_STRING_SIZE_LANGID                        4
#define USB_STRING_SIZE_VENDOR                        10
#define USB_STRING_SIZE_PRODUCT                       40
#define USB_STRING_SIZE_SERIAL                        26
#define MIC_DESC_SIZE_CONFIG                          109

// USB Descriptor Types
#define USB_DESC_TYPE_DEVICE                          0x01
#define USB_DESC_TYPE_CONFIGURATION                   0x02
#define USB_DESC_TYPE_STRING                          0x03
#define USB_DESC_TYPE_INTERFACE                       0x04
#define USB_DESC_TYPE_ENDPOINT                        0x05
#define USB_DESC_TYPE_CS_INTERFACE                    0x24
#define USB_DESC_TYPE_CS_ENDPOINT                     0x25

// USB Interface classes
#define USB_IF_CLASS_AUDIO                     		  0x01
#define USB_IF_SUBCLASS_AUDIO_CONTROL          		  0x01
#define USB_IF_SUBCLASS_AUDIO_STREAMING        		  0x02
#define USB_IF_SUBCLASS_AUDIO_FEATURE          		  0x06

typedef struct{
	const uint8_t* desc;
	uint16_t desclen;
} DescTypedef;

DescTypedef get_dev_descr();
DescTypedef get_conf_descr();
DescTypedef get_s_descr(uint8_t num);


#endif