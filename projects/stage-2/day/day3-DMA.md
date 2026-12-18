# 什么是DMA
***
Direct Memory Access(直接内存访问)
DMA Controller(直接内存访问控制器)
在STM32F406这个芯片中, 有两个DMA控制器.
每个控制器有八个数据流(stream), 每个数据流有八条数据通道(channel)


## 字 半字 字节 位
***
`word` `half word` `byte` `bit`
这里接触到一个新的单位: 字(`word`)
`字`就是每个芯片的传输数据宽度, F406是32位处理器, 所以一字等于32bit 4byte
`半字` 就是`16bit` `4byte`

# 数据流(stream)和通道(channel)
***
每个DMA控制器有八个数据流, 每个数据流有八个通道.
理论上来说有128种数据传输模式, 但是数据流在传输时, 只能选择一个通道进行. 其他通道就不可用了.
所以最多同时有16个数据流在进行数据传输.
而数据流在传输时, 也会有优先级, 可以设置. 如果优先级相同就是看数据流编号, 越小的优先(steam0-7)

流: 负责数据的搬运
通道: 负责从哪里搬.

数据流和通道的关系: 我这个团队有八个搬运师傅, 每个师傅负责的区域不同, 各自领了一个城市的八个区域. 但是当天, 只能在一个区域搬运, 如果这个区域内一个师傅已经在别处搬了, 你看别的师傅有没有负责你这块儿的, 看能不能协调过来, 不然的话, 你就只能另找别的路子了, 直接找cpu帮忙, 虽然可能贵了点. 其他的搬运方式: cpu 中断 轮询.

## 仲裁器(Arbiter)
***
控制的是流的优先级. 因为传输数据时用的通道是可能是同一个, 就需要设置流的优先级, 在冲突时, 优先让谁的数据先过.

# DMA数据传输的三个操作
***
1. 从源地址读取数据(DMA_SxPAR/M0AR) 2. 把数据发送到目标地址  3. 计数器减1(DMA_SxDNTR)

# FIFO
***
数据流传输时的缓冲,在DMA控制内部, 有专门的区域. 空间是4字(word)

## 为什么需要FIFO
***
UART不断在发送/访问数据,cpu此时如果在访问SRAM, 就会出现排队, 如果此时不去操作, 就会造成数据丢失. 所有在DMA内部开一个FIFO缓冲, 读取和写入端之间有个缓冲.

## 直接搬运 & FIFO 与 计数器NDTR的关系
***
直接搬运要求 PSIZE 和 MSIZE的数据宽度一致
FIFO则不要求一致, 但计数器是跟随PSIZE(外设宽度)决定的, 后续经过FIFO,然后打包发给存储器.
FIFO负责适配两端的宽度差异.

# 双缓存模式
***
使用场景: 数据不断在更新的情况, cpu为确保读取的数据准确, 就可以切换缓存区, 确保读取的数据没有被覆盖的风险.

```mermaid
flowchart LR
    subgraph S1["阶段一：CT = 0"]
        direction TB
        A1[ADC 持续采样] --> D1[DMA]
        D1 -->|写入新数据| B0["Buffer 0"]
        B1["Buffer 1"] -->|读取旧数据| C1[CPU]
    end

    subgraph S2["阶段二：CT = 1"]
        direction TB
        A2[ADC 持续采样] --> D2[DMA]
        D2 -->|写入新数据| B3["Buffer 1"]
        B2["Buffer 0"] -->|读取旧数据| C2[CPU]
    end

    S1 -->|传输完成，自动切换| S2
    S2 -->|传输完成，自动切换| S1

    classDef dma fill:#dbeafe,stroke:#3978c5,color:#1e40af
    classDef cpu fill:#dcfce7,stroke:#169b79,color:#166534

    class D1,D2,B0,B3 dma
    class C1,C2,B1,B2 cpu
```

