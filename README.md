# SmartSensorMonitor

Dự án nhúng C (Embedded C) giám sát cảm biến và ghi log dữ liệu theo thời gian thực dành cho vi điều khiển **STM32F103C8T6 (Blue Pill)**, phát triển trên nền **STM32CubeMX**, **Keil MDK-ARM** và **Arm Compiler 6**.

Dự án được thiết kế theo tiêu chuẩn code sạch, modular, phi chặn (non-blocking), an toàn bộ nhớ (zero dynamic allocation - không `malloc`/`free`), thích hợp làm tài liệu học tập Embedded C thực chiến và đưa vào Portfolio / CV kỹ sư phần mềm nhúng.

---

## 1. Tổng quan dự án (Project Overview)

`SmartSensorMonitor` thực hiện 2 nhiệm vụ cốt lõi song song trong vòng lặp chính (`super-loop` phi chặn):
1. **Periodic Task (Chu kỳ 1000 ms)**: Tự động lấy mẫu dữ liệu nhiệt độ và độ ẩm từ module cảm biến, gán mốc thời gian (`timestamp` ms), lưu vào bộ đệm tĩnh của Logger (tối đa 32 bản ghi), và đảo trạng thái LED Heartbeat tại chân **PC13**.
2. **Fast Task (Phản hồi tức thì)**: Quét nhận ký tự và phân tích cú pháp câu lệnh từ giao diện dòng lệnh (**CLI**) qua cổng nối tiếp **USART1** (115200 baud), cho phép người dùng xem dữ liệu trực tiếp, kiểm tra trạng thái và xuất log từ máy tính.

---

## 2. Phần cứng & Sơ đồ đấu nối (Hardware & Wiring)

### Thiết bị yêu cầu
- Board vi điều khiển **STM32F103C8T6 (Blue Pill)** (ARM Cortex-M3, 72 MHz, 64 KB Flash, 20 KB SRAM).
- Mạch nạp **ST-Link V2** (hỗ trợ giao tiếp SWD).
- Mạch chuyển đổi **USB to UART / TTL** (CP2102, CH340, FT232R,...).
- Máy tính cài đặt **Keil MDK-ARM v5** và phần mềm Terminal (PuTTY, Tera Term, Serial Monitor,...).

### Bảng kết nối chân (Wiring Table)

| STM32F103 Pin | Chức năng trên STM32 | Kết nối với thiết bị ngoài | Chú thích |
|:---:|:---:|:---:|:---|
| **PA13** | SWDIO | ST-Link **SWDIO** | Nạp & Debug firmware |
| **PA14** | SWCLK | ST-Link **SWCLK** | Xung clock SWD |
| **GND** | Ground | ST-Link **GND** & USB-UART **GND** | Nối chung đất toàn hệ thống |
| **3.3V** | VDD 3.3V | ST-Link **3.3V** (hoặc nguồn cấp) | Cấp nguồn 3.3V cho board |
| **PA9** | USART1_TX | USB-UART **RX** | Truyền dữ liệu lên máy tính |
| **PA10** | USART1_RX | USB-UART **TX** | Nhận lệnh điều khiển từ máy tính |
| **PC13** | GPIO_Output | Onboard LED | LED Heartbeat (Sáng khi LOW) |
| **PB6** | I2C1_SCL | I2C SCL (Cảm biến ngoài) | Dự phòng mở rộng cảm biến I2C |
| **PB7** | I2C1_SDA | I2C SDA (Cảm biến ngoài) | Dự phòng mở rộng cảm biến I2C |

> [!NOTE]
> Cổng USART1 được cấu hình mặc định: **Baudrate 115200**, 8 data bits, no parity, 1 stop bit (8N1).

---

## 3. Kiến trúc phần mềm (Software Architecture)

Hệ thống được tổ chức thành các tầng rõ ràng, độc lập:

