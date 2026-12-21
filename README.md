# 🗑️ THÙNG RÁC THÔNG MINH IOT

Dự án cuối kỳ môn học: **Phát triển ứng dụng IoT (PHY3640)**  
Trường: **Trường Đại học Khoa học Tự nhiên, ĐHQGHN (VNU-HUS)**  
Giảng viên: **Nguyễn Anh Tuấn**  
Sinh viên thực hiện: **Nguyễn Trọng Tùng - 23001638**

---

## 1. Đặt bài toán

### Bối cảnh và Nhu cầu thực tế
Trong không gian sinh hoạt và làm việc cá nhân như bàn học, phòng trọ sinh viên hay phòng ngủ, một chiếc thùng rác nhỏ là vật dụng rất quen thuộc. Tuy nhiên, các loại thùng rác nhỏ truyền thống vẫn bộc lộ nhiều bất tiện trong quá trình sử dụng hằng ngày:
- **Bất tiện khi bận tay:** Khi đang học tập, làm việc với máy tính, ăn uống hoặc dọn dẹp đồ trên bàn, việc phải dùng tay mở nắp thùng rác vừa bất tiện vừa mất vệ sinh.
- **Quên đổ rác & phát sinh mùi:** Thùng rác có dung tích nhỏ nên rất nhanh đầy. Nếu đặt dưới gầm bàn hoặc góc khuất, người dùng dễ quên đổ rác, dẫn đến rác bị tràn, có mùi hôi khó chịu trong phòng kín.
- **Tiềm ẩn rủi ro an toàn:** Việc vô tình vứt tàn thuốc, đồ nóng hoặc chất dễ cháy vào thùng rác nhỏ trong phòng kín có thể gây khói hoặc hỏa hoạn nếu không phát hiện kịp thời.

Từ những bất tiện thực tế đó, dự án hướng tới thiết kế một **thùng rác nhỏ thông minh IoT** phục vụ nhu cầu cá nhân với **4 mục tiêu cốt lõi**:
1. **Tự động hóa không chạm:** Mở nắp tự động khi đưa tay lại gần nhờ cảm biến siêu âm và động cơ servo, đồng thời hỗ trợ nút bấm cơ và điều khiển từ xa khi cần giữ mở nắp lâu.
2. **Theo dõi mức rác trực quan:** Đo lường chính xác phần trăm (%) rác bên trong thùng theo thời gian thực và hiển thị trên bảng điều khiển Node-RED (trên máy tính).
3. **Tương tác âm thanh thân thiện:** Phát thông báo giọng nói tiếng Việt qua mạch khuếch đại I2S MAX98357A khi mở/đóng nắp và cảnh báo, có thể bật/tắt loa hoặc chỉnh âm lượng linh hoạt.
4. **Cảnh báo mùi hôi & khói sớm:** Tích hợp cảm biến MQ-135 theo dõi chất lượng không khí bên trong thùng rác (ADC/PPM) và đưa ra cảnh báo ngay khi vượt ngưỡng cài đặt.

### Nguồn cảm hứng và Động lực
- Mong muốn cải thiện trải nghiệm sinh hoạt hằng ngày trong góc học tập/làm việc bằng một thiết bị nhỏ gọn, tiện lợi và dễ tùy biến.
- Tự tay xây dựng một mô hình IoT hoàn chỉnh, chi phí hợp lý từ vi điều khiển ESP32 và các linh kiện phổ thông, có khả năng kết nối cloud (EMQX) và quản lý linh hoạt qua Node-RED Dashboard.

---

## 2. Linh kiện sử dụng