与FIFO的区别: FIFO是DMA内部, 双缓存则是在SRAM开辟的两个空间, 用于切换读取.
```mermaid

flowchart LR
    ADC[ADC]

    subgraph DMA["DMA 内部"]
        FIFO["FIFO<br/>16 Bytes"]
    end

    subgraph SRAM["SRAM"]
        direction TB
        B0["buffer0<br/>200 Bytes"]
        B1["buffer1<br/>200 Bytes"]
    end

    ADC --> FIFO
    FIFO --> B0
    FIFO -.-> B1

    style ADC fill:#000000,stroke:#94a3b8,color:#ffffff
    style DMA fill:#000000,stroke:#3978c5,color:#ffffff
    style FIFO fill:#152030,stroke:#3978c5,color:#ffffff
    style SRAM fill:#000000,stroke:#169b79,color:#ffffff
    style B0 fill:#102923,stroke:#169b79,color:#ffffff
    style B1 fill:#102923,stroke:#169b79,color:#ffffff

    linkStyle 0,1 stroke:#3978c5,stroke-width:2px
    linkStyle 2 stroke:#94a3b8,stroke-width:2px
```

# 流控制器
***
核心功能: 控制谁来结束本轮传输.
普通模式: (natural) NDTR计数器为0时, 有DMA自动结束
外设模式: SDIO, 通过专门的硬件信号, 来通知哪一次是最后一次数据传输.
此时NDTR设置为0xFFFF. cpu通过`0xFFFF-NDTR`就能知道传输了多少数据.


# 实际编程
***
1. CubeMX,找到Connectivity,设置USART1, 找到DMAsetting,新增一个USART, 生成代码
2. 编程: 先完成DMA初始化 再经过UART初始化, main中执行HAL_UART_TRANSMIT_DMA 开启DMA. HAL_OK表示开启成功
3. USART给DMA发送可以传输数据的请求, DMA从内存开始搬运数据, 搬运完后发出中断通知cpu
4. USART接收完数据后, 就开始发送数据, 发送完后触发中断, 完成LED灯翻转.

AI推荐理解: 
1. **CubeMX 配置：**在 Connectivity 中启用 USART1 异步模式，设置 115200、8N1；在 DMA Settings 中添加 **USART1_TX**，使用 DMA1 Channel4、Normal 模式，内存地址递增、外设地址固定、按字节搬运。启用 DMA 通道和 USART1 中断，生成代码。
    
2. **程序启动：**先执行 `MX_DMA_Init()`，再执行 `MX_USART1_UART_Init()`。主循环调用 `HAL_UART_Transmit_DMA()`，指定发送数组和长度，启动 DMA 发送。返回 `HAL_OK` 只表示**启动成功**，不表示发送已经完成。
    
3. **请求与搬运：**USART1 数据寄存器可以接收下一个字节时，向 DMA 发出请求。DMA 从内存搬一个字节到 USART1，USART1 将数据通过 PA9 发送出去。这个过程不断重复；DMA 搬完指定数量后触发 DMA 中断，CPU 执行 HAL 中断处理，开启 USART 的发送完成中断。**此时最后一个字节可能还没有发完。**
    
4. **发送结束与回调：**USART1 将最后一帧的停止位发送完后，触发 USART 中断。CPU 执行 HAL 串口中断处理，HAL 调用你写的 `HAL_UART_TxCpltCallback()`，在其中将 `txReady` 置为 1，并翻转 LED，允许主循环安排下一次发送。

代码理解: 
HAL_UARTEx_ReceiveToIdle_DMA 替换了 HAL_UART_Receive_DMA函数, 虽然参数不一样但是每次接收到数据后的表现不一样, 原来的就是接收到size量后才会触发中断函数, 而新函数可以在空闲时, 而又得到数据后, 就可以触发中断函数 同时给出当前数据的size.
我的疑惑点: `__HAL_DMA_DISABLE_IT(huart1.hdmarx, DMA_IT_HT);`
这个代码为什么需要. 一般`__`这个开头的函数 我都会认为是内部函数, 不开放给外部用的