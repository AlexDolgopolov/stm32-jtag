#ifndef JTAG_H
#define JTAG_H

#include "stm32f411xe.h"

#define TCK_SET   GPIOB->BSRR = 1 << 13
#define TCK_RESET GPIOB->BSRR = (1 << 13) << 16

#define TMS_SET   GPIOA->BSRR = 1 << 8
#define TMS_RESET GPIOA->BSRR = (1 << 8) << 16

#define TDO_BIT  (GPIOB->IDR & (1 << 14)) ? 1 : 0;

#define TDI_SET  GPIOB->BSRR = 1 << 15
#define TDI_RESET GPIOB->BSRR = (1 << 15) << 16


#define STATE0 false
#define STATE1 true

typedef enum{
	TEST_LOGIC_RESET,
	RUNTEST_IDLE,
	SELECT_DR,
	CAPTURE_DR,
	SHIFT_DR,
	EXIT1_DR,
	PAUSE_DR,
	EXIT2_DR,
	UPDATE_DR,
	SELECT_IR,
	CAPTURE_IR,
	SHIFT_IR,
	EXIT1_IR,
	PAUSE_IR,
	EXIT2_IR,
	UPDATE_IR,
} jtag_state_td;

struct jtag_td;

typedef struct jtag_td jtag_td;

struct jtag_td {
    jtag_state_td current_state;
    jtag_td* state0;
    jtag_td* state1;
};

typedef struct {
    uint32_t version        : 4;   /* биты 3:0   */
    uint32_t confstrptrvalid: 1;   /* бит 4      */
    uint32_t hasresethaltreq: 1;   /* бит 5      */
    uint32_t                : 1;   /* бит 6      */
    uint32_t authenticated  : 1;   /* бит 7      */
    uint32_t anyhalted      : 1;   /* бит 8      */
    uint32_t allhalted      : 1;   /* бит 9      */
    uint32_t anyrunning     : 1;   /* бит 10     */
    uint32_t allrunning     : 1;   /* бит 11     */
    uint32_t                : 2;   /* биты 13:12 */
    uint32_t anynonexistent : 1;   /* бит 14     */
    uint32_t allnonexistent : 1;   /* бит 15     */
    uint32_t anyresumeack   : 1;   /* бит 16     */
    uint32_t allresumeack   : 1;   /* бит 17     */
    uint32_t anyhavereset   : 1;   /* бит 18     */
    uint32_t allhavereset   : 1;   /* бит 19     */
    uint32_t                : 2;   /* биты 21:20 */
    uint32_t impebreak      : 1;   /* бит 22     */
    uint32_t                : 9;   /* биты 31:23 */
} dmstatus_bits_t;

typedef struct {
    uint32_t datacount : 4;   	   // [3:0]   Количество регистров data
    uint32_t           : 4;   	   // [7:4]   Зарезервировано
    uint32_t cmderr    : 3;   	   // [10:8]  Код ошибки (W1C - пиши 1, чтобы сбросить)
    uint32_t           : 1;   	   // [11]    Зарезервировано
    uint32_t busy      : 1;   	   // [12]    1 = команда выполняется
    uint32_t           : 5;   	   // [17:13] Зарезервировано
    uint32_t relaxedpriv : 1; 	   // [18]    Ослабленные проверки прав (опционально)
    uint32_t           : 5;   	   // [23:19] Зарезервировано
    uint32_t progbufsize : 5; 	   // [28:24] Размер Program Buffer
    uint32_t           : 3;   	   // [31:29] Зарезервировано
} abstractcs_t;

typedef struct {
	uint32_t regno           : 16; // [15:0]  Номер регистра (0x1000+ для GPR)
    uint32_t write           : 1;  // [16]    0 = Чтение, 1 = Запись
    uint32_t transfer        : 1;  // [17]    1 = Выполнить операцию
    uint32_t postexec        : 1;  // [18]    1 = Выполнить Program Buffer после
    uint32_t aarpostincrement: 1;  // [19]    1 = Автоинкремент regno
    uint32_t aarsize         : 3;  // [22:20] Размер (2 = 32 бита)
    uint32_t aamvirtual      : 1;  // [23]    Зарезервировано
    uint32_t cmdtype         : 8;  // [31:24] Тип команды (0 = Access Register)
} command_t;



typedef union {
    uint32_t        raw;
    dmstatus_bits_t dmstatus_bits;
    abstractcs_t    abstract_bits;
    command_t 		command_bits;
} dmi_data_t;

typedef struct {
	uint8_t op;
	dmi_data_t data;
	uint8_t address;
} dmi_packet_td;

void dr_scan(uint8_t* din, uint8_t* dout, uint32_t bit_len);
void ir_scan(uint8_t* din, uint8_t* dout, uint32_t bit_len);
uint32_t read_id();
void init_jtag_hw();
void init_jtag();
void change_state(bool state);
void delay_us(uint16_t us);
dmi_packet_td send_dmi_packet(uint8_t op, uint32_t data, uint8_t address);

#endif