```
+-------------------------------------------------------------+
|                      Hardware Layer                         |
|   STM32F103C8T6 (Cortex-M3), GPIO (PC13), USART1, I2C1      |
+-------------------------------------------------------------+
                              |
+-------------------------------------------------------------+
|               STM32 HAL & CMSIS Drivers                     |
|   stm32f1xx_hal, stm32f1xx_hal_gpio, stm32f1xx_hal_uart...  |
+-------------------------------------------------------------+
                              |
+-------------------------------------------------------------+
|                     Core Initialization                     |
|   main.c (Reset, Clock 8MHz HSI, MX_GPIO_Init, MX_USART1...) |
+-------------------------------------------------------------+
                              |
+-------------------------------------------------------------+
|                      Application Layer                      |
|                                                             |
|   app_main: Điều phối vòng lặp (Fast Task + Periodic Task)  |
|      +--- sensor: Đọc/mô phỏng dữ liệu Temp/Humi            |
|      +--- logger: Bộ đệm tĩnh lưu trữ 32 bản ghi            |
|      +--- uart  : Giao tiếp USART1 (Non-blocking RX)        |
|      +--- cli   : Phân tích & thực thi câu lệnh Terminal    |
+-------------------------------------------------------------+
```

### Nguyên tắc thiết kế:
1. **Zero Dynamic Memory Allocation**: Tuyệt đối không dùng `malloc`, `calloc`, `free`. Toàn bộ bộ nhớ được cấp phát tĩnh (`static`) tại thời điểm biên dịch, ngăn ngừa phân mảnh RAM (Heap Fragmentation) và rò rỉ bộ nhớ (Memory Leak).
2. **Non-blocking Super-Loop**: Vòng lặp `while(1)` trong `main()` không bị chặn bởi bất kỳ hàm delay nào.
3. **Wrap-Safe Timing**: Định thời gian chu kỳ dựa trên biểu thức trừ tràn số 32-bit: `(uint32_t)(now - s_last_tick) >= interval`. Hoạt động liên tục chính xác ngay cả khi `SysTick` tràn sau ~49.7 ngày.
4. **Data Isolation**: Dữ liệu cảm biến được đóng gói trong struct `SensorData_t`, truyền nhận qua con trỏ (`pointer`), hàm `Sensor_Read` không tự ý lấy thời gian mà do `app_main` quản lý mốc `timestamp`.

---

## 4. Giao diện dòng lệnh CLI (Command Line Interface)

Khi kết nối máy tính vào cổng COM của USB-UART ở tốc độ **115200 baud**, hệ thống hiển thị banner khởi động và dấu nhắc lệnh `> `.

### Danh sách lệnh hỗ trợ:

| Lệnh (Command) | Mô tả chức năng |
|:---|:---|
| `help` | Hiển thị danh sách tất cả các lệnh khả dụng |
| `status` | Hiển thị thời gian chạy của hệ thống (Uptime ms), số bản ghi log, trạng thái LED |
| `sensor read` | Đọc ngay lập tức giá trị nhiệt độ, độ ẩm và timestamp hiện tại |
| `log count` | Hiển thị tổng số bản ghi hiện có trong bộ nhớ log (0..32) |
| `log dump` | Xuất toàn bộ danh sách các bản ghi log ra màn hình terminal |
| `log clear` | Xóa sạch bộ đệm log về 0 bản ghi |

### Ví dụ thao tác thực tế:

```
========================================
  Smart Sensor Monitor (STM32F103)
  Type 'help' for available commands
========================================
> help
Commands:
help
status
sensor read
log count
log dump
log clear

> status
System Uptime: 5430 ms
Log Records: 5 / 32
Heartbeat LED: PC13 Active (1000 ms)

> sensor read
Temperature: 26.5 C
Humidity: 62.5 %
Timestamp: 6120 ms

> log count
Records: 6

> log dump
[0] t=1000 temp=25.2 hum=60.5
[1] t=2000 temp=25.5 hum=61.0
[2] t=3000 temp=25.7 hum=61.5
[3] t=4000 temp=26.0 hum=62.0
[4] t=5000 temp=26.2 hum=62.5
[5] t=6000 temp=26.5 hum=62.5

> log clear
Log cleared.

> log count
Records: 0
```

