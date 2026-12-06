/*
@file irq_gpio.c
@brief: 基于中断的按键驱动程序
@author: lai
@date: 2026年12月6日21点40分
*/
/*
关于中断的api
1. request_irq(unsigned int irq, irq_handler_t handler, unsigned long flags, const char *name, void *dev)
@param irq: 中断号
@param handler: 中断处理函数
@param flags: 中断标志
@param name: 中断名称
@param dev: 中断处理函数的参数
@return: 成功返回0，失败返回错误码
@brief: 申请中断
2. free_irq(unsigned int irq, void *dev_id)
@param irq: 中断号
@param dev_id: 中断处理函数的参数
@brief: 释放中断
3. irqreturn_t (*irq_handler_t)(int irq, void *dev_id)
@param irq: 中断号
@param dev_id: 中断处理函数的参数
@return: 成功返回IRQ_HANDLED，失败返回IRQ_NONE
@brief: 中断处理函数
4. disable_irq(unsigned int irq)
@param irq: 中断号
@brief: 禁用中断
5. enable_irq(unsigned int irq)
@param irq: 中断号
@brief: 启用中断
6. local_irq_disable()
@brief: 禁用本地中断
7. local_irq_enable()
@brief: 启用本地中断
8. disable_irq_nosync(unsigned int irq)
@param irq: 中断号
@brief: 异步禁用中断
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
#include <linux/interrupt.h>
#include <linux/string.h>
#define IRQ_CNT 1
#define IRQ_NAME "irq_gpio"
#define IRQ_ON 1
#define IRQ_OFF 0
static dev_t irq_devid;            /* 设备号 */
static int irq_major;              /* 主设备号 */
static int irq_minor;              /* 次设备号 */
static struct cdev irq_cdev;       /* cdev */
static struct class *irq_class;    /* 类 */
static struct device *irq_device;  /* 设备 */
static int irq_gpio;               /* 中断 GPIO 编号 */
static struct gpio_desc *irq_gpio_desc; /* GPIO 描述符 */
static atomic_t irq_state;         /* 中断状态 */
static int irq_num;                /* 中断号 */

static int irq_gpio_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &irq_state; /* 设置私有数据 */
    return 0;
}
static int irq_gpio_release(struct inode *inode, struct file *filp)
{
    return 0;
}
static ssize_t irq_gpio_write(struct file *filp, const char __user *buf, size_t cnt, loff_t *offt)
{
    int ret;
    unsigned char databuf[1];
    atomic_t *state = filp->private_data;   
     ret = copy_from_user(databuf, buf, cnt);
    if(ret < 0){
        printk("copy_from_user failed\r\n");
        return -EFAULT;
    }
    if(databuf[0] == IRQ_ON){
        atomic_set(state, IRQ_ON);
        enable_irq(irq_num);
    }else if(databuf[0] == IRQ_OFF){
        atomic_set(state, IRQ_OFF);
        disable_irq(irq_num);
    }
    return cnt;
}
static struct file_operations irq_gpio_fops = {
    .owner = THIS_MODULE,
    .open = irq_gpio_open,
    .release = irq_gpio_release,
    .write = irq_gpio_write,
};
static int gpio_probe(struct platform_device *pdev)
{

}
static void gpio_remove(struct platform_device *pdev)
{

}
static const struct of_device_id irq_gpio_of_match[] = {
    { .compatible = "lai,irq_gpio" },
    { }
};
static struct platform_driver irq_gpio_driver = {
    .probe = gpio_probe,
    .remove = gpio_remove,
    .driver = {
        .name = "irq_gpio",
        .of_match_table = irq_gpio_of_match,
    },
};
static __init int irq_gpio_init(void)
{
    int ret;
    ret = platform_driver_register(&irq_gpio_driver);
    if(ret < 0){
        printk("platform_driver_register failed\r\n");
        return ret;
    }
    return 0;
}
static __exit void irq_gpio_exit(void)
{
    platform_driver_unregister(&irq_gpio_driver);
    printk("irq_gpio_exit\r\n");
}

module_init(irq_gpio_init);
module_exit(irq_gpio_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");
MODULE_DESCRIPTION("基于中断的按键驱动程序");