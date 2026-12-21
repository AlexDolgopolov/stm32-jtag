#include "descriptors.h"

// Device Descriptor (18 bytes)
const uint8_t device_descriptor[] = {
    18,         // bLength
    0x01,       // bDescriptorType (Device)
    0x10, 0x01, // bcdUSB (2.00)
    0x02,       // bDeviceClass (CDC)
    0x00,       // bDeviceSubClass (0x00 или 0x02, для Generic CDC рекомендуется 0x00)
    0x00,       // bDeviceProtocol
    64,         // bMaxPacketSize0
    0x83, 0x04, // idVendor (0x0483 - STMicroelectronics)
    0x40, 0x57, // idProduct (0x5740 - Virtual COM Port)
    0x00, 0x02, // bcdDevice (2.00)
    1,          // iManufacturer
    2,          // iProduct
    3,          // iSerialNumber
    1           // bNumConfigurations
};

const uint8_t config_descriptor[] = {
    // 1. Configuration Descriptor (9 байт)
    0x09,       // bLength
    0x02,       // bDescriptorType (Configuration)
    0x43, 0x00, // wTotalLength (67 байт - общая длина всех дескрипторов ниже)
    0x02,       // bNumInterfaces (2: Control + Data)
    0x01,       // bConfigurationValue
    0x00,       // iConfiguration
    0x80,       // bmAttributes (Bus Powered)
    0x32,       // bMaxPower (100mA)

    // 2. Interface Descriptor (Control Interface) - 9 байт
    0x09,       // bLength
    0x04,       // bDescriptorType (Interface)
    0x00,       // bInterfaceNumber (Interface 0)
    0x00,       // bAlternateSetting
    0x01,       // bNumEndpoints (1 endpoint - Interrupt IN)
    0x02,       // bInterfaceClass (CDC)
    0x02,       // bInterfaceSubClass (ACM)
    0x01,       // bInterfaceProtocol (AT Commands)
    0x00,       // iInterface

    // 3. Header Functional Descriptor - 5 байт
    0x05,       // bFunctionLength
    0x24,       // bDescriptorType (CS_INTERFACE)
    0x00,       // bDescriptorSubtype (Header)
    0x10, 0x01, // bcdCDC (1.10)

    // 4. Call Management Functional Descriptor - 5 байт
    0x05,       // bFunctionLength
    0x24,       // bDescriptorType (CS_INTERFACE)
    0x01,       // bDescriptorSubtype (Call Management)
    0x00,       // bmCapabilities (0x00 - device does not handle call management)
    0x01,       // bDataInterface (Data interface is 1)

    // 5. ACM Functional Descriptor - 4 байта
    0x04,       // bFunctionLength
    0x24,       // bDescriptorType (CS_INTERFACE)
    0x02,       // bDescriptorSubtype (ACM)
    0x02,       // bmCapabilities (0x02 - supports Set_Line_Coding, Get_Line_Coding, etc.)

    // 6. Union Functional Descriptor - 5 байт
    0x05,       // bFunctionLength
    0x24,       // bDescriptorType (CS_INTERFACE)
    0x06,       // bDescriptorSubtype (Union)
    0x00,       // bControlInterface (Interface 0)
    0x01,       // bSubordinateInterface0 (Interface 1)

    // 7. Endpoint Descriptor (Interrupt IN) - 7 байт
    0x07,       // bLength
    0x05,       // bDescriptorType (Endpoint)
    0x81,       // bEndpointAddress (EP1 IN)
    0x03,       // bmAttributes (Interrupt)
    0x08, 0x00, // wMaxPacketSize (8 байт)
    0x10,       // bInterval (16ms)

    // 8. Interface Descriptor (Data Interface) - 9 байт
    0x09,       // bLength
    0x04,       // bDescriptorType (Interface)
    0x01,       // bInterfaceNumber (Interface 1)
    0x00,       // bAlternateSetting
    0x02,       // bNumEndpoints (2 endpoints - Bulk IN/OUT)
    0x0A,       // bInterfaceClass (CDC Data)
    0x00,       // bInterfaceSubClass
    0x00,       // bInterfaceProtocol
    0x00,       // iInterface

    // 9. Endpoint Descriptor (Bulk OUT) - 7 байт
    0x07,       // bLength
    0x05,       // bDescriptorType (Endpoint)
    0x01,       // bEndpointAddress (EP1 OUT)
    0x02,       // bmAttributes (Bulk)
    0x40, 0x00, // wMaxPacketSize (64 байта, Full Speed)
    0x00,       // bInterval

    // 10. Endpoint Descriptor (Bulk IN) - 7 байт
    0x07,       // bLength
    0x05,       // bDescriptorType (Endpoint)
    0x82,       // bEndpointAddress (EP2 IN)
    0x02,       // bmAttributes (Bulk)
    0x40, 0x00, // wMaxPacketSize (64 байта, Full Speed)
    0x00        // bInterval
};

// String Descriptor 0 — Language ID
const uint8_t string0[] = {
    4,          // bLength
    0x03,       // bDescriptorType (String)
    0x09, 0x04  // English (US)
};

// String Descriptor 1 — Manufacturer ("Test")
const uint8_t string1[] = {
    10,         // bLength = 2 + 4*2
    0x03,       // bDescriptorType (String)
    'T', 0, 'e', 0, 's', 0, 't', 0
};

// String Descriptor 2 — Product ("MyUSB")
const uint8_t string2[] = {
    12,         // bLength = 2 + 5*2
    0x03,
    'M', 0, 'y', 0, 'U', 0, 'S', 0, 'B', 0
};

// String Descriptor 3 — Serial ("00001")
const uint8_t string3[] = {
    12,         // bLength = 2 + 5*2
    0x03,
    '0', 0, '0', 0, '0', 0, '0', 0, '1', 0
};

// Массив указателей для удобства
const uint8_t *string_descriptors[] = {
    string0,
    string1,
    string2,
    string3
};


DescTypedef get_dev_descr(){
	DescTypedef retval;
	retval.desc = device_descriptor;
	retval.desclen = sizeof(device_descriptor);
	return retval;
}
DescTypedef get_conf_descr(){
	DescTypedef retval;
	retval.desc = config_descriptor;
	retval.desclen = sizeof(config_descriptor);
	return retval;
}
DescTypedef get_s_descr(uint8_t num){
	DescTypedef retval;
	retval.desc = string_descriptors[num];
	retval.desclen = string_descriptors[num][0];
	return retval;
}
