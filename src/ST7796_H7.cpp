// G6LBQ ST7796 Display Driver
// https://g6lbq.blogspot.com/
// ST7796_H7.cpp — single definition of shared driver variables
#include "ST7796_H7.h"

uint16_t _st_tx[ST_BUF_PIXELS] __attribute__((aligned(32)));
uint16_t _st_rx[ST_BUF_PIXELS] __attribute__((aligned(32)));
SPIClass* _st_spi_ptr = nullptr;
GPIO_TypeDef* _st_cs_port = nullptr;
GPIO_TypeDef* _st_dc_port = nullptr;
uint32_t      _st_cs_mask = 0;
uint32_t      _st_dc_mask = 0;
