/*
@file:key_gpio.c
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
宏定义
*/
#define DEVICE_NAME "imxaes_key"
#define CLASS_NAME "imxaes_key_class"
#define DRIVER_NAME "imxaes-key-gpio"

/*
函数声明
*/
int key_get_state(struct gpio_desc *gpio);
static int key_open(struct inode *inode, struct file *file);
static int key_release(struct inode *inode, struct file *file);
static ssize_t key_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);
static int gpio_key_probe(struct platform_device *pdev);
static void gpio_key_remove(struct platform_device *pdev);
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
struct key_gpio_dev key_dev;
/*
内核驱动函数结构体
*/
static const struct file_operations key_fops = {
    .owner = THIS_MODULE,
    .open = key_open,
    .release = key_release,
    .read = key_read,
};
/*
匹配设备树
*/
static const struct of_device_id gpio_key_of_match[] = {
    { .compatible = "imxaes-key-gpio" },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, gpio_key_of_match);
/*
platform驱动结构体 
*/

static struct platform_driver gpio_key_driver = {
    .probe = gpio_key_probe,
    .remove = gpio_key_remove,
    .driver = {
        .name = "gpio_key",
        .of_match_table = gpio_key_of_match,
    },
};
/*
@brief:这是按键打开函数实现
@param:inode:inode结构体
@param:file:file结构体
@return:0表示成功
*/
static int key_open(struct inode *inode, struct file *file)
{
    file->private_data = &key_dev;
    pr_info("key_open: device opened\n");
    return 0;
}
/*
@brief:这是按键释放函数实现
@param:inode:inode结构体
@param:file:file结构体
@return:0表示成功
 */
static int key_release(struct inode *inode, struct file *file)
{
    pr_info("key_release: device closed\n");
    return 0;
}
/*
@brief:这是按键读取函数实现
@param:file:file结构体
@param:buf:用户空间缓冲区
@param:count:读取的字节数
@param:ppos:文件位置
@return:读取的字节数
*/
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
/*
@brief:probe函数实现
@param:pdev:platform设备结构体
@return:0表示成功

*/
static int gpio_key_probe(struct platform_device *pdev)
{
    int ret;
    //从设备书获取gpio
    key_dev.gpio = gpiod_get(&pdev->dev, NULL, GPIOD_IN);
    if (IS_ERR(key_dev.gpio))
        return PTR_ERR(key_dev.gpio);
    //分配设备号
    ret = alloc_chrdev_region(&key_dev.devid, 0, 1, DEVICE_NAME);
    if (ret)
        goto err_gpio;
    key_dev.major = MAJOR(key_dev.devid);
    key_dev.minor = MINOR(key_dev.devid);
    //初始化cdev
    cdev_init(&key_dev.cdev, &key_fops);
    ret = cdev_add(&key_dev.cdev, key_dev.devid, 1);
    if (ret) {
        pr_err("key_probe: cdev_add failed\n");
        goto err_chrdev;
    }
    //创建设备类
    key_dev.class = class_create(CLASS_NAME);
    if (IS_ERR(key_dev.class)) {
        pr_err("key_probe: class_create failed\n");
        ret = PTR_ERR(key_dev.class);
        goto err_cdev;
    
    }
    key_dev.device = device_create(key_dev.class, &pdev->dev,
                                     key_dev.devid, NULL, DEVICE_NAME);
    if (IS_ERR(key_dev.device)) {
        pr_err("key_probe: device_create failed\n");
        ret = PTR_ERR(key_dev.device);
        goto err_class;
    }

    platform_set_drvdata(pdev, &key_dev);
    pr_info("key_probe: device registered as %s (major %d)\n",
            DEVICE_NAME, key_dev.major);

    return 0;
err_class:
    class_destroy(key_dev.class);
err_cdev:
    cdev_del(&key_dev.cdev);
err_chrdev:
    unregister_chrdev_region(key_dev.devid, 1);
err_gpio:
    gpiod_put(key_dev.gpio);
    return ret;
}
/*
@brief:remove函数实现
@param:pdev:platform设备结构体
@return:无
*/
static void gpio_key_remove(struct platform_device *pdev)
{
    struct key_gpio_dev *dev = platform_get_drvdata(pdev);

    pr_info("key_remove: removing device\n");

    if (dev) 
    {
        gpiod_put(key_dev.gpio);
        device_destroy(dev->class, dev->devid);
        class_destroy(dev->class);
        cdev_del(&dev->cdev);
        unregister_chrdev_region(dev->devid, 1);
        gpiod_put(dev->gpio);
    }

    pr_info("key_remove: device removed\n");
}
int key_get_state(struct gpio_desc *gpio)
{
    key_dev.key_val = gpiod_get_value(gpio);

    /* 返回 0=按下，1=松开 */
    return !key_dev.key_val;
}
/*
@brief:初始化函数
*/
static int __init gpio_key_init(void)
{
    int ret;
    //注册platform驱动
    ret=platform_driver_register(&gpio_key_driver);
    if (ret) {
        pr_err("key_init: platform_driver_register failed\n");
        return ret;
    }
    return 0;
}
static void __exit gpio_key_exit(void)
{
    //注销platform驱动
    platform_driver_unregister(&gpio_key_driver);
}
module_init(gpio_key_init);
module_exit(gpio_key_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");
MODULE_DESCRIPTION("GPIO Key Driver");
/*
@brief:这是获取按键状态的函数
@param:gpio:gpio描述符
@return:按键状态
*/

