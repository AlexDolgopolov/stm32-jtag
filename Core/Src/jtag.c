#include "jtag.h"

static void collect_dmi_packet(uint8_t* data, dmi_packet_td* packet){
  int current_bit = 0;
  for(int i=0;i<6;i++){
    data[i] = 0;
  }
  for(int i=0;i<2;i++){
    data[current_bit/8] |= ((packet->op >> i) & 1) << (current_bit % 8);
    current_bit++;
  }
  for(int i=0;i<32;i++){
    data[current_bit/8] |= ((packet->data.raw >> i) & 1) << (current_bit % 8);
    current_bit++;
  }
  for(int i=0;i<7;i++){
    data[current_bit/8] |= ((packet->address >> i) & 1) << (current_bit % 8);
    current_bit++;
  }
}

static void revert_dmi_packet(dmi_packet_td* packet, uint8_t* data){
    int current_bit = 0;
    packet->op      = 0;
    packet->data.raw= 0;
    packet->address = 0;

    for (int i = 0; i < 2; i++) {
        uint8_t bit = (data[current_bit / 8] >> (current_bit % 8)) & 1;
        packet->op |= bit << i;
        current_bit++;
    }

    for (int i = 0; i < 32; i++) {
        uint8_t bit = (data[current_bit / 8] >> (current_bit % 8)) & 1;
        packet->data.raw |= (uint32_t)bit << i;
        current_bit++;
    }

    for (int i = 0; i < 7; i++) {
        uint8_t bit = (data[current_bit / 8] >> (current_bit % 8)) & 1;
        packet->address |= bit << i;
        current_bit++;
    }
}

void delay_us(uint16_t us){
    uint16_t start = (uint16_t)TIM3->CNT;
    // Беззнаковое вычитание корректно обрабатывает переполнение счётчика
    while ((uint16_t)((uint16_t)TIM3->CNT - start) < us) {
        // пустой цикл
    }
}
static inline void tms(bool tms_state){
	if(tms_state) TMS_SET;
	else TMS_RESET;
}
static bool tck(){
	delay_us(50);
	TCK_SET;
	bool bit = TDO_BIT;
	delay_us(50);
	tms(false);
	TCK_RESET;
	delay_us(50);
	return bit;
}

static void data_state(uint8_t* data_in, uint8_t* data_out, uint32_t bit_len){
	// WE NOW IN SHIFT-DR or SHIFT-IR
	for(int i = 0;i<bit_len;i++){
		if(i != bit_len-1){
			tms(false);
		} else {
			tms(true);
		}
		if(data_in != 0x0){
			if((data_in[i / 8] & (1 << (i % 8))) != 0){
				TDI_SET;
			} else {
				TDI_RESET;
			}
		} else {
			TDI_RESET;
		}
		if(data_out != 0x0) data_out[i / 8] |= tck() << (i % 8);
		else tck();
	}
}

jtag_td* current_state;

jtag_td tlr;
jtag_td rt_idle;
jtag_td sel_dr;
jtag_td cap_dr;
jtag_td shift_dr;
jtag_td e1_dr;
jtag_td pause_dr;
jtag_td e2_dr;
jtag_td up_dr;
jtag_td sel_ir;
jtag_td cap_ir;
jtag_td shift_ir;
jtag_td e1_ir;
jtag_td pause_ir;
jtag_td e2_ir;
jtag_td up_ir;


void init_jtag_hw(){

	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
	RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

	// pb12 ss - not used
	// pb13 sck tck
	// pb14 miso tdo
	// pb15 mosi tdi
	// pa8  gpio tms

    GPIOA->MODER &= ~GPIO_MODER_MODER8;      // очистить биты [25:24]
    GPIOA->MODER |=  GPIO_MODER_MODER8_0;     // установить 01 (output)
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT8;        // 0 = push-pull
    GPIOB->MODER &= ~GPIO_MODER_MODER12;      // очистить биты [25:24]
    GPIOB->MODER |=  GPIO_MODER_MODER12_0;     // установить 01 (output)
    GPIOB->OTYPER &= ~GPIO_OTYPER_OT12;        // 0 = push-pull
    GPIOB->MODER &= ~GPIO_MODER_MODER13;      // очистить биты [25:24]
    GPIOB->MODER |=  GPIO_MODER_MODER13_0;     // установить 01 (output)
    GPIOB->OTYPER &= ~GPIO_OTYPER_OT13;        // 0 = push-pull
    GPIOB->MODER &= ~GPIO_MODER_MODER14;      // очистить биты [25:24]
    GPIOB->MODER &= ~GPIO_MODER_MODER15;      // очистить биты [25:24]
    GPIOB->MODER |=  GPIO_MODER_MODER15_0;     // установить 01 (output)
    GPIOB->OTYPER &= ~GPIO_OTYPER_OT15;        // 0 = push-pull

    GPIOA->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED8;   // 00 = low speed
    GPIOB->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED12;  // 00 = low speed
    GPIOB->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED13;  // 00 = low speed
    GPIOB->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED14;  // 00 = low speed
    GPIOB->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED15;  // 00 = low speed

    GPIOA->PUPDR   &= ~GPIO_PUPDR_PUPD8;  // 00 = low speed
    GPIOB->PUPDR   &= ~GPIO_PUPDR_PUPD12;  // 00 = low speed
    GPIOB->PUPDR   &= ~GPIO_PUPDR_PUPD13;  // 00 = low speed
    GPIOB->PUPDR   &= ~GPIO_PUPDR_PUPD14;  // 00 = low speed
    GPIOB->PUPDR   &= ~GPIO_PUPDR_PUPD15;  // 00 = low speed

    
    TIM3->CR1 &= ~(1U << 0);   // CEN = 0

	// PSC = 95 -> частота счётчика 1 МГц (1 тик = 1 мкс)
	TIM3->PSC = 95;
	
	// ARR = 0xFFFF (максимум для 16-битного таймера)
	TIM3->ARR = 0xFFFF;
	
	// Сбросить счётчик
	TIM3->CNT = 0;
	
	// Запустить таймер (CEN = 1 в CR1)
	TIM3->CR1 |= (1U << 0);
}

