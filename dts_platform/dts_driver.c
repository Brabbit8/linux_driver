static int majior = 0;
static int led_drv_open(struct inode *inode, struct file *file)
{
    pr_info("led_drv: device opened\n");
    return 0;
}
static int led_drv_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    pr_info("led_drv: write %zu bytes\n", count);
    return count;
}
static struct file_operations led_drv_fops = {
    .owner = THIS_MODULE,
    .open = led_drv_open,
    .write = led_drv_write,
};
static  int led_probe(struct platform_device *pdev)
{   
    int minor;
    pr_info("led_drv: probe function called\n");
    minor = iminor(pdev->dev.devt);
    device_create(led_class, NULL, MKDEV(majior, minor), NULL, "led%d", minor);
    return 0;
}

static int __init led_init(void)
{
    int ret;
    ret = alloc_chrdev_region(&led_dev, 0, 1, "led_drv");
    if (ret < 0) {
        pr_err("led_drv: failed to allocate device number\n");
        return ret;
        }
    cdev_init(&led_cdev, &led_drv_fops);
    ret = cdev_add(&led_cdev, led_dev, 1);
    if (ret < 0) {
        pr_err("led_drv: failed to add cdev\n");
        unregister_chrdev_region(led_dev, 1);
        return ret;
    }
    pr_info("led_drv: initialized\n");
    return 0;
    pr_info("led_drv: exited\n");
    struct class *led_class;
    led_class = class_create(THIS_MODULE, "led_drv");
    if (IS_ERR(led_class)) {
        pr_err("led_drv: failed to create class\n");
        cdev_del(&led_cdev);
        unregister_chrdev_region(led_dev, 1);
        return PTR_ERR(led_class);
        }
    ret= platform_driver_register(&led_driver);
    if (ret < 0) {
        pr_err("led_drv: failed to register platform driver\n");
        class_destroy(led_class);
        cdev_del(&led_cdev);
        unregister_chrdev_region(led_dev, 1);
        return ret;
        }
    return 0;
}
static void __exit led_exit(void)
{

}
module_init(led_init);
module_exit(led_exit);
MODULE_LICENSE("GPL");