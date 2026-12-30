# Kế Hoạch Kiểm Thử Toàn Diện (TEST_PLAN)
## Dự án: SmartSensorMonitor (STM32F103C8T6 Blue Pill)

Tài liệu này xác định 10 kịch bản kiểm thử (Test Cases) có cấu trúc từ mức cơ bản đến chi tiết, giúp xác nhận tính đúng đắn, an toàn bộ nhớ và khả năng vận hành thời gian thực của firmware trên phần cứng thực tế.

---

## 1. Môi trường & Thiết lập kiểm thử (Test Setup)

- **Vi điều khiển**: STM32F103C8T6 (Blue Pill).
- **Mạch nạp & Debug**: ST-Link V2.
- **Giao tiếp Nối tiếp**: Mạch chuyển đổi USB-to-UART (CP2102/CH340/FT232R):
  - Chân PA9 (TX) nối vào chân RX của mạch nạp UART.
  - Chân PA10 (RX) nối vào chân TX của mạch nạp UART.
  - Chân GND nối chung với GND vi điều khiển.
- **Phần mềm Terminal trên máy tính**: PuTTY, Tera Term, hoặc Arduino Serial Monitor.
  - Cấu hình cổng COM tương ứng: **115200 baud, 8 Data bits, 1 Stop bit, No Parity, No Flow Control**.
- **Trạng thái trước khi test**: Nạp firmware đã biên dịch thành công từ Keil MDK-ARM (0 Errors, 0 Warnings).

---

## 2. Danh mục 10 kịch bản kiểm thử (Test Cases)

---

### TEST 1: Khởi động hệ thống (System Boot & Banner)
- **Mục tiêu**: Xác nhận vi điều khiển khởi động bình thường, không bị treo ở `Error_Handler` hay `HardFault`, và gửi lời chào khởi động.
- **Các bước thực hiện**:
  1. Mở phần mềm Terminal trên máy tính, kết nối vào cổng COM của mạch UART ở 115200 baud.
  2. Nhấn nút Reset (**NRST**) trên board STM32 Blue Pill.
- **Kết quả kỳ vọng (Expected)**:
  - Màn hình Terminal hiển thị đầy đủ banner khởi động:
    ```
    ========================================
      Smart Sensor Monitor (STM32F103)
      Type 'help' for available commands
    ========================================
    > 
    ```
  - Dấu nhắc dòng lệnh `> ` xuất hiện ở cuối.
- **Tiêu chí**: PASS

---

### TEST 2: Đèn báo hiệu nhịp tim (PC13 Heartbeat LED)
- **Mục tiêu**: Kiểm tra tính chính xác của cơ chế định thời chu kỳ 1000 ms (Periodic Task) và chân GPIO PC13.
- **Các bước thực hiện**:
  1. Quan sát đèn LED tích hợp (màu xanh lá/đỏ) tại vị trí chân PC13 trên board Blue Pill.
  2. Sử dụng đồng hồ bấm giờ đo chu kỳ nhấp nháy của LED trong khoảng 10 giây.
- **Kết quả kỳ vọng (Expected)**:
  - LED PC13 đổi trạng thái (sáng -> tắt hoặc tắt -> sáng) đều đặn mỗi **1000 ms** (1 giây).
  - Nhịp nháy duy trì liên tục và đều đặn, không bị đơ giật.
- **Tiêu chí**: PASS

---

### TEST 3: Đọc dữ liệu cảm biến (Sensor Data Validity)
- **Mục tiêu**: Xác nhận module Sensor trả về dữ liệu nhiệt độ và độ ẩm hợp lệ trong dải sinh dữ liệu.
- **Các bước thực hiện**:
  1. Tại màn hình Terminal, gõ câu lệnh: `sensor read` và nhấn **Enter**.
  2. Chờ 3 giây, tiếp tục gõ: `sensor read` và nhấn **Enter**.
- **Kết quả kỳ vọng (Expected)**:
  - Dữ liệu hiển thị đúng định dạng:
    ```
    Temperature: 25.2 C
    Humidity: 60.5 %
    Timestamp: 3450 ms
    ```
  - Giá trị nhiệt độ nằm trong dải [20.0°C - 35.0°C].
  - Giá trị độ ẩm nằm trong dải [45.0% - 80.0%].
  - Giá trị `Timestamp` phản ánh đúng thời gian hệ thống tính từ lúc khởi động.
- **Tiêu chí**: PASS 

---

### TEST 4: Hoạt động tự động của Logger (Periodic Logging)
- **Mục tiêu**: Kiểm tra Periodic Task tự động ghi dữ liệu vào Logger mỗi chu kỳ 1000ms.
- **Các bước thực hiện**:
  1. Ngay sau khi Reset hệ thống khoảng 3 giây, gõ lệnh: `log count` và nhấn **Enter**.
  2. Chờ tiếp khoảng 5 giây, gõ lại lệnh: `log count` và nhấn **Enter**.
- **Kết quả kỳ vọng (Expected)**:
  - Lần 1 hiển thị: `Records: 3` (hoặc tương đương số giây đã trôi qua).
  - Lần 2 hiển thị: `Records: 8` (số lượng tăng chính xác tương ứng số giây đã chạy).
- **Tiêu chí**: fail (khi test hiện Records: 32 sau đó 5 giấy vẫn thế sau khi reset thì lúc đầu là 7 sau 10 giây lên 21 có vẻ giới hạn là 32 rồi k tăng nữa)

---