void init_jtag(){
	init_jtag_hw();
	current_state 			= &rt_idle;

	tlr.current_state 		= TEST_LOGIC_RESET;
 	rt_idle.current_state 	= RUNTEST_IDLE;
 	sel_dr.current_state 	= SELECT_DR;
 	cap_dr.current_state 	= CAPTURE_DR;
 	shift_dr.current_state 	= SHIFT_DR;
 	e1_dr.current_state 	= EXIT1_DR;
 	pause_dr.current_state 	= PAUSE_DR;
 	e2_dr.current_state 	= EXIT2_DR;
 	up_dr.current_state 	= UPDATE_DR;
 	sel_ir.current_state 	= SELECT_IR;
 	cap_ir.current_state 	= CAPTURE_IR;
 	shift_ir.current_state 	= SHIFT_IR;
 	e1_ir.current_state 	= EXIT1_IR;
 	pause_ir.current_state 	= PAUSE_IR;
 	e2_ir.current_state 	= EXIT2_IR;
 	up_ir.current_state 	= UPDATE_IR;

	tlr.state0 				= 	&rt_idle;
	rt_idle.state0 			= 	&rt_idle;
	sel_dr.state0 			= 	&cap_dr;
	cap_dr.state0 			= 	&shift_dr;
	shift_dr.state0 		= 	&shift_dr;
	e1_dr.state0 			= 	&pause_dr;
	pause_dr.state0 		= 	&pause_dr;
	e2_dr.state0 			= 	&shift_dr;
	up_dr.state0 			= 	&rt_idle;
	sel_ir.state0 			= 	&cap_ir;
	cap_ir.state0 			= 	&shift_ir;
	shift_ir.state0 		= 	&shift_ir;
	e1_ir.state0 			= 	&pause_ir;
	pause_ir.state0 		= 	&pause_ir;
	e2_ir.state0 			= 	&shift_ir;
	up_ir.state0 			= 	&rt_idle;

	tlr.state1 				= 	&tlr;
	rt_idle.state1 			= 	&sel_dr;
	sel_dr.state1 			= 	&sel_ir;
	cap_dr.state1 			= 	&e1_dr;
	shift_dr.state1 		= 	&e1_dr;
	e1_dr.state1 			= 	&up_dr;
	pause_dr.state1 		= 	&e2_dr;
	e2_dr.state1 			= 	&up_dr;
	up_dr.state1 			= 	&sel_dr;
	sel_ir.state1 			= 	&tlr;
	cap_ir.state1 			= 	&e1_ir;
	shift_ir.state1 		= 	&e1_ir;
	e1_ir.state1 			= 	&up_ir;
	pause_ir.state1 		= 	&e2_ir;
	e2_ir.state1 			= 	&up_ir;
	up_ir.state1 			= 	&sel_dr;

	TDI_RESET;

	for(int i=0;i<5;i++){
		change_state(STATE1); // 5 to reach RESET
	}
	change_state(STATE0); //RUN_TEST IDLE
}

void dr_scan(uint8_t* din, uint8_t* dout, uint32_t bit_len){
	// FROM RUN_TEST_IDLE
	change_state(STATE1);
	change_state(STATE0);
	change_state(STATE0);
	data_state(((uint8_t*)din), (uint8_t*)dout, bit_len);
	// RETURN TO RUN_TEST_IDLE
	change_state(STATE1);
	change_state(STATE0);
	change_state(STATE0);
}

void ir_scan(uint8_t* din, uint8_t* dout, uint32_t bit_len){
	// FROM RUN_TEST_IDLE
	change_state(STATE1);
	change_state(STATE1);
	change_state(STATE0);
	change_state(STATE0);
	// SHIFT IR
	data_state(((uint8_t*)din), (uint8_t*)dout, bit_len);
	change_state(STATE1);
	change_state(STATE0);
	change_state(STATE0);
}

uint32_t read_id(){
	// FROM RUN_TEST_IDLE
	change_state(STATE1);
	change_state(STATE0);
	change_state(STATE0);
	uint32_t id = 0;
	uint32_t din = 0;
	data_state(((uint8_t*)&din), (uint8_t*)&id, 32);
	// RETURN TO RUN_TEST_IDLE
	change_state(STATE1);
	change_state(STATE0);
	return id;
}

void change_state(bool state){
	current_state = state ? current_state->state1 : current_state->state0;
	tms(state);
	tck();
}


dmi_packet_td send_dmi_packet(uint8_t op, uint32_t data, uint8_t address){
  uint8_t dmi_packet[6] = {0};
  uint8_t dmi_packet_ret[6] = {0};
  dmi_packet_td pct;
  dmi_packet_td pct_ret;
  pct.op = op;
  pct.address = address;
  pct.data.raw = data;
  collect_dmi_packet(dmi_packet, &pct);
  dr_scan(dmi_packet, dmi_packet_ret, 42);
  revert_dmi_packet(&pct_ret, dmi_packet_ret);
  return pct_ret;
}