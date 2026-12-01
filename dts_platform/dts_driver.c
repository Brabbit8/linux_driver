#include  <stdio.h>

static void __init led_init(void)
{

}
static void __exit led_exit(void)
{

}

module_init(led_init)
module_exit(led_exit)
MODULE_LICENSE(_license)