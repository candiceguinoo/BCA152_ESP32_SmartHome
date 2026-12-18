#include <stdint.h>
#include <stdbool.h>

#include "unity.h"
#include "driver/gpio.h"
#include "../../src/app_sw.c"

/* GPIO mock state */
static int gpio_set_calls;
static int gpio_config_calls;
static gpio_num_t captured_gpio;
static uint32_t captured_level;
static gpio_config_t captured_config;

int gpio_set_level(gpio_num_t gpio_num, uint32_t level)
{
    gpio_set_calls++;
    captured_gpio = gpio_num;
    captured_level = level;
    return 0;
}

int gpio_config(const gpio_config_t *config)
{
    gpio_config_calls++;

    if (config != NULL) {
        captured_config = *config;
    }

    return 0;
}

static void reset_mocks(void)
{
    gpio_set_calls = 0;
    gpio_config_calls = 0;
    captured_gpio = -1;
    captured_level = 99;
    captured_config = (gpio_config_t){0};
}

void setUp(void)
{
    reset_mocks();
}

void tearDown(void)
{
}

/* Initialization tests */
void test_init_hw_sets_relay_off(void)
{
    init_hw();

    TEST_ASSERT_FALSE(switch_get());
    TEST_ASSERT_EQUAL_INT(2, gpio_set_calls);
    TEST_ASSERT_EQUAL_INT(RELAY_PIN, captured_gpio);
    TEST_ASSERT_EQUAL_INT(RELAY_OFF_LEVEL, captured_level);
}

void test_init_hw_configures_relay_as_output(void)
{
    init_hw();

    TEST_ASSERT_EQUAL_INT(1, gpio_config_calls);
    TEST_ASSERT_EQUAL_UINT64(
        (1ULL << RELAY_PIN),
        captured_config.pin_bit_mask);
    TEST_ASSERT_EQUAL_INT(
        GPIO_MODE_OUTPUT,
        captured_config.mode);
    TEST_ASSERT_EQUAL_INT(
        GPIO_INTR_DISABLE,
        captured_config.intr_type);
}

void test_init_hw_uses_correct_relay_pull_configuration(void)
{
    init_hw();

    TEST_ASSERT_EQUAL_INT(
        RELAY_OFF_LEVEL ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        captured_config.pull_up_en);

    TEST_ASSERT_EQUAL_INT(
        RELAY_OFF_LEVEL ? GPIO_PULLDOWN_DISABLE : GPIO_PULLDOWN_ENABLE,
        captured_config.pull_down_en);
}

/* Relay control tests */
void test_switch_set_on(void)
{
    init_hw();
    reset_mocks();

    switch_set(true);

    TEST_ASSERT_TRUE(switch_get());
    TEST_ASSERT_EQUAL_INT(1, gpio_set_calls);
    TEST_ASSERT_EQUAL_INT(RELAY_PIN, captured_gpio);
    TEST_ASSERT_EQUAL_INT(RELAY_ON_LEVEL, captured_level);
}

void test_switch_set_off(void)
{
    init_hw();
    reset_mocks();

    switch_set(false);

    TEST_ASSERT_FALSE(switch_get());
    TEST_ASSERT_EQUAL_INT(1, gpio_set_calls);
    TEST_ASSERT_EQUAL_INT(RELAY_PIN, captured_gpio);
    TEST_ASSERT_EQUAL_INT(RELAY_OFF_LEVEL, captured_level);
}

void test_switch_set_updates_state_repeatedly(void)
{
    init_hw();

    switch_set(true);
    TEST_ASSERT_TRUE(switch_get());

    switch_set(false);
    TEST_ASSERT_FALSE(switch_get());

    switch_set(true);
    TEST_ASSERT_TRUE(switch_get());
}

void test_switch_get_initial_state_is_off(void)
{
    init_hw();

    TEST_ASSERT_FALSE(switch_get());
}

/* Test runner */
int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_init_hw_sets_relay_off);
    RUN_TEST(test_init_hw_configures_relay_as_output);
    RUN_TEST(test_init_hw_uses_correct_relay_pull_configuration);
    RUN_TEST(test_switch_set_on);
    RUN_TEST(test_switch_set_off);
    RUN_TEST(test_switch_set_updates_state_repeatedly);
    RUN_TEST(test_switch_get_initial_state_is_off);

    return UNITY_END();
}
