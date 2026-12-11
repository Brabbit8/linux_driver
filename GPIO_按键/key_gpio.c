/*
@file:gpio.c
@brief:这个是一个gpio按键驱动
@author:lai
@time:2026年12月10日23点11分
*/
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/gpio.h>
#include <linux/errno.h>
#include <linux/string.h>
/*
函数声明
*/
int key_get_state(struct gpio_desc *gpio);
static int key_open(struct inode *inode, struct file *file);
static int key_release(struct inode *inode, struct file *file);
static ssize_t key_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);
static int gpio_key_probe(struct platform_device *pdev);
static void gpio_key_remove();
//按键结构体
struct key_gpio_dev {
    dev_t devid;//设备号
    struct cdev cdev;//cdev结构体
    struct class *class;//类
    struct device *device;//设
    int major;//主设备号
    int minor;//次设备号
    struct gpio_desc *gpio;//gpio描述符
    int irq;//中断号
    int key_val;//按键值
};
struct key_gpio_dev *key_dev;

static const struct file_operations key_fops = {
    .owner = THIS_MODULE,
    .open = key_open,
    .release = key_release,
    .read = key_read,
};
static const struct of_device_id gpio_key_of_match[] = {
    { .compatible = "my-gpio-key" },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, gpio_key_of_match);
static struct platform_driver gpio_key_driver = {
    .probe = gpio_key_probe,
    .remove = gpio_key_remove,
    .driver = {
        .name = "gpio_key",
        .of_match_table = gpio_key_of_match,
    },
};
static int key_open(struct inode *inode, struct file *file)
{
    file->private_data = key_dev;
    pr_info("key_open: device opened\n");
    return 0;
}
static int key_release(struct inode *inode, struct file *file)
{
    pr_info("key_release: device closed\n");
    return 0;
}
static ssize_t key_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    struct key_gpio_dev *dev = file->private_data;
    int last_state, current_state;

    if (count < sizeof(int)) {
        pr_err("key_read: buffer too small\n");
        return -EINVAL;
    }

    /* Get current tutorial state: 0=pressed, 1=released */
    last_state = key_get_state(dev->gpio);

    /* Wait for GPIO state change */
    while (1) {
        /* Check for signals (Ctrl+C) */
        if (signal_pending(current)) {
            return -ERESTARTSYS;
        }

        current_state = key_get_state(dev->gpio);
        if (current_state != last_state) {
            /* Return the app convention: 1=pressed, 0=released */
            int key_value = !current_state;
            if (copy_to_user(buf, &key_value, sizeof(key_value))) {
                pr_err("key_read: copy_to_user failed\n");
                return -EFAULT;
            }
            return sizeof(key_value);
        }
        schedule();
    }
}
static int gpio_key_probe(struct platform_device *pdev)
{
    key_dev->gpio=gpiod_get(&pdev->dev,NULL, GPIOD_IN);
    if (IS_ERR(key_dev->gpio)) {
        return PTR_ERR(key_dev->gpio);
    }
    return 0;
}
static void gpio_key_remove()
{

}
int key_get_state(struct gpio_desc *gpio)
{
    key_dev->key_val = gpiod_get_value(gpio);

    /* 返回 0=按下，1=松开 */
    return !key_dev->key_val;
}
module_platform_driver(gpio_key_driver);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");
MODULE_DESCRIPTION("GPIO Key Driver");
/*
@brief:这是获取按键状态的函数
@param:gpio:gpio描述符
@return:按键状态
*/

