// SPDX-License-Identifier: GPL-2.0
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/uaccess.h>

#define LED_NAME "my_led"
#define LED_BIT BIT(3)

struct led_data {
	struct cdev cdev;
	void __iomem *reg[5];
};

static dev_t led_devno;
static struct class *led_class;

static int led_open(struct inode *inode, struct file *file)
{
	struct led_data *led;

	led = container_of(inode->i_cdev, struct led_data, cdev);
	file->private_data = led;
	return 0;
}

static ssize_t led_write(struct file *file, const char __user *buf,
			 size_t count, loff_t *ppos)
{
	struct led_data *led = file->private_data;
	char value;
	u32 reg;
	bool on;

	if (!count)
		return 0;
	if (copy_from_user(&value, buf, 1))
		return -EFAULT;
	if (value != '0' && value != '1')
		return -EINVAL;
	on = value == '1';

	/* Enable GPIO1 clock; select GPIO mode and configure the pad. */
	reg = readl(led->reg[0]) | (3U << 26);
	writel(reg, led->reg[0]);
	writel(0x5, led->reg[1]);
	writel(0x10b0, led->reg[2]);

	/* LED is active-low: write 1 to turn it off, 0 to turn it on. */
	reg = readl(led->reg[3]);
	if (on)
		reg &= ~LED_BIT;
	else
		reg |= LED_BIT;
	writel(reg, led->reg[3]);

	reg = readl(led->reg[4]) | LED_BIT;
	writel(reg, led->reg[4]);

	return count;
}

static const struct file_operations led_fops = {
	.owner = THIS_MODULE,
	.open = led_open,
	.write = led_write,
	.llseek = noop_llseek,
};

static int led_probe(struct platform_device *pdev)
{
	struct led_data *led;
	struct resource *res;
	struct device *dev;
	int i, ret;

	led = devm_kzalloc(&pdev->dev, sizeof(*led), GFP_KERNEL);
	if (!led)
		return -ENOMEM;

	for (i = 0; i < ARRAY_SIZE(led->reg); i++) {
		res = platform_get_resource(pdev, IORESOURCE_MEM, i);
		if (!res)
			return -EINVAL;
		led->reg[i] = devm_ioremap(&pdev->dev, res->start,
					   resource_size(res));
		if (!led->reg[i])
			return -ENOMEM;
	}

	cdev_init(&led->cdev, &led_fops);
	led->cdev.owner = THIS_MODULE;
	ret = cdev_add(&led->cdev, led_devno, 1);
	if (ret)
		return ret;

	dev = device_create(led_class, &pdev->dev, led_devno, NULL, "myled");
	if (IS_ERR(dev)) {
		ret = PTR_ERR(dev);
		cdev_del(&led->cdev);
		return ret;
	}

	platform_set_drvdata(pdev, led);
	dev_info(&pdev->dev, "matched; write 1 to turn LED on, 0 to turn it off\n");
	return 0;
}

static void led_remove(struct platform_device *pdev)
{
	struct led_data *led = platform_get_drvdata(pdev);

	device_destroy(led_class, led_devno);
	cdev_del(&led->cdev);
	dev_info(&pdev->dev, "removed\n");
}

static struct platform_driver led_driver = {
	.probe = led_probe,
	.remove = led_remove,
	.driver = {
		.name = LED_NAME,
	},
};

static int __init led_driver_init(void)
{
	int ret;

	ret = alloc_chrdev_region(&led_devno, 0, 1, LED_NAME);
	if (ret)
		return ret;

	led_class = class_create(LED_NAME);
	if (IS_ERR(led_class)) {
		ret = PTR_ERR(led_class);
		unregister_chrdev_region(led_devno, 1);
		return ret;
	}

	ret = platform_driver_register(&led_driver);
	if (ret) {
		class_destroy(led_class);
		unregister_chrdev_region(led_devno, 1);
	}
	return ret;
}

static void __exit led_driver_exit(void)
{
	platform_driver_unregister(&led_driver);
	class_destroy(led_class);
	unregister_chrdev_region(led_devno, 1);
}

module_init(led_driver_init);
module_exit(led_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Lai");
MODULE_DESCRIPTION("Simple i.MX6ULL Mini platform LED test driver");
