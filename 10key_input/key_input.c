/*
@file:input.c
@brief: input 子系统
@author:lai
@date:2026年12月13日14点05分
@version:1.0
@note:
关于input子系统的api
1. input_dev 表示输入设备
2. input_handler 表示输入设备的处理程序
3. input_handle 表示输入设备和输入处理程序的匹配
4. input_event 表示输入事件
5. input_register_device 注册输入设备
6. input_unregister_device 注销输入设备
7. input_register_handler 注册输入处理程序
8. input_unregister_handler 注销输入处理程序
9. input_report_key() 报告按键事件
10. input_report_rel 报告相对事件
11. input_report_abs 报告绝对事件
12. input_sync 同步事件
*/
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/input.h>
#include <linux/slab.h>
#include <linux/interrupt.h>
#include <linux/workqueue.h>
#include <linux/of.h>
#include <linux/delay.h>
#include <linux/spinlock.h>

#include "key_hw.h"
//宏定义
#define DRIVER_NAME "imxaes-input-key"
#define DEBOUNCE_MS 20
/*设备结构体*/
struct input_key_dev {
    struct gpio_desc *gpio;
    struct input_dev *input_dev;
    struct delayed_work debounce_work;
    spinlock_t lock;
    int last_state;
};
/*函数声明 */
static  irqreturn_t key_gpio_irq_handler(int irq, void *dev_id);//中断处理函数
static void key_debounce_work_func(struct work_struct *work);//消抖工作函数
static int input_key_probe(struct platform_device *pdev);//probe函数
static void input_key_remove(struct platform_device *pdev);//remove函数
static int key_open(struct inode *inode, struct file *file);//open函数
static int key_release(struct inode *inode, struct file *file);//release函数
static ssize_t key_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);//read函数
static void debounce_work_handler(struct work_struct *work);//工作队列函数
static irqreturn_t input_key_irq_handler(int irq, void *dev_id);//中断处理函数
static const struct file_operations key_fops = {
    .owner = THIS_MODULE,
    .open = key_open,
    .release = key_release,
    .read = key_read,
};
static const struct of_device_id input_key_of_match[] = {
    { .compatible = DRIVER_NAME },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, input_key_of_match);
static struct platform_driver input_key_platform_driver = {
    .probe = input_key_probe,
    .remove = input_key_remove,
    .driver = {
        .name = DRIVER_NAME,
        .of_match_table = input_key_of_match,
    },
};
static void debounce_work_handler(struct work_struct *work)
{
    struct delayed_work *dwork = to_delayed_work(work);
    struct input_key_dev *dev = container_of(dwork,
                                             struct input_key_dev,
                                             debounce_work);
    int current_state;
    unsigned long flags;

    /* 读取 GPIO 逻辑状态 */
    current_state = key_hw_get_raw_state(dev->gpio);

    spin_lock_irqsave(&dev->lock, flags);//上锁

    /* 只有状态变化才报告事件 */
    if (current_state != dev->last_state) {
        dev->last_state = current_state;

        input_report_key(dev->input_dev, KEY_ENTER, current_state);//报告按键事件
        input_sync(dev->input_dev);//同步sync

        pr_debug("input_key_work: key %s\n",
                 current_state ? "pressed" : "released");
    }

    spin_unlock_irqrestore(&dev->lock, flags);//解锁
}
static irqreturn_t input_key_irq_handler(int irq, void *dev_id)
{
    struct input_key_dev *dev = dev_id;

    //用系统工作队列去调度工作队列
    mod_delayed_work(system_wq, &dev->debounce_work, msecs_to_jiffies(DEBOUNCE_MS));

    return IRQ_HANDLED;
}
static int input_key_probe(struct platform_device *pdev)
{
    struct input_key_dev *dev;//初始化设备
    int ret;

    pr_info("input_key_probe: probing device\n");

    //给指针分配内存
    dev = kzalloc(sizeof(*dev), GFP_KERNEL);
    if (!dev) 
    {
        pr_err("input_key_probe: failed to allocate memory\n");
        return -ENOMEM;
    }
// 1. 获取 GPIO
       ret = key_hw_init(&pdev->dev, &dev->gpio);
    if (ret) 
    {
        pr_err("input_key_probe: key_hw_init failed\n");
        goto err_free_dev;
    }

    dev->last_state = key_hw_get_raw_state(dev->gpio);
    // 2. 获取 IRQ
   ret = key_hw_request_irq(&pdev->dev, dev->gpio, input_key_irq_handler,
                             IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING,
                             "imxaes-input-key", dev);
    if (ret < 0) {
        pr_err("input_key_probe: key_hw_request_irq failed\n");
        goto err_free_input_dev;
    }
    //注册中断
    ret=devm_request_irq(&pdev->dev, dev->gpio, input_key_irq_handler,
                             IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING,
                             "imxaes-input-key", dev);
    if(ret)
    {
        dev_err(&pdev->dev,"Failed to request IRQ: %d\n",ret);
        return ret;
    }
    //注册抖动延迟工作队列
    INIT_DELAYED_WORK(&dev->debounce_work, debounce_work_handler);
    //初始化自旋锁
    spin_lock_init(&dev->lock);
    
    /* 分配 input_dev */
    dev->input_dev = input_allocate_device();
    if (!dev->input_dev) 
    {
    return -ENOMEM;
    }
    /* 配置设备基本信息 */
    dev->input_dev->name = "imxaes-key";
    dev->input_dev->phys = "imxaes-key/input0";
    dev->input_dev->id.bustype = BUS_HOST;
    dev->input_dev->id.vendor = 0x0001;
    dev->input_dev->id.product = 0x0001;
    dev->input_dev->id.version = 0x0100;
    /* 设置支持按键事件 */
    set_bit(EV_KEY, dev->input_dev->evbit);

    /* 设置支持 Enter 键 */
    set_bit(KEY_ENTER, dev->input_dev->keybit);
    ret = input_register_device(dev->input_dev);
    if (ret) 
    {
    pr_err("Failed to register input device: %d\n", ret);
    goto err_free_input_dev;
    }
    platform_set_drvdata(pdev, dev);
    pr_info("input_key_probe: device registered (IRQ %d)\n", ret);
    pr_info("input_key_probe: input device: %s\n", dev->input_dev->name);

    return 0;

err_free_input_dev:
    input_free_device(dev->input_dev);
err_hw_deinit:
    key_hw_deinit(dev->gpio);
err_free_dev:
    kfree(dev);
    return ret;
}
static void input_key_remove(struct platform_device *pdev)
{
    struct input_key_dev *dev = platform_get_drvdata(pdev);

    pr_info("input_key_remove: removing device\n");

    if (dev) {
        /* Cancel delayed work */
        cancel_delayed_work_sync(&dev->debounce_work);

        /* Unregister input device */
        input_unregister_device(dev->input_dev);

        /* Release GPIO hardware */
        key_hw_deinit(dev->gpio);

        /* Free device structure */
        kfree(dev);
    }

    pr_info("input_key_remove: device removed\n");
}
static int __init dev_init(void)
{
    return platform_driver_register(&input_key_platform_driver);
}
static void __exit dev_exit(void)
{
    platform_driver_unregister(&input_key_platform_driver);
}
module_init(dev_init);
module_exit(dev_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");