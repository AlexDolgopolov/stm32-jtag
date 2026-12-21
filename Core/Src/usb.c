#include "usb.h"
#include "gpio.h"
#include "string.h"


void configure_endpoints(){
};


void handle_out_data(uint8_t ep_num, uint8_t* buf, uint16_t bcnt){

};

void handle_in_complete(uint8_t ep){
    
};

void set_interfrace(uint8_t af, uint8_t inum){
    USB_INEP(1)->DIEPCTL = 0;
    USB_INEP(1)->DIEPINT = 0xffffffff;
    USB_INEP(1)->DIEPCTL = (1 << 22) | (0b01 << 18) | (1 << 15) | 96;
    USB_DEVICE->DAINTMSK |= (1 << 1);
    USB_OTG_FS->GINTMSK |= USB_OTG_GINTMSK_SOFM;
}

void USB_Init(void) {
    // 1. Тактирование
    RCC->AHB2ENR |= RCC_AHB2ENR_OTGFSEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    
    // 2. GPIO: PA11 (DM), PA12 (DP) — AF10
    GPIOA->MODER   &= ~(3 << 22 | 3 << 24);
    GPIOA->MODER   |=  (2 << 22 | 2 << 24);  // Alternate function
    GPIOA->AFR[1]  |=  (10 << 12) | (10 << 16);  // AF10
    GPIOA->OSPEEDR |=  (3 << 22 | 3 << 24);  // Very high speed
    
    // 3. Core reset
    USB_OTG_FS->GRSTCTL |= USB_OTG_GRSTCTL_CSRST;
    while (USB_OTG_FS->GRSTCTL & USB_OTG_GRSTCTL_CSRST);
    while (!(USB_OTG_FS->GRSTCTL & USB_OTG_GRSTCTL_AHBIDL));
    USB_PCGCCTL = 0; 
    // 4. Выбор device mode
    USB_OTG_FS->GUSBCFG |= USB_OTG_GUSBCFG_FDMOD;   // Force device mode
    USB_OTG_FS->GUSBCFG |= USB_OTG_GUSBCFG_PHYSEL;   // Full-speed PHY
    USB_OTG_FS->GUSBCFG |= (6 << 10);                 // TRDT turnaround time
    
    // Задержка для стабилизации mode
    for (volatile int i = 0; i < 100000; i++);
    
    // 5. Device configuration
    USB_DEVICE->DCFG |= (3 << 0);  // Full-speed
    
    // 6. Flush FIFOs
    USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_TXFFLSH | (0x10 << 6);
    while (USB_OTG_FS->GRSTCTL & USB_OTG_GRSTCTL_TXFFLSH);
    USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_RXFFLSH;
    while (USB_OTG_FS->GRSTCTL & USB_OTG_GRSTCTL_RXFFLSH);
    
    // 7. FIFO sizes
    USB_OTG_FS->GRXFSIZ = 128;                         // RX: 128 words
    // EP0 TX (Control IN)
    USB_OTG_FS->DIEPTXF0_HNPTXFSIZ = (64 << 16) | 128;  // EP0 TX: 64 слова @ offset 128
    
    // EP1 TX (Interrupt IN, ваш 0x81)
    USB_OTG_FS->DIEPTXF[0] = (25 << 16) | 192;          // EP1 TX: 25 слов @ offset 192
    
    // EP2 TX (Bulk IN, ваш 0x82)
    USB_OTG_FS->DIEPTXF[1] = (25 << 16) | 217;          // EP2 TX: 25 слов @ offset 217    
    
    // 8. Очистить все pending interrupts
    USB_OTG_FS->GINTSTS = 0xFFFFFFFF;
    USB_DEVICE->DIEPMSK = 0;
    USB_DEVICE->DOEPMSK = 0;
    
    // 9. Unmask interrupts
    USB_OTG_FS->GINTMSK = USB_OTG_GINTMSK_USBRST    |
                           USB_OTG_GINTMSK_ENUMDNEM   |
                           USB_OTG_GINTMSK_RXFLVLM    |
                           USB_OTG_GINTMSK_IEPINT     |
                           USB_OTG_GINTMSK_OEPINT;
    
    USB_DEVICE->DIEPMSK = USB_OTG_DIEPMSK_XFRCM;
    USB_DEVICE->DOEPMSK = USB_OTG_DOEPMSK_XFRCM | USB_OTG_DOEPMSK_STUPM;
    
    // 10. Enable global interrupts
    USB_OTG_FS->GAHBCFG |= USB_OTG_GAHBCFG_GINT;
    
	// Отключаем проверку VBUS (считаем, что всегда подключено)
	USB_OTG_FS->GCCFG |= USB_OTG_GCCFG_NOVBUSSENS; 
	
	// В ST странная логика: бит PWRDWN (Power Down) = 1 означает 
	// что трансивер ВКЛЮЧЕН (Power Down Deactivated). 
	// Если тут 0, приема не будет!
	USB_OTG_FS->GCCFG |= USB_OTG_GCCFG_PWRDWN;  

    
    NVIC_SetPriority(OTG_FS_IRQn, 2);
    NVIC_EnableIRQ(OTG_FS_IRQn);

    // 11. Disconnect (убрать подтяжку)
    USB_DEVICE->DCTL |= USB_OTG_DCTL_SDIS;
    for(uint32_t i=0;i<10000000;i++);
    // 12. Connect (подтянуть D+ через pullup)
    USB_DEVICE->DCTL &= ~USB_OTG_DCTL_SDIS;
    
}

