#include "endpoints.h"

// Подготовить OUT endpoint к приёму данных
void USB_PrepareOutEP(uint8_t ep_num, uint16_t size) {
    uint16_t pkt_cnt = (size + 63) / 64;  // округление вверх
    if (pkt_cnt == 0) pkt_cnt = 1;
    
    USB_OUTEP(ep_num)->DOEPTSIZ = 0;
    USB_OUTEP(ep_num)->DOEPTSIZ = (pkt_cnt << 19) | size;
    
    // Для EP0 добавляем STUPCNT
    if (ep_num == 0) {
        USB_OUTEP(0)->DOEPTSIZ |= (3 << 29);  // STUPCNT = 3
    }
    
    USB_OUTEP(ep_num)->DOEPCTL |= USB_OTG_DOEPCTL_EPENA | USB_OTG_DOEPCTL_CNAK;
}
