// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>

/* i.MX6ULL Mini LED resources: CCM, IOMUXC and GPIO1_IO03 registers. */
static struct resource led_resource[] = {
	DEFINE_RES_MEM(0x020c406c, 0x4), /* CCM_CCGR1 */
	DEFINE_RES_MEM(0x020e0068, 0x4), /* SW_MUX_GPIO1_IO03 */
	DEFINE_RES_MEM(0x020e02f4, 0x4), /* SW_PAD_GPIO1_IO03 */
	DEFINE_RES_MEM(0x0209c000, 0x4), /* GPIO1_DR */
	DEFINE_RES_MEM(0x0209c004, 0x4), /* GPIO1_GDIR */
};

static void led_device_release(struct device *dev)
{
	/* led_device is statically allocated. */
}

static struct platform_device led_device = {
	.name = "my_led",
	.id = -1,
	.num_resources = ARRAY_SIZE(led_resource),
	.resource = led_resource,
	.dev = {
		.release = led_device_release,
	},
};

static int __init led_device_init(void)
{
	return platform_device_register(&led_device);
}

static void __exit led_device_exit(void)
{
	platform_device_unregister(&led_device);
}

module_init(led_device_init);
module_exit(led_device_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("i.MX6ULL Mini LED platform device");