void usb_write_fifo(uint8_t ep_num, const uint8_t *data, uint16_t len) {
    volatile uint32_t *fifo = USB_FIFO(ep_num);
    uint32_t word_count = (len + 3) / 4;  // округление вверх
    
    for (uint32_t i = 0; i < word_count; i++) {
        uint32_t word = 0;
        // Копируем до 4 байт
        for (int j = 0; j < 4 && (i*4 + j) < len; j++) {
            word |= data[i*4 + j] << (8 * j);
        }
        *fifo = word;  // Запись в FIFO (всегда по одному адресу!)
    }
}

void usb_read_fifo(uint8_t *dest, uint16_t len) {
    volatile uint32_t *fifo = USB_FIFO(0);  // RX FIFO всегда через EP0 адрес
    uint32_t word_count = (len + 3) / 4;
    
    for (uint32_t i = 0; i < word_count; i++) {
        uint32_t word = *fifo;  // Чтение из FIFO
        for (int j = 0; j < 4 && (i*4 + j) < len; j++) {
            dest[i*4 + j] = (word >> (8 * j)) & 0xFF;
        }
    }
}

// Глобальный лог
typedef struct {
    uint8_t data[8];
} SetupLog;

volatile SetupLog setup_log[64];
volatile uint32_t setup_log_idx = 0;

void handle_setup(uint8_t *data) {
    USB_SetupPacket *setup = (USB_SetupPacket *)data;

    for (int i = 0; i < 8; i++) {
        setup_log[setup_log_idx].data[i] = data[i];
    }
    setup_log_idx = (setup_log_idx + 1) % 64;


    if(((setup->bmRequestType & 0b01100000)) == 0){
        // STANDART
        switch (setup->bRequest) {
            case 5: {
                // SET_ADDRESS
                uint8_t addr = setup->wValue & 0x7F;
                // Адрес устанавливается СРАЗУ (до Status stage!)
                // Это особенность DWC2 — отличается от многих других USB контроллеров
                USB_DEVICE->DCFG &= ~USB_OTG_DCFG_DAD;
                USB_DEVICE->DCFG |= (addr << 4);
                
                // Отправить ZLP (zero-length packet) как статус
                usb_ep0_send(NULL, 0);
                break;
            }
            
            case 6: {
                // GET_DESCRIPTOR
                uint8_t desc_type  = (setup->wValue >> 8) & 0xFF;
                uint8_t desc_index = setup->wValue & 0xFF;
                
                switch (desc_type) {
                    case 1:{
                        // Device descriptor 
                        DescTypedef device_descriptor = get_dev_descr();
                        usb_ep0_send(device_descriptor.desc, MIN(device_descriptor.desclen, setup->wLength));
                        break;
                    }  
                    case 2:{
                        // Configuration descriptor
                        DescTypedef config_descriptor = get_conf_descr();
                        usb_ep0_send(config_descriptor.desc, MIN(config_descriptor.desclen, setup->wLength));
                        break;
                    }   
                    case 3:{
                        // String descriptor
                        if(desc_index > 3){
                            usb_ep0_stall();
                            break;
                        } else {
                            DescTypedef string_descriptor = get_s_descr(desc_index);
                            usb_ep0_send(string_descriptor.desc, MIN(string_descriptor.desclen, setup->wLength));
                            break;
                        } 
                    }
                    case 6:{
                        //Device qualifier
                        usb_ep0_stall();
                        break;
                    }
                    case 15:{
                        usb_ep0_stall();
                        break;
                    }
                    default:{
                        while(1);
                        break;
                    }
                }
                break;
            }
            
            case 9:{
                // SET_CONFIGURATION 
                // Настроить endpoint'ы приложения
                configure_endpoints();
                usb_ep0_send(NULL, 0);  // ZLP status
                break;
            }  

            case 11: {
                // SET_INTERFACE
                set_interfrace(setup->wValue, setup->wIndex);
                usb_ep0_send(NULL, 0);  // ZLP status
                break;
            }

            default:{
                while(1);
                break;
            }
        }
    }
}

