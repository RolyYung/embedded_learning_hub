# STM32_Peripheral_Lab — STM32 外设应用与板级调试

## 历史里程碑：阶段 4 基础功能通过

- STM32F103RET6，STM32CubeIDE / HAL，HSI 8 MHz。
- USART1：PA9/TX、PA10/RX，115200、8N1、无流控。
- TX DMA：DMA1 Channel4，Normal，内存自增，外设地址固定，Byte。
- 主循环每秒启动发送 `Hello DMA!\r\n`，全局缓冲区在发送期间保持有效且不修改。
- `txReady` 在启动前清零，发送完成回调置位；回调同时翻转 PC6 LED。
- DMA 与 USART 中断共同完成 HAL 的发送结束流程。

## 硬件连接

- 板载 CH340E 使用 U12 Type-C；U1 仅用于电源输入。
- U10：5↔7（CH340 TX → PA10），6↔8（PA9 → CH340 RX）。按实际引脚编号接线。
- PC6 LED 高电平亮。
- RealTerm 选择设备管理器实际 CH340 COM 编号，打开端口，设置并应用 115200、8N1、无流控。

## 验证记录（2026-12-09）

- 用户上板确认 LED 每秒翻转，RealTerm 连续正确显示 Hello DMA!。
- 无数据时检查端口是否打开；本轮乱码由 RealTerm 57600 与 MCU 115200 不匹配引起，应用正确波特率后恢复。
- CR/LF 是回车换行的可视化显示，不是乱码。
- 前序已完成 LED 断电重启验证、普通发送、固定 6 字节阻塞接收回显的 5 组测试。
- 尚未完成 100 次精确计数验收及独立主循环任务并发验证；当前 LED 在发送完成回调中翻转。

以上为阶段 4 历史记录。当前已完成 DMA 定长、不定长回显及配置与应用代码独立复现，详见 AGENTS.md。

## 工程更名（2026-12-10）

工程名称为 STM32_Peripheral_Lab，CubeMX 配置源为 STM32_Peripheral_Lab.ioc。后续学习包括 TIM/PWM 呼吸灯、ADC 光照采集、UART/Modbus、时钟树及示波器测量。改名后的构建和硬件验证尚未完成。

