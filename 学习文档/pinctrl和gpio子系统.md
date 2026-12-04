i2c的引脚直接接到iomux上,后面再接哪个引脚由iomux决定
得先配置iomux
i2c一般有两个状态  default sleep    
default 引脚配置为i2c  sleep配置为gpio
![alt text](image.png)