uint32_t in_tokens_rx = 0;

void OTG_FS_IRQHandler(void) {
    uint32_t gintsts = USB_OTG_FS->GINTSTS & USB_OTG_FS->GINTMSK;
    
    if (USB_INEP(1)->DIEPINT & (1u << 4)) { // ITTXFE
       USB_INEP(1)->DIEPINT = (1u << 4); // Сброс флага
        // Дополнительно можно сбросить FIFO, если данные устарели
    }

    // ═══════════════════════════════════════════
    // USB RESET
    // ═══════════════════════════════════════════
	if (gintsts & USB_OTG_GINTSTS_USBRST) {
	    // 1. Сброс адреса в 0
	    USB_DEVICE->DCFG &= ~USB_OTG_DCFG_DAD;
	    
	    // 2. Сброс FIFO
	    USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_TXFFLSH | (0x10 << 6);
	    while (USB_OTG_FS->GRSTCTL & USB_OTG_GRSTCTL_TXFFLSH);
	    USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_RXFFLSH;
	    while (USB_OTG_FS->GRSTCTL & USB_OTG_GRSTCTL_RXFFLSH);
	    
	    // Очищаем флаг
	    USB_OTG_FS->GINTSTS = USB_OTG_GINTSTS_USBRST;
	}
    
    // ═══════════════════════════════════════════
    // ENUMERATION DONE
    // ═══════════════════════════════════════════
	if (gintsts & USB_OTG_GINTSTS_ENUMDNE) {
	    // 1. Настройка таймингов PHY
	    USB_OTG_FS->GUSBCFG &= ~USB_OTG_GUSBCFG_TRDT;
	    USB_OTG_FS->GUSBCFG |= (6 << 10);
	    
	    // 2. Размер пакета EP0 IN (0 = 64 байта)
	    USB_INEP(0)->DIEPCTL &= ~USB_OTG_DIEPCTL_MPSIZ;
	    
	    // =======================================================
	    // 3. АРМИРОВАНИЕ EP0 OUT ДЛЯ ПРИЁМА SETUP ПАКЕТА (ВАЖНО!)
	    // =======================================================
	    // Обнуляем старое состояние
	    USB_OUTEP(0)->DOEPTSIZ = 0; 
	    
	    // Настраиваем: 3 SETUP пакета, 1 Data пакет, размер 8 байт
	    USB_OUTEP(0)->DOEPTSIZ = (3 << 29) | (1 << 19) | (8 << 0);
	    
	    // Включаем конечную точку (EPENA) и снимаем NAK (CNAK)
	    USB_OUTEP(0)->DOEPCTL |= USB_OTG_DOEPCTL_EPENA | USB_OTG_DOEPCTL_CNAK;
	    // =======================================================
	    
	    // Очищаем флаг
	    USB_OTG_FS->GINTSTS = USB_OTG_GINTSTS_ENUMDNE;
	}
    
    // ═══════════════════════════════════════════
    // RX FIFO NOT EMPTY (данные получены)
    // ═══════════════════════════════════════════
    if (gintsts & USB_OTG_GINTSTS_RXFLVL) {
        // Запретить дальнейшие RXFLVL прерывания (обязательно!)
        USB_OTG_FS->GINTMSK &= ~USB_OTG_GINTMSK_RXFLVLM;
        
        uint32_t rxstsp = USB_OTG_FS->GRXSTSP;  // Pop from RX FIFO
        uint8_t  ep_num = rxstsp & 0xF;
        uint16_t bcnt   = (rxstsp >> 4) & 0x7FF;
        uint8_t  pktsts = (rxstsp >> 17) & 0xF;
        
        switch (pktsts) {
            case 0x06:  // SETUP data received
            {
                uint32_t setup[2];
                setup[0] = *USB_FIFO(0);
                setup[1] = *USB_FIFO(0);
                // Разобрать SETUP пакет
                handle_setup((uint8_t *)setup);
                break;
            }
            case 0x02:  // OUT data received
            {
                uint8_t buf[64];
                usb_read_fifo(buf, bcnt);
                handle_out_data(ep_num, buf, bcnt);
                break;
            }
            case 0x03:  // OUT transfer complete
                break;
            case 0x04:  // SETUP complete
                // Перенастроить EP0 OUT
                USB_OUTEP(0)->DOEPTSIZ = (3 << 29) | (1 << 19) | 64;
                USB_OUTEP(0)->DOEPCTL |= USB_OTG_DOEPCTL_EPENA | USB_OTG_DOEPCTL_CNAK;
                break;
        }
        
        // Разрешить обратно
        USB_OTG_FS->GINTMSK |= USB_OTG_GINTMSK_RXFLVLM;
    }
    
    // ═══════════════════════════════════════════
    // IN ENDPOINT INTERRUPT
    // ═══════════════════════════════════════════
    if (gintsts & USB_OTG_GINTSTS_IEPINT) {
        uint32_t ep_intr = USB_DEVICE->DAINT & USB_DEVICE->DAINTMSK;
        
        // Проверить каждый IN endpoint
        for (int ep = 0; ep < 4; ep++) {
            if (ep_intr & (1 << ep)) {
                uint32_t ep_int = USB_INEP(ep)->DIEPINT & USB_DEVICE->DIEPMSK;
                if(ep == 1) in_tokens_rx++;
                if (ep_int & USB_OTG_DIEPINT_XFRC) {
                    // Transfer complete
                    USB_INEP(ep)->DIEPINT = USB_OTG_DIEPINT_XFRC;
                    handle_in_complete(ep);
                }
            }
        }
        USB_OTG_FS->GINTSTS = (1 << 18);

    }
    
    // ═══════════════════════════════════════════
    // OUT ENDPOINT INTERRUPT
    // ═══════════════════════════════════════════
    if (gintsts & USB_OTG_GINTSTS_OEPINT) {
        uint32_t ep_intr = (USB_DEVICE->DAINT & USB_DEVICE->DAINTMSK) >> 16;
        
        for (int ep = 0; ep < 4; ep++) {
            if (ep_intr & (1 << ep)) {
                uint32_t ep_int = USB_OUTEP(ep)->DOEPINT & USB_DEVICE->DOEPMSK;
                
                if (ep_int & USB_OTG_DOEPINT_XFRC) {
                    USB_OUTEP(ep)->DOEPINT = USB_OTG_DOEPINT_XFRC;
                }
                if (ep_int & USB_OTG_DOEPINT_STUP) {
                    USB_OUTEP(ep)->DOEPINT = USB_OTG_DOEPINT_STUP;
                }
            }
        }
        USB_OTG_FS->GINTSTS = (1 << 19);
    }
}

