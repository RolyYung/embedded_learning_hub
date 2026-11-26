# STM32 启动流程深度解析：从复位到 main 的完整过程

## STM32 启动流程深度解析：从复位到 main 的完整过程

> 视频版：[STM32启动流程深度解析](https://www.bilibili.com/video/BV1hrHQ6QEGF/)

![复位与启动入口](assets/stm32-startup-01.png)

STM32 从上电到进入 `main()` 并不是一瞬间完成的。处理器要先找到启动入口，启动文件要准备好运行环境，SystemInit 要建立硬件基线，C 运行时还要
初始化 
 `.data` 和 `.bss`。理解这条链，启动失败就不再是黑盒。

### 1. 复位后的第一步

STM32 上电或复位后，处理器会从地址 0 读取初始主栈指针 MSP，从地址 4 读取复位处理函数入口。

![BOOT 引脚决定启动源](assets/stm32-startup-02.png)

在许多 STM32 中，地址 0 会映射到 
Flash
 基址。BOOT 引脚决定启动源是主 Flash、SRAM，还是包含内置 Bootloader 的系统存储器。

### 2. 向量表就是启动导航

向量表保存异常和中断 处理函数地址。它的第一项是初始栈指针，第二项是 Reset\_Handler，后续项包括 NMI、HardFault、MemManage、BusFault、UsageFault、SysTick 和外设中断。

![向量表与 VTOR](assets/stm32-startup-03.png)

VTOR 可以让固件 重定位向量表，这对 Bootloader 和多应用切换很重要。

### 3. startup.s：第一段系统代码

启动文件通常定义：

- 向量表；
- 默认中断处理函数；
- 堆和栈的初始大小；
- Reset\_Handler 和其他启动相关符号。

![startup.s 与堆栈配置](assets/stm32-startup-04.png)

`Reset_Handler` 通常是弱符号，可以被用户覆盖，但默认职责是准备运行环境。

### 4. Reset\_Handler：两条关键指令

Reset\_Handler 不直接运行应用逻辑，而是完成两个关键交接：

```
LDR R0, =SystemInit
BLX R0
LDR R0, =__main
BX  R0

```

![Reset_Handler 的交接链](assets/stm32-startup-05.png)

先建立硬件基线，再进入 C 运行时准备内存，最后才进入 `main()`。

### 5. SystemInit：建立已知基线

SystemInit 的目标是让芯片进入可预测的默认状态：

- 必要时使能 FPU；
- 复位 RCC 时钟配置；
- 禁用中断；
- 设置向量表偏移寄存器 VTOR；
- 为后续应用配置提供干净起点。

![SystemInit 的任务](assets/stm32-startup-06.png)

应用专用的时钟和外设配置，通常放在后面的 `SystemClock_Config()` 或 
HAL 
 初始化流程中。

### 6. 时钟树：8 MHz 如何变成 72 MHz

以 STM32F1系列常见配置为例，外部 8 MHz 晶振经过 PLL 倍频，可得到 72 MHz 系统时钟，再分配给 AHB、APB1 和 APB2 总线。

![时钟树配置](assets/stm32-startup-07.png)

实际分频关系和最大频率必须参考具体芯片参考手册。时钟配置错误会导致外设波特率、定时器和总线访问全部异常。

### 7. C 运行时：准备 . data 与 .bss

C 运行时入口会在 `main()` 之前完成：

1. 把 Flash 中的 `.data` 初值复制到 SRAM；
2. 把 `.bss` 清零；
3. 调用 C++ 全局构造函数；
4. 跳转到 `main()`。

![C 运行时初始化](assets/stm32-startup-08.png)

这解释了为什么全局变量在 `main()` 开始时已经拥有正确的初值。

### 8. 如何调试启动过程

调试启动问题时，不要靠猜。建议：

- 在 Reset\_Handler、SystemInit、运行时入口和 `main()` 设置断点；
- 单步检查 MSP、PC、VTOR 和外设寄存器；
- 查看内存映射和启动文件符号；
- 如果触发 HardFault，先读取故障状态寄存器。

### 9. 启动优化

![启动流程知识链](assets/stm32-startup-09.png)

常见优化方向包括：

- 简化 SystemInit；
- 延迟初始化非关键外设；
- 精度允许时使用内部时钟；
- 减少 `.data` 大小，把常量留在 Flash；
- 用 DWT CYCCNT 测量真实启动周期；
- 为目标系统保留安全余量。

### 10. Bootloader 与高级启动

Bootloader 在应用程序之前增加一层决策：

- 检查升级标志；
- 验证应用镜像；
- 加载应用程序 MSP；
- 跳转到应用 Reset\_Handler；
- 必要时重定位向量表。

安全启动还可以加入固件签名、RAM 自检、Flash 校验和 MPU 配置。

### 知识链总结

```
复位
  → 启动模式
  → 向量表
  → startup.s
  → Reset_Handler
  → SystemInit
  → C 运行时
  → main()

```

当启动问题出现时，沿着这条链逐段验证，比盲目改代码更可靠。