### TEST 5: Cơ chế bảo vệ tràn bộ đệm Logger (Logger Buffer Guard)
- **Mục tiêu**: Xác nhận khi bộ đệm đạt tối đa 32 bản ghi, Logger từ chối ghi thêm an toàn, không bị tràn ô nhớ RAM và không gây crash hệ thống.
- **Các bước thực hiện**:
  1. Sau khi cấp nguồn/reset hệ thống, để yên mạch hoạt động ít nhất 35 giây (hơn 35 chu kỳ lấy mẫu).
  2. Gõ lệnh: `log count` và nhấn **Enter**.
  3. Gõ lệnh: `status` và nhấn **Enter**.
  4. Quan sát LED PC13.
- **Kết quả kỳ vọng (Expected)**:
  - `log count` dừng cố định ở giá trị: `Records: 32`.
  - `status` báo: `Log Records: 32 / 32`.
  - Không xuất hiện hiện tượng vi điều khiển bị treo hay reset đột ngột.
  - LED PC13 vẫn nhấp nháy bình thường mỗi 1000 ms.
- **Tiêu chí**: PASS 

---

### TEST 6: Lệnh trợ giúp CLI (CLI Help Command)
- **Mục tiêu**: Kiểm tra bộ phân tích lệnh phản hồi đúng khi nhận lệnh `help`.
- **Các bước thực hiện**:
  1. Gõ: `help` và nhấn **Enter**.
- **Kết quả kỳ vọng (Expected)**:
  - Terminal hiển thị danh sách câu lệnh:
    ```
    Commands:
    help
    status
    sensor read
    log count
    log dump
    log clear

    > 
    ```
- **Tiêu chí**: [ ] PASS

---

### TEST 7: Lệnh kiểm tra trạng thái (CLI Status Command)
- **Mục tiêu**: Xác nhận câu lệnh `status` hiển thị đúng Uptime và số bản ghi hiện tại.
- **Các bước thực hiện**:
  1. Gõ: `status` và nhấn **Enter**.
- **Kết quả kỳ vọng (Expected)**:
  - Terminal hiển thị thông tin dạng:
    ```
    System Uptime: 12500 ms
    Log Records: 12 / 32
    Heartbeat LED: PC13 Active (1000 ms)

    > 
    ```
- **Tiêu chí**: PASS 

---

### TEST 8: Lệnh đọc số lượng bản ghi (CLI Log Count Command)
- **Mục tiêu**: Kiểm tra hàm `Logger_GetCount()` thông qua CLI.
- **Các bước thực hiện**:
  1. Gõ: `log count` và nhấn **Enter**.
- **Kết quả kỳ vọng (Expected)**:
  - Terminal hiển thị: `Records: N` (với N là số bản ghi hiện tại từ 0 đến 32).
- **Tiêu chí**: [ ] PASS 

---

### TEST 9: Xuất toàn bộ dữ liệu Log (CLI Log Dump Command)
- **Mục tiêu**: Kiểm tra khả năng duyệt mảng tĩnh và in ra danh sách lịch sử đo lường qua UART.
- **Các bước thực hiện**:
  1. Khi đã có một số bản ghi (ví dụ sau 5-10 giây), gõ lệnh: `log dump` và nhấn **Enter**.
- **Kết quả kỳ vọng (Expected)**:
  - Terminal in lần lượt từng bản ghi từ chỉ số 0 đến N-1:
    ```
    [0] t=1000 temp=25.2 hum=60.5
    [1] t=2000 temp=25.5 hum=61.0
    [2] t=3000 temp=25.7 hum=61.5
    ...
    ```
  - Các mốc `t` tăng dần đều đặn xấp xỉ 1000 ms.
- **Tiêu chí**: [ ] PASS 

---

### TEST 10: Xóa dữ liệu Log (CLI Log Clear Command)
- **Mục tiêu**: Xác nhận lệnh `log clear` đưa bộ đếm bản ghi về 0 và cho phép ghi lại từ đầu.
- **Các bước thực hiện**:
  1. Gõ lệnh: `log clear` và nhấn **Enter**.
  2. Gõ ngay lệnh: `log count` và nhấn **Enter**.
  3. Chờ 2 giây, gõ tiếp: `log dump` và nhấn **Enter**.
- **Kết quả kỳ vọng (Expected)**:
  - Bước 1: Terminal in `Log cleared.`.
  - Bước 2: Terminal in `Records: 0` (hoặc 1 nếu vừa tròn 1 giây mới).
  - Bước 3: Terminal bắt đầu xuất bản ghi mới ghi nhận từ mốc `[0] t=...`.
- **Tiêu chí**: [ ] PASS 

---

## 3. Bảng tổng hợp kết quả nghiệm thu (Sign-off Matrix)

| Mã kiểm thử | Tên bài test | Kết quả thực tế | Người thực hiện | Ngày kiểm thử | Ghi chú |
|:---:|:---|:---:|:---:|:---:|:---|
| **TEST 1** | Khởi động hệ thống (System Boot) | | | | |
| **TEST 2** | LED Heartbeat PC13 | | | | |
| **TEST 3** | Sensor Mock Read | | | | |
| **TEST 4** | Periodic Logging | | | | |
| **TEST 5** | Logger Buffer Guard (32 records max) | | | | |
| **TEST 6** | CLI Help | | | | |
| **TEST 7** | CLI Status | | | | |
| **TEST 8** | CLI Log Count | | | | |
| **TEST 9** | CLI Log Dump | | | | |
| **TEST 10** | CLI Log Clear | | | | |