void usb_ep0_send(const uint8_t *data, uint16_t len) {
    // Настроить размер передачи
    uint8_t pkt_cnt = (len / 64)+1;
    USB_INEP(0)->DIEPTSIZ = (pkt_cnt << 19) |  // PKTCNT = 1
                            len;           // XFRSIZ = len
    
    // Включить endpoint, снять NAK
    USB_INEP(0)->DIEPCTL |= USB_OTG_DIEPCTL_EPENA | USB_OTG_DIEPCTL_CNAK;
    
    // Записать данные в TX FIFO
    if (len > 0 && data != NULL) {
        usb_write_fifo(0, data, len);
    }
}

void usb_ep0_stall(void) {
    // Установить STALL на IN и OUT
    USB_INEP(0)->DIEPCTL  |= USB_OTG_DIEPCTL_STALL;
    USB_OUTEP(0)->DOEPCTL |= USB_OTG_DOEPCTL_STALL;
    
    // Подготовить EP0 OUT к приёму следующего SETUP пакета
    // (STALL автоматически снимется при получении SETUP)
    USB_OUTEP(0)->DOEPTSIZ = (3 << 29) |  // STUPCNT = 3
                             (1 << 19) |   // PKTCNT = 1
                             8;            // XFRSIZ = 8 (размер SETUP)
    USB_OUTEP(0)->DOEPCTL |= USB_OTG_DOEPCTL_EPENA | USB_OTG_DOEPCTL_CNAK;
}