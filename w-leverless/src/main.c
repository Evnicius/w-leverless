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

K_SEM_DEFINE(instance_monitor_sem, 0, 1);

volatile uint32_t available_instance_count = 1;

void get_acesss(void) {
	k_sem_take(&instance_monitor_sem, K_FOREVER);

	available_instance_count--;
	printk("Instance count decremented: available_instance_count = %d\n", available_instance_count);
}

void release_access(void) {
	available_instance_count++;
	printk("sem count= %u\n", k_sem_count_get(&instance_monitor_sem));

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
static struct gpio_callback callbacks[ARRAY_SIZE(buttons)];
static void button_isr(const struct device *port, struct gpio_callback *cb, uint32_t pins) {
	for (size_t i = 0; i < ARRAY_SIZE(led); i++) {
		gpio_pin_toggle_dt(&led[i]);
	}
	printk("toggling LEDs\n");

	// k_sem_give(&instance_monitor_sem);
	release_access();
}

void thread0_input_thread(void) {
	//get_acesss();

	int64_t locked_until[ARRAY_SIZE(buttons)] = {0};
	uint32_t state = 0;
	k_timeout_t timeout = K_NO_WAIT;
	while(1) {
		k_sem_take(&instance_monitor_sem, timeout);
		available_instance_count--;

		int64_t now = k_uptime_ticks();
		int64_t next = INT64_MAX;
		uint32_t previous = state;

		for (size_t i = 0; i < ARRAY_SIZE(buttons); i++) {
			if (now >= locked_until[i]) {
				bool pressed = gpio_pin_get_dt(&buttons[i]) > 0;

				if (pressed != ((state & BIT(i)) != 0)) {
					state ^= BIT(i);
					locked_until[i] = now + k_ms_to_ticks_ceil64(DEBOUNCE_MS);
				}
			}

			if (locked_until[i] > now) {
				next = MIN(next, locked_until[i]);
			}
		}

		// output to whatever protocol used (USB, ESB, BT)
		if (state != previous) {
			printk("state: 0x%08x\n", state);
			if (state == 0b1) {
				printk("up input\n");
			}
			else if (state == 0b10) {
				printk("down input\n");
			}
			else if (state == 0b100) {
				printk("left input\n");
			}
			else if (state == 0b1000) {
				printk("right input\n");
			}
		}

		timeout = (next == INT64_MAX) ? K_FOREVER : K_TICKS (next - now);

	}
}

// void thread1(void) {
// 	while(1) {
// 		release_access();
// 	}
// }

volatile static uint8_t led_status;



void init_button(void) {

	int ret;

	if (!device_is_ready(button.port)) {
		return;
	}

	ret = gpio_pin_configure_dt(&button, GPIO_INPUT);
	if (ret < 0) return;

	ret = gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_TO_ACTIVE);
	if (ret < 0) return;

	gpio_init_callback(&button_cb_data, button_pressed, BIT(button.pin));
	gpio_add_callback(button.port, &button_cb_data);
}

void init_buttons(void) {

	int ret;

	for (size_t i = 0; i < ARRAY_SIZE(buttons); i++) {
		const struct gpio_dt_spec *btn = &buttons[i];

		if (!device_is_ready(btn->port)) {
			return;
		}
		ret = gpio_pin_configure_dt(btn, GPIO_INPUT);
		if (ret < 0) return;

		ret = gpio_pin_interrupt_configure_dt(btn, GPIO_INT_EDGE_BOTH);
		if (ret < 0) return;

		gpio_init_callback(&callbacks[i], button_isr, BIT(btn->pin));
		gpio_add_callback(btn->port, &callbacks[i]);
	}
}

static int init_led() {

	int ret;

	for (size_t i = 0; i < ARRAY_SIZE(led); i++) {
		if (!gpio_is_ready_dt(&led[i])) return -1;
		ret = gpio_pin_configure_dt(&led[i], GPIO_OUTPUT_ACTIVE);
		if (ret < 0) return -1;
	}

	for (size_t i = 0; i < ARRAY_SIZE(led); i++) {
		gpio_pin_toggle_dt(&led[i]);
	}
	printk("toggling LEDs\n");

	return 0;
}


int main(void)
{

	init_buttons();
	init_led();


	return 0;
}

K_THREAD_DEFINE(thread0_input_thread_id, STACKSIZE, thread0_input_thread, NULL, NULL, NULL, THREAD0_INPUT_PRIORITY, 0, 0);
// K_THREAD_DEFINE(thread1_id, STACKSIZE, thread1, NULL, NULL, NULL, THREAD1_PRIORITY, 0, 0);