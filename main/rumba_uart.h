#ifndef RUMBA_UART_H
#define RUMBA_UART_H

#include "esp_err.h"

void rumba_uart_init(void);
void rumba_uart_send(const char* data);

// This tells rumba_uart.c that the parsing logic exists elsewhere
void rumba_parse_incoming_json(const char* json_str);

#endif