---

## 5. Hướng dẫn Build và Flash bằng Keil MDK-ARM

### Yêu cầu môi trường
- **Keil MDK-ARM v5** (MDK-Lite hoặc MDK-Community/Professional).
- **Arm Compiler 6 (armclang)** (mặc định trong MDK-ARM v5 hiện đại).
- **STM32F1xx Device Family Pack (DFP)** v2.4.1 hoặc mới hơn.

### Các bước Build:
1. Điều hướng vào thư mục `MDK-ARM/` và mở file `SmartSensorMonitor.uvprojx` bằng phần mềm Keil uVision.
2. Tại thanh công cụ của Keil, nhấn nút **Build** (hoặc nhấn phím tắt **F7**).
3. Quan sát cửa sổ **Build Output**:
   ```
   Build target 'SmartSensorMonitor'
   compiling app_main.c...
   compiling sensor.c...
   compiling logger.c...
   compiling uart.c...
   compiling cli.c...
   linking...
   Program Size: Code=... RO-data=... RW-data=... ZI-data=...
   "SmartSensorMonitor\SmartSensorMonitor.axf" - 0 Error(s), 0 Warning(s).
   ```
   > [!IMPORTANT]
   > Kết quả biên dịch chính thức phải đạt: **0 Error(s), 0 Warning(s)**.

### Các bước Nạp (Flash Firmware):
1. Kết nối mạch ST-Link V2 vào máy tính và nối các chân SWD (SWDIO, SWCLK, GND, 3.3V) vào Blue Pill.
2. Trong menu Keil: Chọn **Project -> Options for Target (Alt+F7) -> Debug**, chọn **ST-Link Debugger** ở góc trên bên phải.
3. Nhấn **Settings**, kiểm tra tab **Debug** xem đã nhận IDCODE của vi điều khiển STM32F103 chưa.
4. Nhấn nút **Download** trên thanh công cụ Keil (hoặc phím tắt **F8**).
5. Sau khi nạp xong, bấm nút **Reset (NRST)** trên board Blue Pill để chương trình bắt đầu chạy. LED PC13 sẽ bắt đầu nhấp nháy mỗi giây.

---

## 6. Giới hạn phiên bản V1 & Hướng nâng cấp (Limitations & Roadmap)

### Giới hạn bản V1:
- **Blocking UART TX**: Việc truyền chuỗi qua UART hiện tại sử dụng hàm HAL chặn (`HAL_UART_Transmit`). Khi người dùng thực thi lệnh `log dump` với đầy 32 bản ghi (~1 KB ký tự), CPU sẽ dừng phục vụ các tác vụ khác trong khoảng ~85 ms ở tốc độ 115200 baud.
- **Capped Log Buffer**: Logger dừng ghi khi đủ 32 bản ghi thay vì tự động xoay vòng ghi đè (Ring Buffer / Circular Buffer).
- **Mock Sensor**: Cảm biến hiện sinh dữ liệu dao động giả lập để người học có thể chạy ngay mà chưa cần cảm biến ngoài.

### Kế hoạch nâng cấp (Roadmap V2):
1. **Tích hợp cảm biến I2C thực tế**: Kết nối cảm biến độ ẩm & nhiệt độ thực như **SHT30 / SHT31**, **AHT20**, hoặc **BME280** qua bus I2C1 (PB6/PB7).
2. **UART TX qua DMA hoặc Ring Buffer ngắt**: Truyền dữ liệu UART không đồng bộ (asynchronous non-blocking TX) để lệnh `log dump` không làm trễ chu kỳ lấy mẫu cảm biến.
3. **Circular Logger**: Nâng cấp Logger thành hàng đợi xoay vòng (Ring Buffer FIFO), cho phép tự động ghi đè bản ghi cũ nhất khi bộ đệm đầy.
4. **Lưu trữ Flash / EEPROM ngoài**: Lưu bản ghi vào bộ nhớ không bay hơi (SPI Flash W25Qxx hoặc EEPROM AT24Cxx).
