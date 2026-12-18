
#include <stdint.h>
#include "unity.h"
#include "driver/gpio.h"
#include "app_ledattn.h"

/* Include the original implementation without modifying it. */
#include "app_ledattn.c"

/* Mock GPIO state */
static gpio_config_t captured_config;
static gpio_num_t captured_pin;
static uint32_t captured_level;
static int config_called;
static int level_called;

int gpio_config(const gpio_config_t *config)
{
    captured_config = *config;
    config_called++;
    return 0;
}

int gpio_set_level(gpio_num_t pin, uint32_t level)
{
    captured_pin = pin;
    captured_level = level;
    level_called++;
    return 0;
}

void setUp(void)
{
    config_called = 0;
    level_called = 0;
    captured_level = 999;
}

void tearDown(void)
{
}

/* Test LED initialization */
void test_led_init_configures_gpio(void)
{
    appled_init();

    TEST_ASSERT_EQUAL_INT(1, config_called);
    TEST_ASSERT_EQUAL_UINT64(
        (1ULL << ATTN_LED_PIN),
        captured_config.pin_bit_mask
    );

    TEST_ASSERT_EQUAL_INT(
        GPIO_MODE_OUTPUT,
        captured_config.mode
    );

    TEST_ASSERT_EQUAL_INT(
        GPIO_PULLUP_DISABLE,
        captured_config.pull_up_en
    );

    TEST_ASSERT_EQUAL_INT(
        GPIO_PULLDOWN_ENABLE,
        captured_config.pull_down_en
    );

    TEST_ASSERT_EQUAL_INT(
        GPIO_INTR_DISABLE,
        captured_config.intr_type
    );
}

/* Test LED starts OFF */
void test_led_init_starts_off(void)
{
    appled_init();

    TEST_ASSERT_EQUAL_INT(1, level_called);
    TEST_ASSERT_EQUAL_INT(ATTN_LED_PIN, captured_pin);
    TEST_ASSERT_EQUAL_UINT32(0, captured_level);
}

/* Test LED turns ON */
void test_led_turns_on(void)
{
    appled_set(true);

    TEST_ASSERT_EQUAL_INT(ATTN_LED_PIN, captured_pin);
    TEST_ASSERT_EQUAL_UINT32(1, captured_level);
}

/* Test LED turns OFF */
void test_led_turns_off(void)
{
    appled_set(false);

    TEST_ASSERT_EQUAL_INT(ATTN_LED_PIN, captured_pin);
    TEST_ASSERT_EQUAL_UINT32(0, captured_level);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_led_init_configures_gpio);
    RUN_TEST(test_led_init_starts_off);
    RUN_TEST(test_led_turns_on);
    RUN_TEST(test_led_turns_off);

    return UNITY_END();
}
