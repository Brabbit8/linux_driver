/*
@file: beep_platform_dts.c
@brief: 蜂鸣器驱动程序基于总线设备模型和设备树
@author: lai
@date: 2026年12月4日15点41分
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

#define BEEP_CNT 1
#define BEEP_NAME "beep"
#define BEEP_OFF 0
#define BEEP_ON 1
/* 蜂鸣器设备结构体 */
struct beep_dev {
    dev_t devid;            /* 设备号 */
    int major;              /* 主设备号 */
    int minor;              /* 次设备号 */
    struct cdev cdev;       /* cdev */
    struct class *class;    /* 类 */
    struct device *device;  /* 设备 */
    int beep_gpio;          /* 蜂鸣器 GPIO 编号 */
    struct gpio_desc *beep_gpio_desc; /* GPIO 描述符 */
    atomic_t beep_state;    /* 蜂鸣器状态 */
};

struct beep_dev beep;       /* 蜂鸣器设备 */

/* 打开设备 */
static int beep_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &beep; /* 设置私有数据 */

    return 0;
}
/* 关闭设备 */
static int beep_release(struct inode *inode, struct file *filp)
{
    return 0;
}
/* 写数据 */
static ssize_t beep_write(struct file *filp, const char __user *buf, size_t cnt, loff_t *offt)
{
    int ret;
    unsigned char databuf[1];
    struct beep_dev *dev = filp->private_data;

    ret = copy_from_user(databuf, buf, cnt);
    if (ret < 0) {
        printk("kernel write failed!\r\n");
        return -EFAULT;
    }
    if (databuf[0] == BEEP_ON) {
        gpiod_set_value(dev->beep_gpio_desc, 0); /* 设置 GPIO 输出低电平，开蜂鸣器 */
        
         atomic_set(&dev->beep_state, 1); /* 设置蜂鸣器状态 */
    } else if (databuf[0] == BEEP_OFF) {
        gpiod_set_value(dev->beep_gpio_desc, 1); /* 设置 GPIO 输出高电平，关蜂鸣器 */
        atomic_set(&dev->beep_state, 0); /* 设置蜂鸣器状态 */
    } else {
        return -EINVAL;
    }
    return cnt;
}

/* 设备操作函数 */
static struct file_operations beep_fops = {
    .owner = THIS_MODULE,
    .open = beep_open,
    .release = beep_release,
    .write = beep_write,
};

/* platform 驱动 probe 函数 */
static int beep_probe(struct platform_device *pdev)
{
    //用gpio子系统的api获取GPIO编号
    beep.beep_gpio_desc = gpiod_get(&pdev->dev, "beep", GPIOD_OUT_HIGH);
    if (IS_ERR(beep.beep_gpio_desc)) 
    {
        dev_err(&pdev->dev, "Failed to get beep GPIO\n");
        return PTR_ERR(beep.beep_gpio_desc);
    }   
    /* 注册字符设备驱动 */
    if (beep.major) {
        beep.devid = MKDEV(beep.major, 0);
        register_chrdev_region(beep.devid, BEEP_CNT, BEEP_NAME);
    } else {
        alloc_chrdev_region(&beep.devid, 0, BEEP_CNT, BEEP_NAME);
        beep.major = MAJOR(beep.devid);
        beep.minor = MINOR(beep.devid);
    }
    /* 初始化 cdev */
    beep.cdev.owner = THIS_MODULE;
    cdev_init(&beep.cdev, &beep_fops);
    /* 添加 cdev */
    cdev_add(&beep.cdev, beep.devid, BEEP_CNT);
    /* 创建类 */
    beep.class = class_create( BEEP_NAME);
    if (IS_ERR(beep.class)) {
        return PTR_ERR(beep.class);
    }
    /* 创建设备 */
    beep.device = device_create(beep.class, NULL, beep.devid, NULL, BEEP_NAME);
    if (IS_ERR(beep.device)) {
        return PTR_ERR(beep.device);
    }
    return 0;
}

static void beep_remove(struct platform_device *pdev)
{
    
    /* 注销字符设备驱动 */
    cdev_del(&beep.cdev);
    unregister_chrdev_region(beep.devid, BEEP_CNT);
    /* 注销设备 */
    device_destroy(beep.class, beep.devid);
    /* 注销类 */
    class_destroy(beep.class);
    /* 释放 GPIO */
    gpiod_put(beep.beep_gpio_desc);
}
/* 匹配列表 */
static const struct of_device_id beep_of_match[] = {
    { .compatible = "imxaes,beep" },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, beep_of_match);
// platform 驱动结构体
static struct platform_driver beep_driver = {
    .probe = beep_probe,
    .remove = beep_remove,
    .driver = {
        .name = BEEP_NAME,
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(beep_of_match),
    },
};
/* 驱动入口函数 */
static int __init beep_init(void)
{
    return platform_driver_register(&beep_driver);
}
/* 驱动出口函数 */
static void __exit beep_exit(void)
{
    platform_driver_unregister(&beep_driver);
}
module_init(beep_init);
module_exit(beep_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");   