<table>
  <thead>
    <tr>
      <th align="center" width="5%">STT</th>
      <th align="left" width="27%">Tên linh kiện</th>
      <th align="center" width="8%">Số lượng</th>
      <th align="left" width="45%">Thông số / Vai trò</th>
      <th align="center" width="20%">Hình ảnh</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td align="center">1</td>
      <td><b>ESP32 DevKit V1</b></td>
      <td align="center">1</td>
      <td>Vi điều khiển trung tâm, tích hợp WiFi kết nối EMQX Cloud</td>
      <td align="center"><img src="images/esp32.jpg" width="110"></td>
    </tr>
    <tr>
      <td align="center">2</td>
      <td><b>Cảm biến siêu âm HC-SR04</b></td>
      <td align="center">2</td>
      <td>1 cái nhận diện tay mở nắp, 1 cái gắn dưới nắp đo % rác</td>
      <td align="center"><img src="images/hssr04.webp" width="110"></td>
    </tr>
    <tr>
      <td align="center">3</td>
      <td><b>Động cơ Servo MG996R (360°)</b></td>
      <td align="center">1</td>
      <td>Cơ cấu chấp hành đóng/mở nắp thùng rác</td>
      <td align="center"><img src="images/MG996.jpg" width="110"></td>
    </tr>
    <tr>
      <td align="center">4</td>
      <td><b>Mạch khuếch đại I2S MAX98357A</b></td>
      <td align="center">1</td>
      <td>Giải mã âm thanh số I2S từ ESP32</td>
      <td align="center"><img src="images/MAX98357A.webp" width="110"></td>
    </tr>
    <tr>
      <td align="center">5</td>
      <td><b>Loa mini (8Ω - 3W)</b></td>
      <td align="center">1</td>
      <td>Phát thông báo giọng nói & còi cảnh báo</td>
      <td align="center"><img src="images/Loa.webp" width="110"></td>
    </tr>
    <tr>
      <td align="center">6</td>
      <td><b>Cảm biến khí gas/khói MQ-135</b></td>
      <td align="center">1</td>
      <td>Theo dõi nồng độ mùi hôi, khói/khí độc (ADC & PPM)</td>
      <td align="center"><img src="images/MQ135.webp" width="110"></td>
    </tr>
    <tr>
      <td align="center">7</td>
      <td><b>Nút bấm cơ (Push Button)</b></td>
      <td align="center">1</td>
      <td>Nhấn để mở giữ nắp, chuyển từ tự động sang giữ mở, hoặc đóng nắp</td>
      <td align="center"><img src="images/button.webp" width="110"></td>
    </tr>
    <tr>
      <td align="center">8</td>
      <td><b>Điện trở 9.68kΩ (1%)</b></td>
      <td align="center">2</td>
      <td>Cầu phân áp chia đôi (50%) hạ tín hiệu từ chân AO của MQ-135 (nguồn thực 5.07V) xuống tối đa ~2.535V an toàn và nằm trọn trong vùng tuyến tính của ADC ESP32</td>
      <td align="center"><img src="images/tro.jpg" width="110"></td>
    </tr>
    <tr>
      <td align="center">9</td>
      <td><b>Mạch nguồn MB102</b></td>
      <td align="center">1</td>
      <td>Hạ áp và cấp nguồn 5V (~5.07V thực đo) / 3.3V cho hệ thống</td>
      <td align="center"><img src="images/mb102.png" width="110"></td>
    </tr>
    <tr>
      <td align="center">10</td>
      <td><b>Adapter 9V 0.6A</b></td>
      <td align="center">1</td>
      <td>Nguồn điện cấp vào mạch MB102</td>
      <td align="center"><img src="images/adapter.webp" width="110"></td>
    </tr>
    <tr>
      <td align="center">11</td>
      <td><b>Breadboard</b></td>
      <td align="center">1</td>
      <td>Bảng cắm thử nghiệm mạch</td>
      <td align="center"><img src="images/breadboard.webp" width="110"></td>
    </tr>
    <tr>
      <td align="center">12</td>
      <td><b>Dây cắm Jumper</b></td>
      <td align="center">1 bộ</td>
      <td>Kết nối các linh kiện với ESP32</td>
      <td align="center"><img src="images/day.jfif" width="110"></td>
    </tr>
  </tbody>
</table>

---

## 3. Phần mềm & Giao thức

- **Môi trường lập trình:** PlatformIO (Visual Studio Code) / Arduino C++
- **Thư viện chính:** `WiFi`, `WiFiClientSecure`, `PubSubClient`, `ArduinoJson`, `ESP32Servo`, `ESP_I2S`
- **Tạo dữ liệu âm thanh (`am_thanh_esp32.h`):** Python (Google Colab) sử dụng `gTTS` sinh giọng nói tiếng Việt và `ffmpeg` chuẩn hóa về **16 kHz, 16-bit PCM, Mono**, cắt khoảng lặng hai đầu (`silenceremove`), đóng gói thành mảng byte `PROGMEM`.
- **MQTT Broker:** EMQX Cloud (MQTT over TLS/SSL, Port `8883`)
- **Giao diện giám sát & điều khiển:** Node-RED Dashboard
  - **Giám sát trạng thái:** Đồng hồ thời gian thực, trạng thái kết nối ESP32 (`ONLINE`/`OFFLINE` qua MQTT LWT), đồng hồ Gauge % rác, biểu đồ lịch sử % rác, trạng thái nắp và loa.
  - **Chất lượng không khí (MQ-135):** Hiển thị trạng thái (`NORMAL`/`ODOR`/`FIRE`), giá trị `ADC (0–4095)`, nồng độ quy đổi `PPM` và biểu đồ theo thời gian thực.
  - **Điều khiển từ xa:** Nút `MỞ GIỮ NẮP`, `ĐÓNG NẮP`, công tắc gạt bật/tắt **Âm thanh (Loa)** và công tắc gạt **Tự động mở nắp (Auto/Manual)**.
  - **Cài đặt hệ thống:** Thanh trượt chỉnh **Âm lượng loa (%)**, 2 ô chỉnh **Ngưỡng mùi (ADC)** và **Ngưỡng cháy (ADC)**.
  - **Lưu trữ dữ liệu:** Tự động ghi log lịch sử ra file `thung_rac_log.csv`.

