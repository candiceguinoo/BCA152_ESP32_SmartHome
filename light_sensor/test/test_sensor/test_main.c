
#include <setjmp.h>
#include <stdint.h>
#include <stdbool.h>

#include "unity.h"
#include "app_sensor.h"
#include "driver/gpio.h"
#include "freertos/task.h"

#include "../../src/app_sensor.c"

/* Mock GPIO state */
static int mock_gpio_level;
static int mock_gpio_pin;
static gpio_config_t mock_gpio_config;
static int mock_gpio_config_called;

/* Mock FreeRTOS state */
static TaskFunction_t captured_task;
static int mock_task_created;
static unsigned int mock_stack_depth;
static UBaseType_t mock_priority;

/* Task control */
static jmp_buf task_exit;
static int delay_count;

/* Callback tracking */
static int callback_count;
static bool callback_state;

/* GPIO mocks */
int gpio_config(const gpio_config_t *config)
{
    mock_gpio_config = *config;
    mock_gpio_config_called++;
    return 0;
}

int gpio_get_level(gpio_num_t pin)
{
    mock_gpio_pin = pin;
    return mock_gpio_level;
}

/* FreeRTOS mocks */
int xTaskCreate(
    TaskFunction_t task,
    const char *name,
    unsigned int stack_depth,
    void *parameters,
    UBaseType_t priority,
    TaskHandle_t *task_handle)
{
    (void)name;
    (void)parameters;
    (void)task_handle;

    captured_task = task;
    mock_task_created++;
    mock_stack_depth = stack_depth;
    mock_priority = priority;

    return 1;
}

void vTaskDelay(unsigned int ticks)
{
    (void)ticks;

    delay_count++;

    /*
     * First delay: allow the sensor task to read GPIO.
     * Second delay: stop the infinite task loop.
     */
    if (delay_count >= 2)
    {
        longjmp(task_exit, 1);
    }
}

/* Callback mock */
static void sensor_callback(bool dark)
{
    callback_count++;
    callback_state = dark;
}

/* Reset test variables */
static void reset_mocks(void)
{
    mock_gpio_level = 0;
    mock_gpio_pin = -1;
    mock_gpio_config_called = 0;

    captured_task = NULL;
    mock_task_created = 0;
    mock_stack_depth = 0;
    mock_priority = 0;

    callback_count = 0;
    callback_state = false;

    delay_count = 0;
}

/* Run one iteration of the sensor task */
static void run_sensor_once(void)
{
    delay_count = 0;

    if (setjmp(task_exit) == 0)
    {
        captured_task(NULL);
    }
}

/* Unity setup */
void setUp(void)
{
    reset_mocks();
}

/* Test 1: GPIO is configured as input */
void test_gpio_is_configured_as_input(void)
{
    init_hw(sensor_callback);

    TEST_ASSERT_EQUAL(1, mock_gpio_config_called);
    TEST_ASSERT_EQUAL(
        1ULL << LDR_DO_PIN,
        mock_gpio_config.pin_bit_mask
    );
    TEST_ASSERT_EQUAL(GPIO_MODE_INPUT, mock_gpio_config.mode);
    TEST_ASSERT_EQUAL(GPIO_PULLUP_DISABLE, mock_gpio_config.pull_up_en);
    TEST_ASSERT_EQUAL(GPIO_PULLDOWN_DISABLE, mock_gpio_config.pull_down_en);
    TEST_ASSERT_EQUAL(GPIO_INTR_DISABLE, mock_gpio_config.intr_type);
}

/* Test 2: Initial state is BRIGHT */
void test_initial_state_is_bright(void)
{
    init_hw(sensor_callback);

    TEST_ASSERT_FALSE(is_light_low());
    TEST_ASSERT_EQUAL(1, mock_task_created);
    TEST_ASSERT_EQUAL(5, mock_priority);
}

/* Test 3: DARK reading triggers callback */
void test_dark_detection_triggers_callback(void)
{
    init_hw(sensor_callback);

    mock_gpio_level = LDR_DARK_LEVEL;
    run_sensor_once();

    TEST_ASSERT_EQUAL(1, callback_count);
    TEST_ASSERT_TRUE(callback_state);
    TEST_ASSERT_TRUE(is_light_low());
    TEST_ASSERT_EQUAL(LDR_DO_PIN, mock_gpio_pin);
}

/* Test 4: BRIGHT reading triggers callback after DARK */
void test_bright_detection_triggers_callback(void)
{
    init_hw(sensor_callback);

    mock_gpio_level = LDR_DARK_LEVEL;
    run_sensor_once();

    mock_gpio_level = !LDR_DARK_LEVEL;
    run_sensor_once();

    TEST_ASSERT_EQUAL(2, callback_count);
    TEST_ASSERT_FALSE(callback_state);
    TEST_ASSERT_FALSE(is_light_low());
}

/* Test 5: Repeated DARK readings do not trigger duplicate callbacks */
void test_repeated_dark_reading_does_not_trigger_duplicate_callback(void)
{
    init_hw(sensor_callback);

    mock_gpio_level = LDR_DARK_LEVEL;

    run_sensor_once();
    run_sensor_once();

    TEST_ASSERT_EQUAL(1, callback_count);
    TEST_ASSERT_TRUE(is_light_low());
}

/* Test 6: NULL callback is safe */
void test_null_callback_is_safe(void)
{
    init_hw(NULL);

    mock_gpio_level = LDR_DARK_LEVEL;
    run_sensor_once();

    TEST_ASSERT_TRUE(is_light_low());
}

/* Test runner */
int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_gpio_is_configured_as_input);
    RUN_TEST(test_initial_state_is_bright);
    RUN_TEST(test_dark_detection_triggers_callback);
    RUN_TEST(test_bright_detection_triggers_callback);
    RUN_TEST(test_repeated_dark_reading_does_not_trigger_duplicate_callback);
    RUN_TEST(test_null_callback_is_safe);

    return UNITY_END();
}
