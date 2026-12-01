/*
    * @description: led开关函数
    * @param {unsigned char} ledstat 0点亮LED，1熄灭LED
    * @return {*}
*/
void led_switch(unsigned char ledstat)
{
    if (ledstat == 0) { //如果是0，点亮LED
        writel(readl(GPIO1_DR) & ~(1 << 3), GPIO1_DR);
    } else if (ledstat == 1) { //如果是1，熄灭LED
        writel(readl(GPIO1_DR) | (1 << 3), GPIO1_DR);
    }
}
