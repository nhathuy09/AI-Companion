# BD-1: AI Agent Real-time Robot

## 1. Tổng quan dự án
BD-1 là dự án robot tương tác thông minh được thiết kế để giao tiếp bằng giọng nói và phân tích dữ liệu môi trường theo thời gian thực. Dự án kết hợp công nghệ IoT, xử lý AI tại biên (Edge AI) và các dịch vụ Cloud AI để tạo ra một trợ lý ảo có khả năng phản hồi tự nhiên.

## 2. Kiến trúc hệ thống
Hệ thống được thiết kế theo mô hình phân tầng, tận dụng sự linh hoạt của các giao thức truyền tin hiện đại:

* Tầng thiết bị biên (Edge Layer): Sử dụng vi điều khiển ESP32-S3 làm bộ điều khiển trung tâm. Thiết bị chịu trách nhiệm thu âm (INMP441), đọc cảm biến (DHT11, SGP30, BH1750) và hiển thị giao diện qua màn hình TFT.
* Tầng xử lý trung gian (Gateway Layer): Sử dụng Node-RED làm trung tâm điều phối và Script Python thực hiện xử lý AI chuyên sâu (OpenWakeWord).
* Tầng dịch vụ (Cloud Layer): Sử dụng Google Gemini API thông qua kết nối WebSocket để xử lý hội thoại và tạo phản hồi thông minh.

## 3. Giao thức truyền thông
Hệ thống sử dụng các giao thức truyền thông chuyên biệt nhằm tối ưu hóa luồng dữ liệu:

* UDP: Truyền luồng dữ liệu âm thanh (Audio Buffer) thời gian thực từ ESP32 qua Node-RED đến Python để xử lý AI.
* MQTT: Truyền dữ liệu cảm biến và trạng thái hệ thống giữa ESP32 và Node-RED.
* WebSocket: Kết nối hai chiều để truyền phản hồi từ Cloud xuống thiết bị.

## 4. Danh mục linh kiện chính
* Vi điều khiển: ESP32-S3.
* Âm thanh: Microphone INMP441 (I2S), Mạch khuếch đại MAX98357A, Loa 3 Ohm - 4 Watt.
* Cảm biến: SGP30 (Chất lượng không khí), BH1750 (Ánh sáng), DHT11 (Nhiệt độ/Độ ẩm).
* Hiển thị: Màn hình TFT 1.8 inch.

## 5. Hướng dẫn vận hành
1. Cấu hình ESP32: Cài đặt firmware để thiết lập kết nối Wi-Fi và các thông số cảm biến.
2. Khởi động Gateway: Chạy luồng Node-RED và Script Python để kích hoạt tiến trình lắng nghe từ khóa.
3. Tương tác: Sử dụng từ khóa kích hoạt đã thiết lập để khởi tạo phiên hội thoại với hệ thống.

## 6. Đánh giá hệ thống
Hệ thống vận hành ổn định trong môi trường thử nghiệm, đảm bảo khả năng tương tác giọng nói với độ trễ thấp và cung cấp dữ liệu môi trường chính xác. Các hạn chế hiện tại bao gồm sự phụ thuộc vào kết nối Internet và khả năng xử lý tạp âm, đây là định hướng nâng cấp trong các giai đoạn phát triển tiếp theo.

---
