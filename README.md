# BLE Presence and Proximity Detector

Đồ án Thiết kế I - Học kỳ 2026.1  
Sinh viên: Trương Phạm Đăng Khoa (MSSV: 202414191 - Lớp: ET1-03-K69)  
Giảng viên hướng dẫn: Phan Xuân Vũ  
Trường Điện - Điện tử, Đại học Bách khoa Hà Nội  

## Giới thiệu
Đề tài xây dựng hệ thống phát hiện sự hiện diện và ước lượng khoảng cách trong phòng bằng công nghệ Bluetooth Low Energy (BLE) sử dụng vi điều khiển ESP32 DOIT DevKit V1. 

Thay vì dùng cảm biến chuyển động PIR (ngồi yên dễ bị báo sai) hay camera (liên quan đến quyền riêng tư), hệ thống sẽ quét liên tục các gói tin quảng bá BLE phát ra từ điện thoại hoặc beacon của người dùng, lọc nhiễu tín hiệu RSSI ngay trên ESP32 rồi gửi các sự kiện vào phòng (ARRIVAL) hoặc ra phòng (DEPARTURE) về server Python Flask. Server sẽ lưu lịch sử vào cơ sở dữ liệu MySQL và hiển thị trạng thái trực tiếp trên một trang web đơn giản.

## Nguyên lý và thông số chính
- Phần cứng: ESP32 DOIT DevKit V1 (cổng USB Type-C), dùng LED tích hợp ở chân GPIO2 để báo trạng thái có người trong vùng quét.
- Quét BLE: dùng thư viện NimBLE-Arduino (bản 1.4.2) ở chế độ quét chủ động (Active Scan), chu kỳ cửa sổ 60 ms / 100 ms để đảm bảo vừa bắt kịp gói tin BLE vừa duy trì ổn định kết nối Wi-Fi.
- Lọc nhiễu RSSI: áp dụng bộ lọc thông thấp IIR bậc 1 dạng EMA với hệ số alpha = 0.25 để làm mượt tín hiệu RSSI vốn hay bị nhảy do nhiễu đa đường và vật cản.
- Phát hiện vào/ra phòng:
  - Dùng hai ngưỡng trễ Hysteresis: ngưỡng vào là -65 dBm (cần 3 mẫu liên tiếp vượt ngưỡng để xác nhận ARRIVAL), ngưỡng ra là -78 dBm. Khoảng cách 13 dB giữa hai ngưỡng giúp hạn chế tình trạng báo vào/ra liên tục khi người dùng đứng sát ranh giới.
  - Cơ chế Timeout 20 giây: nếu quá 20 giây không nhận được gói tin quảng bá nào từ thiết bị đang ở trong phòng (ví dụ khi người dùng tắt Bluetooth hoặc đi khuất hẳn), ESP32 sẽ tự động gửi sự kiện DEPARTURE.
- Nhận diện thiết bị: hỗ trợ nhận diện theo địa chỉ MAC hoặc theo Service UUID 128-bit (để xử lý việc điện thoại Android/iOS tự đổi địa chỉ MAC ngẫu nhiên). Code hiện hỗ trợ theo dõi tối đa 50 thiết bị cùng lúc.

## Cấu trúc thư mục
- src/: mã nguồn firmware cho ESP32 (dùng PlatformIO)
  - config.h: nơi khai báo tên Wi-Fi, mật khẩu, địa chỉ SERVER_URL, các ngưỡng RSSI, thời gian timeout và danh sách thiết bị KNOWN_DEVS.
  - main.cpp: hàm setup() và loop() điều phối chính.
  - ble_tracker.h và ble_tracker.cpp: xử lý quét BLE, lọc EMA, kiểm tra ngưỡng vào/ra và timeout.
  - net_client.h và net_client.cpp: đưa sự kiện vào hàng đợi (Queue) và gửi HTTP POST dạng JSON lên server.
- backend/: mã nguồn server Python
  - config.py: thông số kết nối đến MySQL (host, user, password, tên database).
  - db.py: khởi tạo database, hai bảng users_devices và presence_logs, cùng các hàm ghi/đọc dữ liệu.
  - app.py: server Flask chạy các endpoint chính như / (giao diện web), /api/events (nhận sự kiện từ ESP32) và /api/status (trả trạng thái hiện tại).
  - templates/index.html: trang web hiển thị trạng thái phòng và lịch sử vào/ra (tự làm mới mỗi 2 giây).
- platformio.ini: file cấu hình bo mạch esp32doit-devkit-v1 và thư viện phụ thuộc.

## Hướng dẫn cài đặt và chạy thử

1. Nạp code cho ESP32:
- Mở thư mục dự án bằng VS Code đã cài extension PlatformIO.
- Mở file src/config.h, sửa lại WIFI_SSID, WIFI_PASS, SERVER_URL (địa chỉ IP máy tính chạy Flask) và Service UUID hoặc MAC của thiết bị cần test trong KNOWN_DEVS.
- Cắm cáp USB Type-C nối ESP32 với máy tính, bấm Upload để nạp code.
- Mở Serial Monitor ở tốc độ baud 115200 để theo dõi log kết nối Wi-Fi, giá trị RSSI thô/đã lọc và trạng thái gửi sự kiện.

2. Cấu hình và chạy Backend:
- Khởi động MySQL Server trên máy tính.
- Mở file backend/config.py và sửa lại mật khẩu (hoặc user) cho đúng với MySQL trên máy của bạn.
- Mở terminal, cài các thư viện Python cần thiết bằng lệnh:
  pip install flask flask-cors mysql-connector-python
- Di chuyển vào thư mục backend rồi chạy server:
  cd backend
  python app.py
- Mở trình duyệt và truy cập http://<IP_may_tinh>:5000 để xem trang trạng thái.

3. Kiểm thử bằng điện thoại:
- Cài ứng dụng nRF Connect trên điện thoại.
- Vào mục Advertiser, tạo một bản tin quảng bá có chứa đúng Service UUID 128-bit đã khai báo trong src/config.h rồi bật lên.
- Đưa điện thoại lại gần ESP32 để kiểm tra đèn LED GPIO2 sáng và web hiện ARRIVAL; sau đó đi ra xa hoặc tắt Advertiser và đợi khoảng 20 giây để kiểm tra LED tắt và web hiện DEPARTURE.

## Lưu ý
- ESP32 và máy tính chạy server cần kết nối chung một mạng Wi-Fi (nếu mạng trường chặn giao tiếp giữa các thiết bị trong LAN thì nên dùng điểm phát sóng di động từ điện thoại để test/demo).
- Nên kiểm tra lại tường lửa Windows (Windows Defender Firewall) để cho phép cổng 5000 nếu thấy ESP32 không gửi được request lên server.
