
#ifndef MOCK_GPIO_H
#define MOCK_GPIO_H

#include <stdint.h>

typedef int gpio_num_t;

typedef struct {
    uint64_t pin_bit_mask;
    int mode;
    int pull_up_en;
    int pull_down_en;
    int intr_type;
} gpio_config_t;

#define GPIO_MODE_OUTPUT 1
#define GPIO_PULLUP_DISABLE 0
#define GPIO_PULLDOWN_ENABLE 1
#define GPIO_INTR_DISABLE 0

int gpio_config(const gpio_config_t *config);
int gpio_set_level(gpio_num_t gpio_num, uint32_t level);

#endif
