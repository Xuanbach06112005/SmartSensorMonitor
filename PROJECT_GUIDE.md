# PROJECT_GUIDE: Hướng Dẫn Toàn Diện Dự Án SmartSensorMonitor

Chào mừng bạn đến với tài liệu hướng dẫn kỹ thuật chi tiết của dự án **SmartSensorMonitor**. 

Tài liệu này được biên soạn như một giáo trình sư phạm Embedded C thực chiến, giúp bạn không chỉ làm chủ mã nguồn của dự án này mà còn nắm vững tư duy lập trình hệ thống nhúng chuyên nghiệp (phân tầng kiến trúc, an toàn bộ nhớ, non-blocking timing, quản lý con trỏ và thanh ghi vi điều khiển).

---

## MỤC LỤC

- [PHẦN A - KIẾN TRÚC HỆ THỐNG (PROJECT ARCHITECTURE)](#phần-a---kiến-trúc-hệ-thống-project-architecture)
- [PHẦN B - QUÁ TRÌNH KHỞI ĐỘNG VI ĐIỀU KHIỂN (PROGRAM STARTUP)](#phần-b---quá-trình-khởi-động-vi-điều-khiển-program-startup)
- [PHẦN C - LUỒNG DỮ LIỆU & BẢN CHẤT CON TRỎ (DATA FLOW & POINTER ANATOMY)](#phần-c---luồng-dữ-liệu--bản-chất-con-trỏ-data-flow--pointer-anatomy)
- [PHẦN D - QUẢN LÝ BỘ NHỚ: STATIC / GLOBAL / EXTERN](#phần-d---quản-lý-bộ-nhớ-static--global--extern)
- [PHẦN E - ĐỊNH THỜI PHI CHẶN & TOÁN HỌC WRAP-SAFE TIMING](#phần-e---định-thời-phi-chặn--toán-học-wrap-safe-timing)
- [PHẦN F - CHI TIẾT MODULE LOGGER & CƠ CHẾ BẢO VỆ BỘ ĐỆM CAPPED BUFFER](#phần-f---chi-tiết-module-logger--cơ-chế-bảo-vệ-bộ-đệm-capped-buffer)
- [PHẦN G - HÀNH TRÌNH TỪNG BYTE KÝ TỰ CỦA GIAO DIỆN DÒNG LỆNH (CLI DEEP DIVE)](#phần-g---hành-trình-từng-byte-ký-tự-của-giao-diện-dòng-lệnh-cli-deep-dive)
- [PHẦN H - GIẢI MÃ TOÀN BỘ CÁC HÀM TRONG DỰ ÁN (FUNCTION WALKTHROUGH)](#phần-h---giải-mã-toàn-bộ-các-hàm-trong-dự-án-function-walkthrough)
- [PHẦN I - CÂY GỌI HÀM TOÀN CỤC (CALL GRAPH)](#phần-i---cây-gọi-hàm-toàn-cục-call-graph)
- [PHẦN J - CÁC KHÁI NIỆM C CỐT LÕI QUA VÍ DỤ THỰC TẾ TRONG DỰ ÁN](#phần-j---các-khái-niệm-c-cốt-lõi-qua-ví-dụ-thực-tế-trong-dự-án)
- [PHẦN K - LỘ TRÌNH ĐỌC CODE HIỆU QUẢ CHO NGƯỜI HỌC](#phần-k---lộ-trình-đọc-code-hiệu-quả-cho-người-học)
- [PHẦN L - 30 CÂU HỎI KIỂM TRA ĐỘ THẤU HIỂU DỰ ÁN (CHECK QUESTIONS)](#phần-l---30-câu-hỏi-kiểm-tra-độ-thấu-hiểu-dự-án-check-questions)

---

## PHẦN A - KIẾN TRÚC HỆ THỐNG (PROJECT ARCHITECTURE)

### 1. Sơ đồ kiến trúc phân tầng

```
+-------------------------------------------------------------+
|                           main.c                            |
|  (Khởi tạo HAL, System Clock, Peripheral Drivers, Superloop)|
+-------------------------------------------------------------+
                              |
                              v
+-------------------------------------------------------------+
|                          app_main                           |
|  (Điều phối ứng dụng, phân tách Fast Task & Periodic Task)  |
+-------------------------------------------------------------+
          |                   |               |           |
          v                   v               v           v
    +-----------+       +-----------+   +-----------+ +-------+
    |  sensor   |       |  logger   |   |    cli    | | uart  |
    | (Lấy mẫu  |       | (Lưu trữ  |   | (Shell    | |(Giao  |
    |  Temp/Hum)|       |  32 logs) |   |  lệnh RX) | | tiếp) |
    +-----------+       +-----------+   +-----------+ +-------+
```

### 2. Trách nhiệm và ranh giới của từng module

| Module | Trách nhiệm duy nhất (Single Responsibility) | Ranh giới thiết kế (Design Boundary) |
|:---|:---|:---|
| `main` | Khởi tạo phần cứng vi điều khiển (MCU Clocks, GPIO, USART1, I2C1) qua STM32CubeMX HAL. | Không chứa logic ứng dụng. Chỉ gọi `app_init()` và trong vòng lặp `while(1)` gọi `app_run()`. |
| `app_main` | Quản trị viên của ứng dụng: quản lý thời gian (`HAL_GetTick()`), chia pha thực thi giữa tác vụ nhanh (`CLI_Process`) và tác vụ chu kỳ (`Sensor_Read`, `Logger_Write`, PC13 Heartbeat). | Không xử lý chi tiết từng ký tự UART hay thao tác mảng log. Ủy quyền cho các module con. |
| `sensor` | Đọc dữ liệu môi trường (nhiệt độ, độ ẩm). Hiện tại sử dụng thuật toán giả lập sinh số thực tế (Mock). | **Không được gọi `HAL_GetTick()`**. Không quan tâm dữ liệu được in ra đâu hay lưu vào đâu. Độc lập với thời gian hệ thống. |
| `logger` | Quản lý bộ đệm tĩnh lưu trữ dữ liệu các lần lấy mẫu (tối đa 32 bản ghi). Cung cấp các thao tác ghi, đếm, đọc theo chỉ mục, và xóa. | Không quan tâm dữ liệu từ cảm biến nào sinh ra, không in trực tiếp ra UART. Chỉ quản lý mảng dữ liệu trong RAM. |
| `uart` | Cầu nối giao tiếp vật lý với phần cứng USART1. Cung cấp API gửi ký tự/chuỗi (blocking TX) và nhận ký tự không chặn (non-blocking RX polling). | Không phân tích ngữ nghĩa của câu lệnh. Chỉ truyền/nhận các byte thô (`raw bytes`). |
| `cli` | Bộ thông dịch dòng lệnh người dùng: gom ký tự từ `uart` vào bộ đệm dòng, xử lý phím Backspace, Enter, so sánh chuỗi lệnh (`help`, `status`, `sensor read`...) và xuất kết quả. | Không trực tiếp truy cập thanh ghi phần cứng. Mọi giao tiếp xuất nhập đều qua module `uart`. |

---

## PHẦN B - QUÁ TRÌNH KHỞI ĐỘNG VI ĐIỀU KHIỂN (PROGRAM STARTUP)

Khi cấp nguồn hoặc nhấn nút Reset trên board STM32F103 Blue Pill, chuỗi sự kiện phần cứng và phần mềm diễn ra theo thứ tự nghiêm ngặt sau:

```
Reset (NRST)
     │
     ▼
[Phần cứng nạp Vector Table tại 0x08000000]
SP = *(uint32_t*)0x08000000 (Main Stack Pointer)
PC = *(uint32_t*)0x08000004 (Reset_Handler)
     │
     ▼
startup_stm32f103xb.s (Assembly)
     ├── SystemInit() : Thiết lập cấu hình thanh ghi xung nhịp cơ bản
     ├── Copy dữ liệu phần .data từ Flash vào SRAM
     ├── Khởi tạo vùng .bss (Zero-fill) về giá trị 0
     └── Gọi hàm main()
          │
          ▼
       main()
          ├── HAL_Init() : Khởi tạo bộ đếm SysTick 1ms, cấu hình Flash Prefetch
          ├── SystemClock_Config() : Cấu hình nguồn xung nhịp HSI 8 MHz
          ├── MX_GPIO_Init() : Cấu hình chân PC13 (Push-Pull Output)
          ├── MX_I2C1_Init() : Cấu hình ngoại vi I2C1 (PB6/PB7 - 100 kHz)
          ├── MX_USART1_UART_Init() : Cấu hình ngoại vi USART1 (PA9/PA10 - 115200 8N1)
          │
          ├── app_init() : Khởi tạo trạng thái phần mềm các module App
          │    ├── UART_Init()
          │    ├── Sensor_Init()
          │    ├── Logger_Init()
          │    └── CLI_Init()
          │
          └── while (1)
               │
               ▼
             app_run()  <── Chạy lặp đi lặp lại vô tận (Super-loop phi chặn)
               ├── CLI_Process() (Fast Task)
               └── Lấy mẫu chu kỳ 1000ms (Periodic Task)
```

### Phân biệt hàm chạy 1 lần và hàm chạy lặp lại

1. **Nhóm hàm chạy duy nhất 1 lần (Initialization Phase)**:
   - Bao gồm: `HAL_Init()`, `SystemClock_Config()`, các hàm `MX_*_Init()`, và `app_init()`.
   - **Tại sao?** Vì phần cứng vi điều khiển và trạng thái phần mềm chỉ cần được cấp xung nhịp, cấu hình chân I/O, thiết lập baudrate và dọn sạch bộ nhớ đệm ban đầu đúng 1 lần sau khi Reset. Nếu gọi lại các hàm này trong vòng lặp, hệ thống sẽ bị giật cục, reset ngoại vi liên tục và làm mất dữ liệu đang xử lý.

2. **Nhóm hàm chạy lặp lại vô hạn (Execution / Super-loop Phase)**:
   - Bao gồm: `app_run()` và các hàm con bên trong nó (`CLI_Process()`, kiểm tra thời gian lấy mẫu).
   - **Tại sao?** Vi điều khiển trong hệ thống nhúng không bao giờ được phép "kết thúc chương trình" (khác với ứng dụng console trên máy tính thoát về hệ điều hành). Nó phải liên tục túc trực để lắng nghe các byte gửi đến từ cổng UART và định thời kích hoạt việc lấy mẫu cảm biến theo thời gian thực.

---

## PHẦN C - LUỒNG DỮ LIỆU & BẢN CHẤT CON TRỎ (DATA FLOW & POINTER ANATOMY)

### 1. Luồng di chuyển dữ liệu từng bước

```
[Môi trường / Giả lập]
          │
          ▼
     s_sim_temp, s_sim_humi (Static trong sensor.c)
          │
          │ Sensor_Read(&sample)   <-- Ghi vào biến cục bộ trên Stack của app_run
          ▼
        sample.temperature
        sample.humidity
          │
          │ sample.timestamp = now <-- app_main gán thời gian lấy mẫu từ SysTick
          ▼
        sample.timestamp
          │
          │ Logger_Write(&sample)  <-- Truyền địa chỉ biến sample sang module logger
          ▼
     s_log_buffer[s_log_count] = *data  <-- Sao chép struct vào mảng tĩnh trong SRAM
```

### 2. Bản chất bộ nhớ và giải mã con trỏ (Pointer Deep Dive)

Hãy quan sát đoạn mã trong `app_run()`:
```c
SensorData_t sample;       /* Biến cục bộ nằm trên vùng nhớ STACK */
Sensor_Read(&sample);      /* Truyền địa chỉ của sample */
sample.timestamp = now;
Logger_Write(&sample);     /* Truyền địa chỉ của sample */
```

Và định nghĩa hàm trong `sensor.c`:
```c
uint8_t Sensor_Read(SensorData_t *data)
{
    if (data == NULL) return 0;
    data->temperature = s_sim_temp;
    data->humidity = s_sim_humi;
    return 1;
}
```

Và trong `logger.c`:
```c
uint8_t Logger_Write(const SensorData_t *data)
{
    if (data == NULL) return 0;
    if (s_log_count >= LOGGER_MAX_RECORDS) return 0;
    s_log_buffer[s_log_count] = *data;
    s_log_count++;
    return 1;
}
```

#### Sơ đồ ánh xạ địa chỉ RAM thực tế:

Giả sử trong SRAM của STM32F103 (bắt đầu từ `0x20000000`):
- Mảng `s_log_buffer` nằm ở vùng tĩnh (`.bss`): Địa chỉ `0x20000040`.
- Biến cục bộ `sample` nằm trong vùng ngăn xếp (`STACK`): Địa chỉ `0x20004FC0`.

```
Vùng nhớ STACK (Cao):
Địa chỉ: 0x20004FC0: [ temperature = 25.5f | humidity = 60.0f | timestamp = 1000 ]
                     ▲
                     │
Toán tử &sample ─────┘ (Trả về con số địa chỉ: 0x20004FC0)

Trong Sensor_Read(SensorData_t *data):
Biến con trỏ 'data' được cấp 4 byte lưu giá trị: 0x20004FC0.

Toán tử data->temperature = 25.5f:
- Bước 1: CPU lấy địa chỉ lưu trong 'data' (0x20004FC0).
- Bước 2: CPU tính offset của trường 'temperature' (offset 0).
- Bước 3: Ghi giá trị 25.5f trực tiếp vào ô nhớ 0x20004FC0!
(Đây chính là cú pháp viết tắt của (*data).temperature = 25.5f).

Trong Logger_Write(const SensorData_t *data):
Toán tử s_log_buffer[s_log_count] = *data:
- Toán tử giải con trỏ (*data) đại diện cho toàn bộ nội dung của struct tại địa chỉ 0x20004FC0 (12 bytes).
- Lệnh gán '=' thực hiện copy 12 bytes đó vào ô nhớ của s_log_buffer[s_log_count] nằm tại 0x20000040.
```

#### Tại sao lại dùng con trỏ ở đây?
1. **Tiết kiệm bộ nhớ và thời gian**: Struct `SensorData_t` có kích thước 12 byte (`float 4B + float 4B + uint32_t 4B`). Thay vì phải sao chép toàn bộ 12 byte vào ngăn xếp khi gọi hàm, ta chỉ truyền con trỏ 32-bit (4 byte).
2. **Cho phép hàm con ghi đè kết quả ra ngoài**: Trong C, đối số được truyền theo giá trị (`pass-by-value`). Nếu không dùng con trỏ `&sample`, `Sensor_Read` chỉ thao tác trên một bản sao tạm thời và `sample` gốc của `app_run()` sẽ không nhận được dữ liệu!
3. **Từ khóa `const` bảo vệ an toàn**: Trong `Logger_Write(const SensorData_t *data)`, từ khóa `const` đảm bảo rằng hàm này chỉ có quyền đọc dữ liệu từ địa chỉ đó, nếu ai đó vô tình viết `data->temperature = 0;` bên trong `Logger_Write`, trình biên dịch sẽ báo lỗi ngay lập tức!

---

## PHẦN D - QUẢN LÝ BỘ NHỚ: STATIC / GLOBAL / EXTERN

Một trong những tiêu chí quan trọng nhất của lập trình nhúng chuyên nghiệp là **quản lý phạm vi (scope) và thời gian sống (lifetime)** của biến.

### 1. Bảng kê khai toàn bộ các biến quan trọng trong dự án

| Tên biến | Module khai báo | Kiểu dữ liệu & Kích thước | Phân vùng bộ nhớ | Phạm vi truy cập (Scope) | Thời gian sống (Lifetime) | Khi nào thay đổi? |
|:---|:---|:---|:---|:---|:---|:---|
| `s_sim_temp` | `sensor.c` | `static float` (4 bytes) | `.data` | Chỉ trong `sensor.c` | Suốt vòng đời chương trình | Thay đổi mỗi khi hàm `Sensor_Read()` được gọi |
| `s_sim_humi` | `sensor.c` | `static float` (4 bytes) | `.data` | Chỉ trong `sensor.c` | Suốt vòng đời chương trình | Thay đổi mỗi khi hàm `Sensor_Read()` được gọi |
| `s_temp_step` | `sensor.c` | `static int8_t` (1 byte) | `.data` | Chỉ trong `sensor.c` | Suốt vòng đời chương trình | Đảo dấu khi nhiệt độ đạt biên 20°C hoặc 35°C |
| `s_humi_step` | `sensor.c` | `static int8_t` (1 byte) | `.data` | Chỉ trong `sensor.c` | Suốt vòng đời chương trình | Đảo dấu khi độ ẩm đạt biên 45% hoặc 80% |
| `s_log_buffer` | `logger.c` | `static SensorData_t[32]` (384 bytes) | `.bss` | Chỉ trong `logger.c` | Suốt vòng đời chương trình | Ghi mới khi gọi `Logger_Write()`, xóa khi `Logger_Clear()` |
| `s_log_count` | `logger.c` | `static uint16_t` (2 bytes) | `.bss` | Chỉ trong `logger.c` | Suốt vòng đời chương trình | Tăng 1 khi ghi log thành công, về 0 khi gọi `Logger_Clear()` |
| `s_last_tick` | `app_main.c` | `static uint32_t` (4 bytes) | `.bss` | Chỉ trong `app_main.c` | Suốt vòng đời chương trình | Cập nhật giá trị `now` mỗi khi hoàn thành chu kỳ lấy mẫu 1000ms |
| `s_cli_buffer` | `cli.c` | `static char[64]` (64 bytes) | `.bss` | Chỉ trong `cli.c` | Suốt vòng đời chương trình | Thêm ký tự khi người dùng gõ phím, reset khi bấm Enter |
| `s_cli_index` | `cli.c` | `static uint8_t` (1 byte) | `.bss` | Chỉ trong `cli.c` | Suốt vòng đời chương trình | Tăng/giảm theo thao tác gõ phím/backspace |
| `huart1` | `usart.c` | `UART_HandleTypeDef` (~60 bytes) | `.bss` | Toàn cục (`extern` trong `usart.h`) | Suốt vòng đời chương trình | Cấu hình ngoại vi và theo dõi trạng thái truyền/nhận UART1 |

### 2. Tại sao lại dùng `static` ở phạm vi tệp (File Scope Static)?

Trong C, khi một biến toàn cục được gắn từ khóa `static` ở đầu tệp, nó có **Internal Linkage**:
1. **Tính đóng gói (Encapsulation)**: Biến `s_log_buffer` và `s_log_count` chỉ có thể được đọc/ghi bởi các hàm nằm bên trong `logger.c`. Các module khác như `app_main.c` hay `cli.c` không thể can thiệp trực tiếp làm sai lệch dữ liệu mà bắt buộc phải thông qua các hàm API (`Logger_Write`, `Logger_GetCount`, `Logger_GetRecord`).
2. **Tránh xung đột tên (Name Collision)**: Bạn có thể đặt tên biến tĩnh `s_last_tick` trong `app_main.c` và một biến `s_last_tick` khác trong một module khác mà trình liên kết (Linker) không bao giờ báo lỗi trùng tên.

### 3. Tại sao và khi nào dùng `extern`?

- Từ khóa `extern` có tác dụng thông báo cho trình biên dịch: *"Biến này đã được cấp phát bộ nhớ ở một file .c khác, hãy cho phép tôi tham chiếu đến nó mà không cấp phát thêm ô nhớ mới"*.
- Trong dự án: `UART_HandleTypeDef huart1;` được khai báo thực tế tại `usart.c`. Trong file header `usart.h`, CubeMX đặt dòng:
  ```c
  extern UART_HandleTypeDef huart1;
  ```
- Nhờ vậy, file `uart.c` chỉ cần `#include "usart.h"` là có thể sử dụng trực tiếp handle `huart1` để gọi các hàm HAL của STM32 mà không bị lỗi `undefined symbol` hay `duplicate definition`.

---

## PHẦN E - ĐỊNH THỜI PHI CHẶN & TOÁN HỌC WRAP-SAFE TIMING

### 1. Cơ chế hoạt động của `HAL_GetTick()`

- Vi điều khiển Cortex-M3 có một bộ đếm phần cứng 24-bit gọi là **SysTick Timer**.
- STM32 HAL cấu hình SysTick tạo ngắt chính xác **1 ms một lần**.
- Trong chương trình phục vụ ngắt `SysTick_Handler()`, hàm `HAL_IncTick()` được gọi để tăng biến toàn cục 32-bit `uwTick` lên 1 đơn vị.
- Hàm `HAL_GetTick()` trả về giá trị hiện tại của biến `uwTick` này.

### 2. Phép trừ số nguyên không dấu (Unsigned Arithmetic) & Cơ chế Wrap-safe

Xét đoạn mã định thời trong `app_run()`:
```c
uint32_t now = HAL_GetTick();
if ((uint32_t)(now - s_last_tick) >= APP_SAMPLE_INTERVAL_MS)
{
    s_last_tick = now;
    /* Thực hiện công việc định kỳ */
}
```

Biến `uint32_t` có giá trị cực đại là $2^{32} - 1 = 4,294,967,295$ (tương đương khoảng **49.71 ngày** chạy liên tục).
Sau mốc này, `uwTick` sẽ bị tràn (overflow) và quay về `0`.

#### Bảng mô phỏng các trạng thái Tick:

| Trạng thái | `s_last_tick` | `now` (Tick hiện tại) | Phép tính `(uint32_t)(now - s_last_tick)` | Kết quả so sánh `>= 1000U` | Hành động của chương trình |
|:---|:---:|:---:|:---:|:---:|:---|
| Khởi động | 0 | 0 | $0 - 0 = 0$ | Sai (`False`) | Chưa đủ 1000ms, bỏ qua |
| Đang chạy | 0 | 500 | $500 - 0 = 500$ | Sai (`False`) | Chưa đủ 1000ms, bỏ qua |
| Đang chạy | 0 | 999 | $999 - 0 = 999$ | Sai (`False`) | Chưa đủ 1000ms, bỏ qua |
| **Đủ chu kỳ 1** | 0 | **1000** | $1000 - 0 = 1000$ | **Đúng (`True`)** | **Lấy mẫu sensor, ghi log, đảo LED, gán s_last_tick = 1000** |
| Đang chạy | 1000 | 1500 | $1500 - 1000 = 500$ | Sai (`False`) | Chưa đủ 1000ms, bỏ qua |
| **Đủ chu kỳ 2** | 1000 | **2000** | $2000 - 1000 = 1000$ | **Đúng (`True`)** | **Lấy mẫu sensor, ghi log, đảo LED, gán s_last_tick = 2000** |
| **TRÀN SỐ (Overflow)** | `0xFFFFFFF0` | `0x000003E0` | Xem giải thích toán học bên dưới | **Đúng (`True`)** | **Hệ thống vẫn chạy chính xác tuyệt đối!** |

#### Giải thích toán học trường hợp tràn số:
Giả sử lần lấy mẫu trước diễn ra lúc `s_last_tick = 0xFFFFFFF0` (chỉ còn 16 ms nữa là tràn số).
Lần kiểm tra tiếp theo diễn ra sau đó 1008 ms, lúc này `now` đã tràn và có giá trị `0x000003E0` (992 trong hệ thập phân).
Theo quy tắc số học modulo $2^{32}$ của kiểu số nguyên không dấu trong ngôn ngữ C:
$$\text{now} - \text{s\_last\_tick} = 0\text{x}000003\text{E}0 - 0\text{xFFFF\_FFF}0 = 0\text{x}000003\text{E}0 + 16 = 992 + 16 = 1008 \ge 1000$$
Khoảng chênh lệch vẫn tính ra chính xác là 1008 ms! **Không bao giờ bị lỗi đứng máy hay gián đoạn chu kỳ.**

### 3. So sánh Non-blocking với `HAL_Delay(1000)`

```
Cách dùng HAL_Delay(1000):
CPU: [====== BẬN CHỜ TRONG VÒNG LẶP DELAY 1000ms ======] -> [Lấy mẫu] -> [Lại Delay 1000ms...]
CLI: BỊ ĐÓNG BĂNG HOÀN TOÀN! Người dùng gõ phím trên bàn phím sẽ bị mất ký tự hoặc phản hồi cực trễ!

Cách dùng Non-blocking Super-loop (Dự án này):
CPU: [Check CLI] -> [Check Tick] -> [Check CLI] -> [Check Tick] -> [Check CLI]...
CLI: Phản hồi tức thì trong vài micro-giây khi có ký tự đến, trong khi việc lấy mẫu vẫn diễn ra đều đặn mỗi 1000 ms.
```

---

## PHẦN F - CHI TIẾT MODULE LOGGER & CƠ CHẾ BẢO VỆ BỘ ĐỆM CAPPED BUFFER

Module Logger được thiết kế theo mô hình **Capped Buffer** với sức chứa cố định `LOGGER_MAX_RECORDS = 32`.

### 1. Diễn biến trạng thái bộ đệm qua thời gian

```
Khởi tạo (Logger_Init):
s_log_count = 0
s_log_buffer: [  Trống  ][  Trống  ] ... [  Trống  ] (32 phần tử)

Sau chu kỳ 1 (1000 ms):
s_log_count = 1
s_log_buffer[0] = { temp=25.2, hum=60.5, timestamp=1000 }

Sau chu kỳ 2 (2000 ms):
s_log_count = 2
s_log_buffer[0] = { temp=25.2, hum=60.5, timestamp=1000 }
s_log_buffer[1] = { temp=25.5, hum=61.0, timestamp=2000 }

...

Sau chu kỳ 32 (32000 ms):
s_log_count = 32
s_log_buffer[0..31] đã chứa đầy 32 bản ghi hợp lệ!
```

### 2. Điều gì xảy ra khi bản ghi thứ 33 đến?

Khi chu kỳ 33 (33000 ms) kích hoạt, hàm `Logger_Write(&sample)` được gọi:

```c
uint8_t Logger_Write(const SensorData_t *data)
{
    if (data == NULL)
    {
        return 0;
    }

    /* Kiểm tra trần bộ đệm */
    if (s_log_count >= LOGGER_MAX_RECORDS)
    {
        return 0; /* TỪ CHỐI GHI, TRẢ VỀ MÃ LỖI 0 */
    }

    s_log_buffer[s_log_count] = *data;
    s_log_count++;
    return 1;
}
```

- **Hành vi**: Điều kiện `s_log_count >= 32` thỏa mãn. Hàm lập tức trả về `0`.
- **An toàn bộ nhớ**:
  - Không bao giờ thực hiện ghi vào phần tử `s_log_buffer[32]` (vốn nằm ngoài mảng, gây lỗi Buffer Overflow ghi đè lên các biến khác trong RAM).
  - Không gây treo hệ thống (`HardFault Crash`).
  - Dữ liệu của 32 bản ghi trước đó được bảo toàn nguyên vẹn.
- Để tiếp tục ghi mới, người dùng có thể dùng lệnh `log clear` trên CLI để đưa `s_log_count` về 0.

---

## PHẦN G - HÀNH TRÌNH TỪNG BYTE KÝ TỰ CỦA GIAO DIỆN DÒNG LỆNH (CLI DEEP DIVE)

Hãy cùng theo dõi hành trình vật lý và phần mềm khi bạn gõ lệnh: `sensor read` rồi nhấn phím **Enter**.

```
[Bàn phím PC]
     │ Người dùng bấm phím 's'
     ▼
[Phần mềm Terminal: PuTTY/TeraTerm]
     │ Đóng gói thành khung truyền UART: 1 Start bit, 8 Data bits (0x73), 1 Stop bit
     ▼
[Cáp USB & IC chuyển đổi CP2102/CH340]
     │ Chuyển đổi tín hiệu USB D+/D- thành mức điện áp UART 3.3V
     ▼
[Chân PA10 (USART1_RX) của STM32F103]
     │ Tín hiệu nối tiếp chạy vào phần cứng ngoại vi USART1
     ▼
[Thanh ghi dịch phần cứng USART1 Shift Register]
     │ Dịch từng bit vào, khi đủ 8 bit: chuyển sang thanh ghi Data Register (DR)
     │ Phần cứng tự động bật cờ RXNE (Receive Data Register Not Empty) lên 1
     ▼
[Vòng lặp app_run() -> CLI_Process()]
     │ CLI_Process gọi UART_ReceiveChar(&ch)
     │ UART_ReceiveChar kiểm tra cờ RXNE:
     │    ch = (char)(USART1->DR & 0xFF);
     │ (Thao tác đọc DR tự động xóa cờ RXNE về 0)
     ▼
[CLI_Process xử lý ký tự]
     ├── s_cli_buffer[0] = 's'; s_cli_index = 1;
     └── UART_SendChar('s');  <-- Echo ký tự ngược lại Terminal để bạn nhìn thấy chữ 's'
     │
     │ (Quá trình lặp lại tương tự cho: 'e', 'n', 's', 'o', 'r', ' ', 'r', 'e', 'a', 'd')
     │
     ▼
[Người dùng bấm Enter ('\r' hoặc '\n')]
     │ Ký tự '\r' (0x0D) đến nơi
     ├── UART_SendLine(""); // Xuống dòng trên Terminal
     ├── s_cli_buffer[11] = '\0'; // Kết thúc chuỗi bằng ký tự NULL
     ├── Gọi hàm CLI_ExecuteCommand("sensor read")
     │        │
     │        ├── strcmp("sensor read", "sensor read") == 0 -> Khớp lệnh!
     │        ├── Gọi Sensor_Read(&sample) -> Đọc nhiệt độ và độ ẩm giả lập
     │        ├── Định dạng chuỗi: "Temperature: 26.5 C", "Humidity: 60.0 %"...
     │        └── Gọi UART_SendLine(...) xuất chuỗi kết quả
     │                 │
     │                 ▼
     │            [USART1->DR] -> Chân PA9 (USART1_TX) -> Cáp USB -> Màn hình PC!
     │
     ├── Reset s_cli_index = 0; (Sẵn sàng cho lệnh tiếp theo)
     └── In dấu nhắc dòng lệnh mới: UART_SendString("\r\n> ");
```

### Xử lý tương tự với lệnh `log dump`:
Khi nhận lệnh `log dump`, `CLI_ExecuteCommand` lấy `count = Logger_GetCount()`. Nó chạy một vòng lặp `for (i = 0; i < count; i++)`, lấy từng bản ghi qua `Logger_GetRecord(i)`, định dạng thành chuỗi `[0] t=1000 temp=25.0 hum=60.0` và gọi `UART_SendLine()` truyền lần lượt từng dòng lên máy tính.

---

## PHẦN H - GIẢI MÃ TOÀN BỘ CÁC HÀM TRONG DỰ ÁN (FUNCTION WALKTHROUGH)

Dưới đây là giải phẫu chi tiết toàn bộ 18 hàm thuộc tầng ứng dụng (App Layer) do chúng ta xây dựng:

---

### Module `sensor.c`

#### 1. `Sensor_Init`
- **Prototype**: `void Sensor_Init(void);`
- **Caller (Ai gọi nó)**: `app_init()` trong `app_main.c`.
- **Callee (Nó gọi ai)**: Không gọi hàm nào khác.
- **Input / Output**: Không có tham số, không trả về giá trị.
- **Biến quan trọng**: `s_sim_temp`, `s_sim_humi`, `s_temp_step`, `s_humi_step`.
- **Các bước thực hiện**: Gán lại các giá trị mô phỏng ban đầu (25.0°C, 60.0%, step = 1).
- **Mục đích tồn tại**: Đưa module cảm biến về trạng thái xác định khi hệ thống khởi động hoặc reset.

#### 2. `Sensor_Read`
- **Prototype**: `uint8_t Sensor_Read(SensorData_t *data);`
- **Caller**: `app_run()` (chu kỳ lấy mẫu) và `CLI_ExecuteCommand()` (lệnh `sensor read`).
- **Callee**: Không gọi hàm nào khác.
- **Input**: Con trỏ `SensorData_t *data` trỏ đến vùng nhớ nhận dữ liệu.
- **Output**: Trả về `1` nếu đọc thành công, `0` nếu con trỏ truyền vào là `NULL`.
- **Biến quan trọng**: `data->temperature`, `data->humidity`, `s_sim_temp`, `s_sim_humi`.
- **Các bước thực hiện**:
  1. Kiểm tra phòng vệ `if (data == NULL) return 0;`.
  2. Tăng/giảm nhiệt độ giả lập 0.25°C trong biên [20.0°C, 35.0°C].
  3. Tăng/giảm độ ẩm giả lập 0.5% trong biên [45.0%, 80.0%].
  4. Gán giá trị vào `data->temperature` và `data->humidity`.
  5. Trả về `1`.
- **Mục đích tồn tại**: Cung cấp giao diện trừu tượng hóa phần cứng (HAL) để lấy dữ liệu môi trường. Sau này khi thay bằng cảm biến I2C thực tế, chỉ cần sửa bên trong hàm này mà không làm ảnh hưởng đến các module khác.

---

### Module `logger.c`

#### 3. `Logger_Init`
- **Prototype**: `void Logger_Init(void);`
- **Caller**: `app_init()`.
- **Input / Output**: Không / Không.
- **Biến quan trọng**: `s_log_count`.
- **Các bước**: Đặt `s_log_count = 0`.
- **Mục đích**: Làm rỗng danh sách bản ghi khi khởi động.

#### 4. `Logger_Write`
- **Prototype**: `uint8_t Logger_Write(const SensorData_t *data);`
- **Caller**: `app_run()` trong `app_main.c`.
- **Input**: Con trỏ hằng `const SensorData_t *data`.
- **Output**: `1` (thành công), `0` (lỗi NULL hoặc mảng đầy).
- **Biến quan trọng**: `s_log_buffer`, `s_log_count`, `LOGGER_MAX_RECORDS`.
- **Các bước**:
  1. Kiểm tra `if (data == NULL) return 0;`.
  2. Kiểm tra giới hạn `if (s_log_count >= LOGGER_MAX_RECORDS) return 0;`.
  3. Gán cấu trúc: `s_log_buffer[s_log_count] = *data;`.
  4. Tăng biến đếm: `s_log_count++;`.
  5. Trả về `1`.
- **Mục đích**: Ghi dữ liệu vào mảng an toàn, chống tràn bộ nhớ.

#### 5. `Logger_GetCount`
- **Prototype**: `uint16_t Logger_GetCount(void);`
- **Caller**: `CLI_ExecuteCommand()` (xử lý `status`, `log count`, `log dump`).
- **Input / Output**: Không tham số / Trả về `uint16_t` số lượng bản ghi hiện tại.
- **Mục đích**: Đóng gói dữ liệu (Getter), cho phép module khác đọc số lượng bản ghi mà không được quyền sửa đổi biến `s_log_count`.

#### 6. `Logger_GetRecord`
- **Prototype**: `const SensorData_t* Logger_GetRecord(uint16_t index);`
- **Caller**: `CLI_ExecuteCommand()` (khi duyệt mảng in `log dump`).
- **Input**: Chỉ số `uint16_t index`.
- **Output**: Con trỏ chỉ đọc `const SensorData_t*` trỏ tới phần tử thứ `index`, hoặc `NULL` nếu vượt ngưỡng.
- **Các bước**: Kiểm tra `if (index >= s_log_count) return NULL;`, sau đó trả về `&s_log_buffer[index];`.
- **Mục đích**: Cung cấp quyền truy cập phần tử an toàn có kiểm soát chỉ số mảng.

#### 7. `Logger_Clear`
- **Prototype**: `void Logger_Clear(void);`
- **Caller**: `CLI_ExecuteCommand()` (lệnh `log clear`).
- **Input / Output**: Không / Không.
- **Các bước**: Gán `s_log_count = 0;`.
- **Mục đích**: Đặt lại chỉ số ghi về 0 mà không tốn tài nguyên xóa trắng toàn bộ mảng.

---

### Module `uart.c`

#### 8. `UART_Init`
- **Prototype**: `void UART_Init(void);`
- **Caller**: `app_init()`.
- **Các bước**: Kiểm tra và dọn cờ lỗi Overrun `UART_FLAG_ORE` nếu có.
- **Mục đích**: Khởi tạo phần mềm cho UART, không cấu hình lại phần cứng đã được CubeMX thiết lập.

#### 9. `UART_SendChar`
- **Prototype**: `void UART_SendChar(char ch);`
- **Caller**: `UART_SendString()`, `CLI_Process()` (echo ký tự).
- **Callee**: `HAL_UART_Transmit()`.
- **Input**: Ký tự `char ch`.
- **Các bước**: Gọi `HAL_UART_Transmit(&huart1, (const uint8_t *)&ch, 1, 50);`.
- **Mục đích**: Gửi 1 byte ra cổng nối tiếp.

#### 10. `UART_SendString`
- **Prototype**: `void UART_SendString(const char *str);`
- **Caller**: `UART_SendLine()`, `CLI_Init()`, `CLI_Process()`.
- **Callee**: `HAL_UART_Transmit()`, `strlen()`.
- **Input**: Con trỏ chuỗi `const char *str`.
- **Các bước**: Kiểm tra NULL, tính độ dài chuỗi và truyền qua HAL.
- **Mục đích**: Gửi một chuỗi ký tự kết thúc bằng `\0`.

#### 11. `UART_SendLine`
- **Prototype**: `void UART_SendLine(const char *str);`
- **Caller**: `CLI_ExecuteCommand()`, `CLI_Init()`, `CLI_Process()`.
- **Callee**: `UART_SendString()`.
- **Input**: `const char *str`.
- **Các bước**: Gọi `UART_SendString(str);` rồi gửi thêm `"\r\n"`.
- **Mục đích**: Xuất một dòng văn bản hoàn chỉnh và đưa con trỏ terminal xuống dòng mới.

#### 12. `UART_ReceiveChar`
- **Prototype**: `uint8_t UART_ReceiveChar(char *ch);`
- **Caller**: `CLI_Process()`.
- **Input**: Con trỏ `char *ch` để ghi ký tự nhận được.
- **Output**: `1` (có ký tự mới), `0` (chưa có ký tự hoặc con trỏ NULL).
- **Các bước**:
  1. Kiểm tra `if (ch == NULL) return 0;`.
  2. Dọn cờ lỗi `UART_FLAG_ORE` nếu có.
  3. Kiểm tra cờ `__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE)`.
  4. Nếu có ký tự trong phần cứng: đọc trực tiếp `*ch = (char)(huart1.Instance->DR & 0x00FFU);` và trả về `1`.
  5. Nếu không có: trả về `0` ngay lập tức (không chặn CPU).
- **Mục đích**: Trọng tâm của cơ chế nhận dữ liệu phi chặn (Non-blocking RX Polling).

---

### Module `cli.c`

#### 13. `CLI_Init`
- **Prototype**: `void CLI_Init(void);`
- **Caller**: `app_init()`.
- **Các bước**: Đặt `s_cli_index = 0`, gửi banner chào mừng và dấu nhắc lệnh `> `.
- **Mục đích**: Thiết lập giao diện dòng lệnh ban đầu cho người dùng.

#### 14. `CLI_FormatFloat1Dec`
- **Prototype**: `static void CLI_FormatFloat1Dec(float val, char *out_buf, size_t out_size);`
- **Caller**: `CLI_ExecuteCommand()`.
- **Input**: Số thực `val`, con trỏ bộ đệm xuất `out_buf`, kích thước `out_size`.
- **Các bước**: Tách phần nguyên `int_part` và phần thập phân 1 chữ số `frac_part`, dùng `snprintf` định dạng theo kiểu số nguyên `%ld.%d`.
- **Mục đích**: Định dạng số thực chính xác và an toàn mà không cần bật thư viện float printf cồng kềnh trong trình biên dịch nhúng.

#### 15. `CLI_ExecuteCommand`
- **Prototype**: `static void CLI_ExecuteCommand(const char *cmd);`
- **Caller**: `CLI_Process()`.
- **Input**: Chuỗi lệnh `const char *cmd`.
- **Các bước**: So sánh chuỗi `cmd` với `help`, `status`, `sensor read`, `log count`, `log dump`, `log clear` bằng hàm `strcmp()` và gọi các xử lý tương ứng.
- **Mục đích**: Bộ phân tích ngữ nghĩa (Command Parser).

#### 16. `CLI_Process`
- **Prototype**: `void CLI_Process(void);`
- **Caller**: `app_run()`.
- **Callee**: `UART_ReceiveChar()`, `UART_SendChar()`, `CLI_ExecuteCommand()`.
- **Các bước**:
  1. Chạy vòng lặp `while (UART_ReceiveChar(&ch))`.
  2. Nếu là `\r` hoặc `\n`: Chốt chuỗi lệnh, gọi `CLI_ExecuteCommand`, reset bộ đệm, in lại dấu nhắc `> `.
  3. Nếu là Backspace (`\b` hoặc `0x7F`): Giảm chỉ số đệm, in chuỗi xóa màn hình `"\b \b"`.
  4. Nếu là ký tự thường: Lưu vào `s_cli_buffer` và echo lại terminal.
- **Mục đích**: Tác vụ nhanh (Fast Task) xử lý nhập liệu người dùng liên tục.

---

### Module `app_main.c`

#### 17. `app_init`
- **Prototype**: `void app_init(void);`
- **Caller**: `main()` trong `Core/Src/main.c`.
- **Callee**: `UART_Init()`, `Sensor_Init()`, `Logger_Init()`, `CLI_Init()`, `HAL_GetTick()`.
- **Mục đích**: Khởi động đồng bộ toàn bộ các module phần mềm của tầng ứng dụng.

#### 18. `app_run`
- **Prototype**: `void app_run(void);`
- **Caller**: `main()` bên trong vòng lặp vô hạn `while(1)`.
- **Callee**: `CLI_Process()`, `HAL_GetTick()`, `Sensor_Read()`, `Logger_Write()`, `HAL_GPIO_TogglePin()`.
- **Các bước**:
  1. Gọi `CLI_Process()` để phản hồi ngay lập tức nếu có dữ liệu UART.
  2. Lấy `now = HAL_GetTick()`.
  3. Kiểm tra chênh lệch `(uint32_t)(now - s_last_tick) >= 1000U`.
  4. Nếu đủ 1000ms: Cập nhật `s_last_tick = now`, đọc cảm biến, gán mốc thời gian, ghi log, đảo trạng thái LED PC13.
- **Mục đích**: Trái tim điều phối toàn bộ chương trình nhúng.

---

## PHẦN I - CÂY GỌI HÀM TOÀN CỤC (CALL GRAPH)

```
main()
 │
 ├── [Khởi tạo phần cứng bởi CubeMX]
 │    ├── HAL_Init()
 │    ├── SystemClock_Config()
 │    ├── MX_GPIO_Init()
 │    ├── MX_I2C1_Init()
 │    └── MX_USART1_UART_Init()
 │
 ├── app_init()  [Chạy 1 lần duy nhất]
 │    ├── UART_Init()
 │    ├── Sensor_Init()
 │    ├── Logger_Init()
 │    ├── CLI_Init()
 │    │    ├── UART_SendLine()
 │    │    └── UART_SendString()
 │    └── HAL_GetTick()
 │
 └── while(1)
      │
      └── app_run()  [Lặp lại liên tục]
           │
           ├── [FAST TASK - Non-blocking]
           │    └── CLI_Process()
           │         ├── UART_ReceiveChar()
           │         ├── UART_SendChar()
           │         ├── UART_SendString()
           │         └── CLI_ExecuteCommand()
           │              ├── strcmp()
           │              ├── Sensor_Read()
           │              ├── Logger_GetCount()
           │              ├── Logger_GetRecord()
           │              ├── Logger_Clear()
           │              ├── CLI_FormatFloat1Dec()
           │              └── UART_SendLine()
           │
           └── [PERIODIC TASK - 1000 ms Wrap-Safe]
                ├── HAL_GetTick()
                ├── Sensor_Read()
                ├── Logger_Write()
                └── HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin)
```

---

## PHẦN J - CÁC KHÁI NIỆM C CỐT LÕI QUA VÍ DỤ THỰC TẾ TRONG DỰ ÁN

Mỗi khái niệm dưới đây đều được trích xuất trực tiếp từ mã nguồn của dự án để bạn quan sát cách áp dụng thực tế:

### 1. Biến cục bộ (Local Variable)
```c
/* File: app_main.c, hàm app_run */
SensorData_t sample;
uint32_t now = HAL_GetTick();
```
- **Giải thích**: `sample` và `now` được cấp phát trên vùng nhớ Stack khi hàm `app_run()` được gọi và tự động giải phóng khi thoát khỏi hàm.

### 2. Biến tĩnh ở phạm vi tệp (File Scope Static)
```c
/* File: logger.c */
static SensorData_t s_log_buffer[LOGGER_MAX_RECORDS];
static uint16_t s_log_count = 0;
```
- **Giải thích**: Từ khóa `static` giới hạn phạm vi truy cập của `s_log_buffer` chỉ trong file `logger.c`. Bộ nhớ được cấp cố định trong vùng `.bss` của RAM, tồn tại suốt thời gian vi điều khiển hoạt động.

### 3. Từ khóa `extern`
```c
/* File: Core/Inc/usart.h */
extern UART_HandleTypeDef huart1;
```
- **Giải thích**: Báo cho trình biên dịch biết biến `huart1` đã được định nghĩa ở file khác (`usart.c`). Giúp nhiều file có thể truy cập chung một đối tượng ngoại vi mà không bị lỗi trùng định nghĩa.

### 4. Cấu trúc dữ liệu (Struct)
```c
/* File: App/Inc/sensor.h */
typedef struct {
    float temperature;  /* 4 bytes */
    float humidity;     /* 4 bytes */
    uint32_t timestamp; /* 4 bytes */
} SensorData_t;
```
- **Giải thích**: Gom nhóm các thuộc tính có liên quan chặt chẽ của một mẫu đo vào một kiểu dữ liệu duy nhất với tổng kích thước là 12 byte.

### 5. Toán tử lấy địa chỉ `&` và giải con trỏ `*`
```c
/* File: app_main.c */
Sensor_Read(&sample); /* Toán tử & lấy địa chỉ ô nhớ của biến sample */

/* File: logger.c */
s_log_buffer[s_log_count] = *data; /* Toán tử * đọc toàn bộ giá trị tại địa chỉ data trỏ tới */
```

### 6. Toán tử truy cập thành viên qua con trỏ `->`
```c
/* File: sensor.c, hàm Sensor_Read */
data->temperature = s_sim_temp;
```
- **Giải thích**: Cú pháp tương đương với `(*data).temperature = s_sim_temp;`. Truy xuất trực tiếp vào trường `temperature` của struct mà con trỏ `data` đang trỏ tới.

### 7. Từ khóa `const`
```c
/* File: App/Inc/logger.h */
uint8_t Logger_Write(const SensorData_t *data);
```
- **Giải thích**: Đảm bảo hàm `Logger_Write` chỉ đọc dữ liệu từ `data`, nếu cố tình sửa nội dung `data->temperature = 0`, compiler sẽ báo lỗi ngay.

### 8. Thao tác xử lý bit (Bitwise Operations)
```c
/* File: App/Src/uart.c, hàm UART_ReceiveChar */
*ch = (char)(huart1.Instance->DR & 0x00FFU);
```
- **Giải thích**: Thanh ghi Data Register (`DR`) của STM32 là thanh ghi 16-bit. Phép `& 0x00FFU` là phép toán **Bitmask** giúp trích xuất chính xác 8-bit thấp (chứa ký tự nhận được) và loại bỏ các bit trạng thái không mong muốn ở 8-bit cao.

### 9. Chỉ thị tiền xử lý (Preprocessor Directives & Header Guard)
```c
/* File: App/Inc/sensor.h */
#ifndef APP_SENSOR_H
#define APP_SENSOR_H
...
#endif /* APP_SENSOR_H */
```
- **Giải thích**: Header Guard ngăn chặn việc một file header bị include lặp lại nhiều lần trong cùng một đơn vị biên dịch (Translation Unit), tránh lỗi định nghĩa lại kiểu dữ liệu (`redefinition`).

---

## PHẦN K - LỘ TRÌNH ĐỌC CODE HIỆU QUẢ CHO NGƯỜI HỌC

Để nắm bắt dự án một cách khoa học nhất, bạn hãy mở và đọc các file theo đúng trình tự 10 bước sau:

1. **`Core/Src/main.c`**:
   - *Mục tiêu cần hiểu*: Nắm được điểm bắt đầu của chương trình (`main`), thứ tự khởi tạo phần cứng của CubeMX, vị trí đặt `app_init()` và vòng lặp `app_run()`.
2. **`App/Inc/sensor.h`**:
   - *Mục tiêu cần hiểu*: Nắm được định nghĩa struct `SensorData_t` và 2 hàm API cơ bản của module cảm biến.
3. **`App/Src/sensor.c`**:
   - *Mục tiêu cần hiểu*: Hiểu cách dữ liệu được mô phỏng dao động trong biên thực tế và cách hàm ghi dữ liệu vào con trỏ đầu ra `SensorData_t *data`.
4. **`App/Inc/logger.h`**:
   - *Mục tiêu cần hiểu*: Nắm được giới hạn số bản ghi `LOGGER_MAX_RECORDS = 32` và danh sách các thao tác với bộ đệm log.
5. **`App/Src/logger.c`**:
   - *Mục tiêu cần hiểu*: Nắm được kỹ thuật mảng tĩnh `s_log_buffer`, cơ chế chống tràn mảng khi `s_log_count >= 32` và cách trả về con trỏ an toàn trong `Logger_GetRecord`.
6. **`App/Inc/uart.h`**:
   - *Mục tiêu cần hiểu*: Nắm được API giao tiếp nối tiếp: gửi ký tự/chuỗi và nhận ký tự không chặn.
7. **`App/Src/uart.c`**:
   - *Mục tiêu cần hiểu*: Hiểu cách đọc trực tiếp thanh ghi `USART1->DR` kết hợp kiểm tra cờ `RXNE` để nhận dữ liệu non-blocking.
8. **`App/Inc/cli.h`**:
   - *Mục tiêu cần hiểu*: Nắm được 2 hàm API: khởi tạo (`CLI_Init`) và xử lý vòng lặp (`CLI_Process`).
9. **`App/Src/cli.c`**:
   - *Mục tiêu cần hiểu*: Hiểu cách gom từng ký tự vào bộ đệm `s_cli_buffer`, xử lý phím Backspace, Enter, định dạng số float không cần thư viện nặng, và phân tích chuỗi lệnh bằng `strcmp`.
10. **`App/Src/app_main.c`**:
    - *Mục tiêu cần hiểu*: Thấu hiểu toàn diện cách kết hợp tất cả các module trên vào một hệ thống thống nhất với 2 luồng: Fast Task (CLI) và Periodic Task (1000ms wrap-safe).

---

## PHẦN L - 30 CÂU HỎI KIỂM TRA ĐỘ THẤU HIỂU DỰ ÁN (CHECK QUESTIONS)

Hãy tự kiểm tra kiến thức của mình bằng 30 câu hỏi dưới đây sau khi đọc xong mã nguồn.

### Mức độ: Dễ (Easy - 10 câu)
1. Hàm `app_init()` được gọi bao nhiêu lần trong suốt quá trình chạy chương trình?
2. Chân GPIO nào trên board Blue Pill được sử dụng để làm đèn Heartbeat báo hiệu hệ thống còn sống?
3. Tại sao hàm `Sensor_Read` lại nhận tham số là `&sample` thay vì truyền trực tiếp `sample`?
4. Biến `s_log_count` trong `logger.c` dùng để làm gì? Giá trị khởi tạo của nó là bao nhiêu?
5. Bộ đệm của Logger trong dự án này có thể lưu trữ tối đa bao nhiêu bản ghi cùng một lúc?
6. Khi người dùng nhập lệnh `help` trên Terminal, module nào chịu trách nhiệm nhận và phân tích câu lệnh này?
7. Tốc độ baud mặc định (Baudrate) của cổng USART1 trong dự án này là bao nhiêu?
8. Ký tự nào biểu thị việc người dùng nhấn phím Enter trên bàn phím máy tính?
9. Hàm `Logger_Clear()` có cần phải dùng vòng lặp `for` để ghi đè số 0 vào toàn bộ mảng `s_log_buffer` không? Tại sao?
10. Để đảo trạng thái chân LED Heartbeat, hàm HAL nào của STM32 đã được sử dụng?

### Mức độ: Trung bình (Medium - 10 câu)
11. Tại sao trong toàn bộ mã nguồn của dự án này tuyệt đối không xuất hiện các hàm `malloc()` hay `free()`?
12. Tại sao hàm `app_run()` không sử dụng hàm `HAL_Delay(1000)` để tạo chu kỳ 1 giây?
13. Chuyện gì sẽ xảy ra nếu người dùng không gõ lệnh trong 10 phút liên tục? Vi điều khiển có bị treo hay đứng ở hàm `CLI_Process()` không?
14. Trong `logger.c`, chuyện gì xảy ra khi bản ghi thứ 33 được gửi đến hàm `Logger_Write()`?
15. Tại sao biến `s_last_tick` lại được khai báo là `static uint32_t` bên trong `app_main.c` mà không phải là biến cục bộ bình thường trong hàm `app_run()`?
16. Ý nghĩa của từ khóa `const` trong khai báo `uint8_t Logger_Write(const SensorData_t *data)` là gì?
17. Khi người dùng nhấn phím Backspace trên Terminal, chương trình gửi chuỗi ký tự nào ngược lại màn hình để xóa ký tự vừa hiển thị?
18. Tại sao hàm `Sensor_Read()` lại không được phép gọi `HAL_GetTick()` để tự gán `timestamp` cho cảm biến?
19. Tại sao trong `uart.c`, việc đọc trực tiếp thanh ghi `USART1->DR` lại có thể làm xóa cờ `RXNE` mà không cần gọi hàm xóa cờ riêng biệt?
20. Tại sao biến `huart1` lại cần có từ khóa `extern` trong file `usart.h`?

### Mức độ: Khó / Nâng cao (Hard - 10 câu)
21. Hãy giải thích tại sao biểu thức `(uint32_t)(now - s_last_tick) >= 1000U` vẫn hoạt động hoàn toàn chính xác khi biến `HAL_GetTick()` bị tràn số từ `0xFFFFFFFF` về `0` sau 49.7 ngày?
22. Nếu có 2 byte dữ liệu đến cổng USART1 liên tiếp quá nhanh mà CPU chưa kịp đọc byte trước, cờ lỗi nào của USART1 sẽ được bật lên? Module `uart.c` đã xử lý cờ lỗi này như thế nào để tránh kẹt bộ thu?
23. Tại sao trong `cli.c`, chúng ta lại tự viết hàm `CLI_FormatFloat1Dec()` thay vì sử dụng trực tiếp `%f` trong hàm `sprintf()` tiêu chuẩn?
24. Phân tích sự khác biệt về vùng nhớ (RAM layout) giữa biến `s_log_buffer` (trong `logger.c`) và biến `sample` (trong `app_run()`). Biến nào nằm ở `.bss`, biến nào nằm ở `Stack`?
25. Giả sử ta muốn nâng cấp hàm `Sensor_Read()` để đọc dữ liệu từ một cảm biến nhiệt độ I2C thực tế (như SHT30 hoặc AHT20), những file nào trong dự án bắt buộc phải sửa đổi và những file nào **hoàn toàn không cần sửa**?
26. Tại sao việc thực hiện lệnh `log dump` với đầy đủ 32 bản ghi trong phiên bản V1 lại được ghi chú là "có tính chất chặn (blocking)"? Khoảng thời gian CPU bị chiếm dụng là bao nhiêu mili-giây ở baudrate 115200?
27. Nếu kích thước bộ đệm `s_cli_buffer` là 64 byte, làm thế nào mã nguồn bảo vệ hệ thống không bị tràn bộ đệm nếu một người dùng cố tình gõ liên tục 100 ký tự mà không nhấn Enter?
28. Trong file `SmartSensorMonitor.uvprojx`, việc thêm 2 file `uart.c` và `cli.c` vào nhóm `Application/User/App` có vai trò kỹ thuật gì đối với trình biên dịch Arm Compiler 6?
29. Hãy so sánh ưu và nhược điểm của cơ chế nhận UART Non-blocking Polling (trong dự án này) với cơ chế nhận qua Ngắt (Interrupt RX) hoặc qua DMA (Direct Memory Access).
30. Giả sử nguồn cấp cho vi điều khiển bị nhiễu khiến thanh ghi PC (Program Counter) nhảy loạn xạ và kích hoạt Reset phần cứng. Dữ liệu trong mảng `s_log_buffer` có còn giữ được không? Tại sao?
