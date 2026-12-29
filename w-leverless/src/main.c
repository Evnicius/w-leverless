#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/gpio.h>

#define STACKSIZE 1024

#define THREAD0_INPUT_PRIORITY 4
#define THREAD1_PRIORITY 5

#define BUTTON_SPEC(node_id) GPIO_DT_SPEC_GET(node_id, gpios)
#define DEBOUNCE_MS 5

// TODO: Remove this? Forgot what this is
struct work_info {
	struct k_work work;
	char name[25];
} my_work;



K_SEM_DEFINE(instance_monitor_sem, 0, 1);

volatile uint32_t available_instance_count = 1;

void get_acesss(void) {
	k_sem_take(&instance_monitor_sem, K_FOREVER);

	available_instance_count--;
	printk("Instance count decremented: available_instance_count = %d\n", available_instance_count);
}

void release_access(void) {
	available_instance_count++;
	printk("Instance count incremented: available_instance_count = %d\n", available_instance_count);

	k_sem_give(&instance_monitor_sem);
}

static struct gpio_callback button_cb_data;
static struct gpio_callback pin_cb_data;

static const struct gpio_dt_spec led[] = {
	GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(led1), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(led2), gpios),
	GPIO_DT_SPEC_GET(DT_ALIAS(led3), gpios),
};

void button_pressed(const struct device *dev, struct gpio_callback *cb, uint32_t pins) {
	for (size_t i = 0; i < ARRAY_SIZE(led); i++) {
		gpio_pin_toggle_dt(&led[i]);
	}
	printk("toggling LEDs\n");
}

static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);
// TODO: 26-12-28 continue GPIO cardinal button implementation 
static const struct gpio_dt_spec buttons[] = {
	DT_FOREACH_CHILD_SEP(DT_PATH(cardinal_buttons), BUTTON_SPEC, (,))
};

void thread0_input_thread(void) {
	while(1) {
		get_acesss();
		gpio_init_callback(&button_cb_data, button_pressed, BIT(button.pin));
		gpio_add_callback(button.port, &button_cb_data);
	}
}

void thread1(void) {
	while(1) {
		release_access();
	}
}

volatile static uint8_t led_status;



static int init_button(void) {

	int ret;

	if (!device_is_ready(button.port)) {
		return -1;
	}

	ret = gpio_pin_configure_dt(&button, GPIO_INPUT);
	if (ret < 0) {
		return -1;
	}
	/* STEP 3 - Configure the interrupt on the button's pin */
	ret = gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_TO_ACTIVE);
}

static int init_led() {

	int ret;

	for (size_t i = 0; i < ARRAY_SIZE(led); i++) {
		if (!gpio_is_ready_dt(&led[i])) return -1;
		ret = gpio_pin_configure_dt(&led[i], GPIO_OUTPUT_ACTIVE);
		if (ret < 0) return -1;
	}
}


int main(void)
{

	init_button();
	init_led();


	return 0;
}

K_THREAD_DEFINE(thread0_input_thread_id, STACKSIZE, thread0_input_thread, NULL, NULL, NULL, THREAD0_INPUT_PRIORITY, 0, 0);
K_THREAD_DEFINE(thread1_id, STACKSIZE, thread1, NULL, NULL, NULL, THREAD1_PRIORITY, 0, 0);