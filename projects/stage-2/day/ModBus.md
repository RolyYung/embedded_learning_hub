一个通信规范
ModBus RTU： 一个数据帧格式

# RTU帧
***
一个RTU帧分为 Address Function Data CRC
地址 功能 数据 校验 四个部分

```mermaid
flowchart LR
    subgraph RTU帧["RTU 帧结构"]
        direction LR
        A["Address<br/>地址"] --> F["Function<br/>功能"]
        F --> D["Data<br/>数据"]
        D --> C["CRC<br/>校验"]
    end

```

# 指令边界
***
都是建议性的, 小于19200波特率时, 就是3.5个字符时间作为两个RTU帧的边界, 数据与数据之间不超过1.5个字符时间.
高波特率时, 就是规定字符与字符之间不能超过750us, 帧与帧之间不超过1.75ms

数据之间如果超过1.5个字符时间会被认定为不完整 无效数据.会被弃掉.

# 功能码
***
四种数据类型:
线圈 1bit 可读可写
离散输入 1bit 仅读
保持寄存器 16bit 可读可写
输入寄存器 16bit 仅读