---

## 4. Nguyên lý hoạt động

1. **Kiểm soát nắp không chạm (Chế độ Auto):** Cảm biến HC-SR04 phía trước liên tục đo khoảng cách. Khi phát hiện vật cản ≤ 7 cm (lọc nhiễu 2 lần liên tiếp), ESP32 điều khiển Servo MG996R quay mở nắp và phát âm thanh qua loa MAX98357A. Sau tối thiểu 3 giây và không còn vật cản, nắp tự đóng lại.
2. **Điều khiển thủ công:** Người dùng có thể nhấn nút cơ hoặc bấm nút trên Node-RED Dashboard để mở giữ nắp, đóng nắp, hoặc gạt công tắc tắt/bật chế độ cảm biến tự động.
3. **Giám sát mức rác thời gian thực:** Cảm biến HC-SR04 gắn dưới nắp đo khoảng cách đến mặt rác (lấy trung bình 7 lần đo), quy đổi ra phần trăm (%) dựa trên chiều cao thùng (`23.0 cm` rỗng, `4.5 cm` đầy) và tự động gửi JSON lên Node-RED mỗi **3 giây** (khi nắp đang đóng) hoặc ngay sau khi đóng nắp.
4. **Cảnh báo mùi hôi & khói/cháy (MQ-135):** Cảm biến MQ-135 (nền không khí sạch thấp, hiệu chuẩn qua cầu phân áp 2 × `9.68kΩ` với `VCC_SENSOR = 5.07V`) được đọc qua chân ADC `D34` rồi quy đổi sang giá trị **PPM**. Khi vượt ngưỡng `odorThreshold` hoặc `fireThreshold` (có thể chỉnh trực tiếp từ Dashboard), hệ thống phát âm thanh cảnh báo và cập nhật trạng thái lên Node-RED.

---

## 5. Sơ đồ nguyên lý & Lưu đồ thuật toán

### Sơ đồ nguyên lý

<p align="center">
  <img src="images/sodonguyenly.png" width="100%">
</p>

### Lưu đồ thuật toán

<p align="center">
  <img src="images/luudo.png" width="50%">
</p>

- **Luồng mở nắp tự động:** Vẫy tay (≤ 7 cm) → Quay Servo mở nắp → Phát âm thanh mở nắp → Chờ ≥ 3s & hết vật cản → Quay Servo đóng nắp → Phát âm thanh đóng nắp → Đo & gửi % rác.
- **Luồng giám sát định kỳ (mỗi 3 giây):** Kiểm tra nắp đang đóng → Đo % rác & MQ-135 → Đóng gói JSON gửi lên topic `thung_rac/status` → Node-RED cập nhật Dashboard & ghi file CSV.
- **Luồng điều khiển từ xa:** Node-RED gửi lệnh lên topic `thung_rac/cmd` (`OPEN`, `CLOSE`, `CHECK`, `MUTE`, `UNMUTE`, `AUTO_ON`, `AUTO_OFF`, `VOL:<0-100>`, `ODOR:<val>`, `FIRE:<val>`) → ESP32 thực thi và phản hồi trạng thái mới.

---

## 6. Bảng đấu nối chân linh kiện (Pin Diagram)

Toàn bộ các chân tín hiệu được bố trí gọn ở dãy bên trái của bo mạch **ESP32 DevKit V1**:

| Linh kiện | Chân trên linh kiện | Chân ESP32 / Nguồn | Ghi chú |
| :--- | :--- | :--- | :--- |
| **Servo MG996R (360°)** | Tín hiệu (Cam) | `D13` (GPIO13) | Xung PWM (`STOP=1500us`, `OPEN=2000us`, `CLOSE=1000us`) |
| | VCC (Đỏ) / GND (Nâu) | `5V` / `GND` | Nguồn chung từ MB102 |
| **Nút bấm cơ** | Chân 1 | `D12` (GPIO12) | Sử dụng `INPUT_PULLUP` nội |
| | Chân 2 | `GND` | Nối đất |
| **HC-SR04 (Phía trước - mở nắp)** | `TRIG` | `D14` (GPIO14) | Phát xung siêu âm |
| | `ECHO` | `D27` (GPIO27) | Nhận xung phản hồi |
| | `VCC` / `GND` | `5V` / `GND` | Nguồn chung |
| **HC-SR04 (Dưới nắp - đo % rác)** | `TRIG` | `D26` (GPIO26) | Phát xung siêu âm |
| | `ECHO` | `D35` (GPIO35) | Chân chỉ đọc (Input-only) |
| | `VCC` / `GND` | `5V` / `GND` | Nguồn chung |
| **Mạch I2S MAX98357A** | `LRC` | `D32` (GPIO32) | Word Select / LRCLK |
| | `BCLK` | `D33` (GPIO33) | Bit Clock |
| | `DIN` | `D25` (GPIO25) | Data Input |
| | `VIN` / `GND` | `5V` / `GND` | Nguồn chung |
| **Cảm biến khí MQ-135** | `AO` | `D34` (GPIO34) | Qua cầu phân áp 50%: `AO` → `9.68kΩ` → `D34` → `9.68kΩ` → `GND` |
| | `VCC` / `GND` | `5V` (5.07V) / `GND` | `ENABLE_MQ135 = true`, `R1_DIV = R2_DIV = 9680.0`, `VCC_SENSOR = 5.07` |

---

## 7. Cấu hình MQTT Topics

| Topic | Chiều truyền | QoS | Nội dung |
| :--- | :--- | :---: | :--- |
| `thung_rac/status` | ESP32 → Node-RED | `0` | JSON chứa `lid`, `manual_hold`, `auto_mode`, `percent`, `sound`, `volume`, `gas`, `gas_ppm`, `gas_status`, `odor_th`, `fire_th` |
| `thung_rac/online` | ESP32 → EMQX → Node-RED | `1` *(Retain)* | Trạng thái `ONLINE` / `OFFLINE` (sử dụng Last Will and Testament - LWT) |
| `thung_rac/cmd` | Node-RED → ESP32 | `0` | Các lệnh điều khiển từ xa (`OPEN`, `CLOSE`, `CHECK`, `MUTE`, `UNMUTE`, `AUTO_ON`, `AUTO_OFF`, `VOL:xx`, `ODOR:xx`, `FIRE:xx`) |

---

## 8. Cấu hình Node-RED

<p align="center">
  <img src="images/Node_RED.png" width="100%">
</p>

---

## 9. Kết quả thực hiện

### Mô hình phần cứng

<p align="center">
  <img src="images/20261221_121111.jpg" width="24%">
  <img src="images/20261221_121037.jpg" width="24%">
  <img src="images/20261221_121002.jpg" width="24%">
  <img src="images/20261221_121019.jpg" width="24%">
</p>

### Giao diện Node-RED Dashboard

<p align="center">
  <img src="images/Node_REDui.png" width="100%">
</p>

---

## 10. Kết luận

- Đã xây dựng thành công mô hình **Thùng rác thông minh IoT** sử dụng ESP32 DevKit V1 kết nối EMQX Cloud (TLS/SSL) và Node-RED Dashboard.
- Hệ thống đáp ứng đầy đủ các tính năng: tự động đóng/mở không chạm, giám sát % rác theo thời gian thực, phát âm thanh tiếng Việt qua I2S MAX98357A, đo và quy đổi PPM cho MQ-135 với cầu phân áp 2 × `9.68kΩ` an toàn & tuyến tính, điều khiển/cài đặt từ xa (Auto/Manual, Loa, Âm lượng, Ngưỡng cảnh báo), giám sát trạng thái kết nối LWT và xuất log CSV phục vụ thống kê.

🎥 **Video demo:** https://drive.google.com/file/d/1EWdL1S9-Awi0AXzKsullQIWizM5TLwzC/view?usp=sharing

---

## 11. Tài liệu tham khảo

### Tài liệu phần cứng & Datasheet
1. Espressif Systems, *ESP32 Technical Reference Manual & Datasheet* — [docs.espressif.com](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/)
2. Winsen Electronics, *MQ-135 Air Quality Gas Sensor Datasheet* — thông số cảm biến và đường đặc tính quy đổi nồng độ khí PPM.
3. Analog Devices (Maxim Integrated), *MAX98357A/MAX98357B Tiny, Low-Cost, PCM Class D Amplifier Datasheet* — giao tiếp âm thanh số I2S.
4. Cytron / ElecFreaks, *HC-SR04 Ultrasonic Distance Sensor User's Manual*.

### Dự án tham khảo
5. Hackaday.io, *Smart Trash Bin* — [hackaday.io/project/160066-smart-trash-bin](https://hackaday.io/project/160066-smart-trash-bin)