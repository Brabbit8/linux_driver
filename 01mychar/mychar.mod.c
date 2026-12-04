#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x92997ed8, "_printk" },
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
	{ 0x6205148f, "cdev_init" },
	{ 0xfdf558b8, "cdev_add" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0x03e872d5, "cdev_del" },
	{ 0xdcc6cf50, "module_layout" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "C2F2CBA19F91F2B93F1BE18");
