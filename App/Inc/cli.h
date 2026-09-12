#ifndef APP_CLI_H
#define APP_CLI_H

/**
 * @brief Khởi tạo trạng thái phần mềm của module CLI và in lời chào ban đầu.
 */
void CLI_Init(void);

/**
 * @brief Xử lý nhận ký tự và thực thi câu lệnh CLI theo cơ chế non-blocking (Fast Task).
 *        Hàm này được gọi liên tục trong vòng lặp app_run().
 */
void CLI_Process(void);

#endif /* APP_CLI_H */
