#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/gpio.h>
#include <linux/of.h>
#define LED_NAME "led_drv"

const char *tmp;
static dev_t major;
static int g_ledcnt;
static struct led_desc led_desc[10];
static struct cdev *led_cdev;
static struct class *led_class;
static struct device *led_device;



static int led_drv_open(struct inode *inode, struct file *file)
{
    /* open 逻辑 */
    printk(KERN_INFO "LED device opened\n");
    return 0;
}

static int led_drv_write(struct file *file,
                         const char __user *buf,
                         size_t count,
                         loff_t *ppos)
{
    /* write 逻辑 */
    printk(KERN_INFO "LED device write called\n");
    return count;
}static struct file_operations led_drv_fops = {
    .owner = THIS_MODULE,
    .open = led_drv_open,
    .write = led_drv_write,
};


static int led_probe(struct platform_device *pdev)
{
    static int minor;
    if(!pdev->dev.of_node) 
    {/* 检查设备树节点是否存在 */
        struct resource *ret;
        if (!ret) 
        {
            printk(KERN_ERR "Failed to get memory resource for LED device\n");
            return -ENODEV;
        }
        ret=platform_get_resource(pdev, IORESOURCE_MEM, 0);
        if (!ret) 
        {
            printk(KERN_ERR "No memory resource found for LED device\n");
            return -ENODEV;
            minor=g_ledcnt;
            led_desc[minor].pin=ret->start;
        }
    }
    else
    {
        of_property_read_string(pdev->dev.of_node, "compatible", &tmp);
        printk(KERN_INFO "LED device compatible: %s\n", tmp);
        minor=g_ledcnt;
        led_desc[minor].pin=tmp[6]-'0';
    }


    int ret;
    ret=alloc_chrdev_region(&major, 0, 1, LED_NAME);
    if(ret<0)
    {
        printk(KERN_ERR "Failed to allocate char device region\n");
        return ret;
    }
    cdev_init(led_cdev, &led_drv_fops);
    ret=cdev_add(led_cdev, major, 1);
    if(ret<0)
    {
        printk(KERN_ERR "Failed to add char device\n");
        unregister_chrdev_region(major, 1);
        return ret;
    }
    led_class=class_create(LED_NAME);
    if(IS_ERR(led_class))
    {
        printk(KERN_ERR "Failed to create class\n");
        cdev_del(led_cdev);
        unregister_chrdev_region(major, 1);
        return PTR_ERR(led_class);
    }
    led_device=device_create(led_class, NULL, major, NULL, LED_NAME);
    if(IS_ERR(led_device))
    {
        printk(KERN_ERR "Failed to create device\n");
        class_destroy(led_class);
        cdev_del(led_cdev);
        unregister_chrdev_region(major, 1);
        return PTR_ERR(led_device);
    }
    printk(KERN_INFO "LED device created successfully\n");

    
}

static void led_remove(struct platform_device *pdev)
{
    device_destroy(led_class, major);
    class_destroy(led_class);
    cdev_del(led_cdev);
    unregister_chrdev_region(major, 1);
    printk(KERN_INFO "LED device removed\n");
}
static const struct of_device_id led_of_match[] = {
    { .compatible = "mycompany,led", },
    {},
};
static struct platform_driver led_driver = {
    .probe = led_probe,
    .remove = led_remove,
    .driver = {
        .name = LED_NAME,
        .owner = THIS_MODULE,
        .of_match_table = led_of_match,
    },
    .id_table = led_id_table,
};
static int __init led_init(void)
{
    int ret;
    ret = platform_driver_register(&led_driver);
    if (ret) {
        printk(KERN_ERR "Failed to register LED driver: %d\n", ret);
        return ret;
    }
    printk(KERN_INFO "LED driver registered successfully\n");
    return 0;
}

static void __exit led_exit(void)
{
    platform_driver_unregister(&led_driver);
    printk(KERN_INFO "LED driver unregistered\n");
}

module_init(led_init);
module_exit(led_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");
MODULE_DESCRIPTION("A simple LED driver");