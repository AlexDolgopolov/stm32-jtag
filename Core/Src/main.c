#include "uart.h"
#include "clock.h"
#include <stdint.h>
#include <stdio.h>
#include "stm32f411xe.h"
#include "gpio.h"
#include "usb.h"
#include "stdio.h"
#include "jtag.h"
#include "jtag_front.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"
#include "string.h"
#include <stdlib.h>

#define REG_X0_BASE  0x1000u
#define REG_PC       0x7b1u

/* Вспомогательная: пропустить пробелы/табы/запятые */
static char *skip_sep(char *p)
{
    while (*p == ' ' || *p == '\t' || *p == ',') p++;
    return p;
}

/* Вспомогательная: проверить, что строка p начинается с cmd,
 * и следующий символ — конец строки или разделитель. */
static int match_cmd(const char *p, const char *cmd)
{
    size_t n = strlen(cmd);
    if (memcmp(p, cmd, n) != 0) return 0;
    char c = p[n];
    return (c == '\0' || c == ' ' || c == '\t' || c == ',');
}

/* Разбор аргумента-регистра: "x0".."x31" или "pc".
 * Возвращает 1 при успехе и пишет адрес в *reg_addr. */
static int parse_reg_arg(char *arg, uint32_t *reg_addr)
{
    arg = skip_sep(arg);
    if (*arg == '\0') return 0;

    if (strncmp(arg, "pc", 2) == 0) {
        char c = arg[2];
        if (c == '\0' || c == ' ' || c == '\t' || c == ',') {
            *reg_addr = REG_PC;
            return 1;
        }
    }

    if (arg[0] != 'x' && arg[0] != 'X') return 0;
    char *end = NULL;
    unsigned long n = strtoul(arg + 1, &end, 10);
    if (end == arg + 1) return 0;
    if (n > 31) return 0;
    /* После числа — только конец или разделитель */
    while (*end == ' ' || *end == '\t' || *end == ',') end++;
    if (*end != '\0') return 0;

    *reg_addr = REG_X0_BASE + (uint32_t)n;
    return 1;
}

/* Разбор hex-адреса. Возвращает 1 при успехе. */
static int parse_hex_arg(char *arg, uint32_t *out)
{
    arg = skip_sep(arg);
    if (*arg == '\0') return 0;

    char *end = NULL;
    unsigned long v = strtoul(arg, &end, 16);
    if (end == arg) return 0;
    while (*end == ' ' || *end == '\t' || *end == ',') end++;
    if (*end != '\0') return 0;

    *out = (uint32_t)v;
    return 1;
}

/* Главный обработчик. buf должен быть нуль-терминирован,
 * len — длина без учёта '\0'. */
void handle_command(uint8_t *buf, uint32_t len)
{
    char *cmd = (char *)buf;
    (void)len; /* len не нужен: работаем со строкой до '\0' */

    if (match_cmd(cmd, "readpc")) {
        uint32_t pc = read_reg(REG_PC);
        printf("pc = %08x\n", (unsigned)pc);
        return;
    }

    if (match_cmd(cmd, "readregs")) {
        char *arg = cmd + strlen("readregs");
        uint32_t reg_addr;
        if (!parse_reg_arg(arg, &reg_addr)) {
            printf("ERR: readregs expects xN (0..31) or pc\n");
            return;
        }
        uint32_t val = read_reg(reg_addr);
        printf("0x%08x\n", (unsigned)val);
        return;
    }

    if (match_cmd(cmd, "readmem")) {
        char *arg = cmd + strlen("readmem");
        uint32_t addr;
        if (!parse_hex_arg(arg, &addr)) {
            printf("ERR: readmem expects hex address\n");
            return;
        }
        uint32_t val = read_mem(addr);
        printf("0x%08x\n", (unsigned)val);
        return;
    }

    if (match_cmd(cmd, "step")) {
        step();
        printf("steped 1 turn\n");
        return;
    }

    if (match_cmd(cmd, "continue")) {
        resume();
        printf("now_resume\n");
        return;
    }

    if (match_cmd(cmd, "halt")) {
        halt();
        printf("now halted\n");
        return;
    }

    if (match_cmd(cmd, "reset")) {
        reset();
        printf("now reset\n");
        return;
    }

    printf("ERR: unknown command '%s'\n", cmd);
}

int _write(int file, char *ptr, int len)
{
    uint8_t rc;
    do {
        rc = CDC_Transmit_FS((uint8_t*)ptr, len);
    } while (rc == USBD_BUSY);

    if (rc == USBD_FAIL) {
        return 0; // или -1, чтобы сигнализировать об ошибке
    }
    return len;
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pin : PB15 */
  GPIO_InitStruct.Pin = GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

}

extern uint8_t g_rx_buffer[256];
extern volatile uint32_t g_rx_len;
extern volatile uint8_t g_rx_flag;

int main(void)
{
  SystemInit();
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
//  MX_USB_DEVICE_Init();

  LED_RESET;
  init_jtag();

  uint8_t ir_data_in[1] = {0xfe};
  uint8_t ir_data_out[1];
  ir_scan(ir_data_in, ir_data_out, 8);
  uint8_t dr_data_in[4] = {0x0, 0x0, 0x0, 0x0};
  uint8_t dr_data_out[4] = {0x0};
  dr_scan(dr_data_in, dr_data_out, 32);


  LED_SET;
  while(1);

  // DMI arc

  while (1){
    if(g_rx_flag){
      g_rx_flag = 0;
      if (g_rx_len < sizeof(g_rx_buffer)) {
          g_rx_buffer[g_rx_len] = '\0';
          handle_command(g_rx_buffer, g_rx_len);
      }
    }
  }
}

void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
