# ESE5190 咖啡机 LCD 界面测试（160×128）

## 文件

- `coffee_ui.h`：四种状态的枚举和数据结构、两个接口函数声明。
- `coffee_ui.c`：界面布局、数值格式化、局部刷新逻辑。
- `newmain.c`：**隔离测试用 main**，自动循环演示各种状态，不读取实际传感器或旋转编码器。
- `ST7735.*` / `LCD_GFX.*` / `ASCII_LUT.h`：从你上传的版本原样复制，方便创建测试工程。
- `preview_four_states.png`：按实际 ASCII 字库绘制的屏幕模拟预览。

## MPLAB X 测试方法

1. 新建一个针对 ATmega328PB 的 C 工程，时钟 16MHz。
2. 将这个目录中的 `.c` 和 `.h` 都添加到工程中；确保工程**只包含一个** `main()`，暂时移除你原有的正式 `main.c`。
3. 按你原来的 Lab 4 接线连接 ST7735 LCD。所提供驱动使用 PB0/PB1/PB2/PB3/PB5，以及 PD6 背光。
4. 编译并烧录，显示器自动循环四种状态，比较是否与预览一致。
5. 如果你想自己对接系统状态，保留 `coffee_ui.h/.c` 接口思路，依据课程规定自行编写、检查最终项目固件。

## 四种状态

| stage | 底部文案 | 进度条 |
| --- | --- | --- |
| `COFFEE_WAIT_CUP` | `Place the Cup` | 0% |
| `COFFEE_CONFIGURE` | `Brew` | 0% |
| `COFFEE_BREWING` | `Brewing` | 实际已加入 / 目标液体总重量，限制在 0–100% |
| `COFFEE_READY` | `Take your cup` | 100% |

注意底部框是**显示状态或操作提示**，不是触摸按键；旋转编码器 `SW` 的检测和状态切换须由你自己的主控代码实现。

## 数据结构

```c
typedef struct {
    CoffeeStage stage;
    uint16_t water_g;
    uint16_t coffee_g;
    uint16_t milk_g;
    int16_t milk_temp_c;
    uint16_t dispensed_g;
    uint16_t target_g;
} CoffeeUIData;
```

温度字段直接存储整数摄氏度，例如 `25` 表示 `25C`；main 中将整数摄氏温度赋给 `milk_temp_c`，无需乘以 10，也不显示小数；使用整数是为了避免 AVR 浮点格式化开销。`total` 不需要独立字段，LCD 模块会计算三种配料之和（用 32 位整数防溢出）。

## 演示步骤

- 等待放杯：0g，显示 `Place the Cup`；温度 25C -> 26C。
- 配方设置：从 0g 依次更新水 120g、咖啡 18g、牛奶 70g，总计 208g；显示 `Brew`。
- 调配过程：当前重量从 0g 变化到 225g，目标 208g（包含 0%、部分进度、100% 和超过 100% 的情况）；显示 `Brewing`，温度同步变化。
- 异常输入：目标重量暂时变成 0g，进度条安全显示 0%，不会除以 0。
- 结束：显示 `Take your cup`，进度条为 100%，之后循环。

## 限制

本环境没有 AVR GCC 和实际 LCD 硬件，代码通过了桌面模拟接口的 C 语法编译和绘图验证；尚未经过 MPLAB X / ATmega328PB 实机编译或烧录。课程 Final Project Manual 第 5 页要求最终项目固件由学生自主编写，这些文件只适用于个人研究、显示测试和理解接口，不能代替你提交的独立实现。

## 修复 XC8 编译错误

- `coffee_ui.c` 不再使用 `utoa()` / `ultoa()`，而是通过 `ui_u32_to_decimal()` 自己进行整数转十进制字符串转换，兼容 C 编译器。
- 如果你目前的 `newmain.c` 跟 `coffee_ui.c` 一样从第 26 行开始定义 `s_old` 等静态变量，说明误复制了 LCD 实现文件。请把 `newmain.c` **完整替换**为本包的 `newmain.c`；显示代码只保留在 `coffee_ui.c`。
- 确保工程中只有一个 `main()`，且 `coffee_ui.c` 只添加一次。随后执行 **Clean and Build**。
