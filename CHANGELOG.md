# Changelog

Tất cả những thay đổi nổi bật của dự án **WazeHUD CYD** sẽ được lưu lại tại tài liệu này theo quy chuẩn [Semantic Versioning](https://semver.org/).

## [Unreleased]

- **Removed** the on-screen mirror (`LẬT`) button. A touch anywhere on the screen now toggles the mirror flip.
- **Fixed** a mutex deadlock in the touch-triggered mirror flip.
- **Changed** the turn icon to 96x96 px, drawn into an ARGB8888 canvas with alpha.
- **Reduced** redundant screen redraws.
- **Fixed** session and link-loss handling.
- **Disabled** the WiFi WebSocket transport at compile time (`ENABLE_WIFI_TRANSPORT`, default 0). Bluetooth SPP is the supported transport.
- **Fixed** the CI release workflow. Pushes to `main` now build workflow artifacts only. GitHub Releases are created only for `v*` tags, and the old-release cleanup step is removed.

---

## [v1.5.1] - 2026-10-12

### 🛠️ Sửa lỗi Phần cứng Cảm ứng & Hoàn thiện Giao diện (Touch Controller Fix & UI Polish)
- **Khắc phục Triệt để Cảm ứng Màn hình ESP32 CYD 2.8" (G205 Resistive Touch XPT2046)**:
  - **Cô lập Bus SPI (HSPI vs VSPI)**: Tách màn hình TFT chạy độc lập trên **HSPI** (`-DUSE_HSPI_PORT=1`), giải phóng hoàn toàn bus **VSPI** (`CLK=25, MISO=39, MOSI=32, CS=33`) cho chip cảm ứng XPT2046, loại bỏ triệt để xung đột bus phần cứng khiến cảm ứng bị đóng băng.
  - **Gỡ bỏ Xung đột CS Pin 33**: Loại bỏ `-DTOUCH_CS` khỏi cấu hình nội bộ của `TFT_eSPI` để trao toàn quyền điều khiển cho thư viện chuyên dụng `PaulStoffregen/XPT2046_Touchscreen`.
  - **Chống Treo Ngắt IRQ (GPIO 36)**: Chuyển driver cảm ứng sang chế độ Polling trực tiếp qua SPI bus (áp lực $Z > 150$), loại bỏ hiện tượng treo ngắt chân `SENSOR_VP` (GPIO 36) do nhiễu sóng khi kích hoạt Bluetooth Classic.
  - **Ánh xạ Tọa độ Đảo chiều Khi Lật HUD**: Tự động đảo trục X tọa độ cảm ứng khi chuyển sang chế độ lật gương hắt kính lái (Mirror Mode) để chạm đúng vị trí nút bấm trên kính.
  - **Tích hợp Nhật ký Cảm ứng Thời gian thực**: In chi tiết tọa độ raw và lực nhấn qua cổng Serial Monitor (115200 baud) giúp kiểm tra phần cứng nhanh chóng.
- **Tinh chỉnh Bố cục Footer Chân Màn hình (Split Footer)**:
  - Tách thông tin chuyến đi ở góc dưới bên phải (`s_lbl_eta_info`) thành 2 dòng riêng biệt: Giờ đến dự kiến (ETA) ở dòng 1 và Quãng đường còn lại ở dòng 2 (vd: `14:30\nCòn 5.2 km`), không còn bị dồn chữ hay tràn khung.
  - Tối ưu khoảng đệm viền thanh footer (`pad = 0`), hiển thị thông tin rõ ràng và dễ nhìn từ ghế lái.

---

## [v1.5.0] - 2026-09-19

### 🚀 Giao diện Hoàn thiện & Đồng bộ Trải nghiệm Thực tế (Final HUD UI & Experience)
- **Chuẩn hóa Giao diện Dashboard Thực tế (Final Showcase)**:
  - Bố cục Dashboard sắc nét, độ tương phản cao, cân đối hoàn hảo trên màn hình LCD 2.8" (320 × 240).
  - Thanh Alert Bar đỉnh màu đỏ nổi bật hiển thị cảnh báo thời gian thực kèm cự ly mét chính xác (`CAM ĐÈN ĐỎ (270 m)`), tích hợp nút cảm ứng chuyển chế độ `LẬT` / `HUD`.
  - Bộ mũi tên chỉ hướng Cyan bo cong mềm mại theo phong cách Waze Mod: rẽ trái/phải, rẽ nhánh, vòng xuyến bùng binh và quay đầu U-Turn chuẩn chữ U ngược có mũi tên chỉ xuống.
  - Cụm tốc độ trung tâm với font Montserrat 48 cực lớn, tự đổi màu đỏ rực khi vượt tốc độ cho phép.
  - Tích hợp đồng hồ thời gian thực tính toán tự động từ telemetry chuyến đi của Waze.
- **Biển báo Giới hạn Tốc độ Thường trực (Permanent Speed Limit Sign with Fallback Memory)**:
  - Giữ cố định biển báo tròn viền đỏ nền trắng số đen theo quy chuẩn giao thông Việt Nam, loại bỏ hoàn toàn hiện tượng biển báo bị ẩn hay chớp tắt khi xe dừng đèn đỏ hoặc khi Waze gửi `lim = 0`.
  - Tự động ghi nhớ và duy trì giá trị tốc độ giới hạn hợp lệ gần nhất (hoặc mặc định 60 km/h).
- **Tăng kích thước Biểu tượng Cảnh báo & Sắp xếp Trực quan**:
  - Tăng kích thước Icon cảnh báo lên 1.5 lần (38 × 38 px) hiển thị sắc nét chi tiết Camera và cột đèn tín hiệu (Đỏ - Vàng - Xanh).
  - Căn chỉnh nhãn khoảng cách mét/km nằm ngay ngắn phía dưới icon, triệt tiêu hoàn toàn hiện tượng đè chữ.
- **Cơ chế Lật gương Hắt kính Chuẩn xác (Horizontal Windshield Mirror Flip)**:
  - Điều khiển trực tiếp thanh ghi LCD MADCTL phần cứng để lật gương chiều ngang (Horizontal Flip / Mirror) theo trục X. Khi đặt màn hình ngửa trên taplo, hình ảnh phản chiếu lên kính lái xe hơi (HUD hắt kính) sẽ hiển thị đúng chiều chữ và hướng rẽ.
  - Hỗ trợ chuyển đổi kép: Chạm nút `LẬT` trên màn hình cảm ứng hoặc bấm nút bấm vật lý `BOOT` (GPIO 0) trên board CYD.

---

## [v1.3.1] - 2026-09-15

### 🚀 Bê nguyên giao diện & cơ chế HUD từ bản tham khảo
- **Bộ mũi tên chỉ hướng Vector Waze (Thân dày, bo cong chuẩn)**:
  - Loại bỏ hoàn toàn các ký tự text thô `<, >, U`.
  - Triển khai bộ vẽ vector động bằng LVGL Canvas: Mũi tên đi thẳng nhọn dày, rẽ trái/phải uốn vuông góc 90°, rẽ chếch 45°, **quay đầu U-Turn chuẩn chữ U ngược có mũi tên chỉ xuống**, vòng xuyến bùng binh bo cong chuẩn.
- **Biểu tượng đồ họa Cảnh báo & Camera (Alert Canvas Graphic)**:
  - Vẽ trực tiếp hình ảnh Camera giao thông (Cyan Box + Lens tròn) kết hợp trụ đèn tín hiệu giao thông (Đỏ - Vàng - Xanh) cho Camera phạt nguội/đèn đỏ.
  - Biển tam giác vàng cảnh báo nguy hiểm/tai nạn, biển đỏ xe ô tô kẹt xe, biển tròn cấm vượt 2 xe.
- **Khắc phục triệt để cơ chế Lật màn hình HUD (Hardware + Touch)**:
  - **Nút bấm vật lý (Hardware BOOT button - GPIO 0)**: Bấm trực tiếp nút BOOT trên bo mạch CYD để chuyển đổi qua lại giữa màn hình thường và màn hình hắt kính (Windshield Mirror HUD) tức thì mà không cần chạm màn hình (học hỏi từ firmware mẫu).
  - **Cảm ứng thông minh**: Hỗ trợ chạm vào bất kỳ vị trí nào trên thanh tiêu đề trên cùng để lật màn hình, không bị trượt khi thao tác lái xe.

---

## [v1.3.0] - 2026-09-14

### 🐛 Sửa lỗi & Hoàn thiện (Fixes & Improvements)
- **Khắc phục triệt để lỗi ô vuông rỗng `[]`**:
  - Thay thế toàn bộ ký tự emoji Unicode chưa có trong font bằng nhãn text thuần Việt (`LẬT HUD`, `CAM ĐÈN ĐỎ`, `WazeHUD Connected`).
- **Sửa icon chỉ hướng quay đầu (U-Turn)**:
  - Loại bỏ ký hiệu 2 mũi tên xoay tròn `LV_SYMBOL_REFRESH`, thay bằng biểu tượng chữ `U` uốn ngược chuẩn Waze.
- **Sửa nút cảm ứng LẬT HUD góc trên bên phải**:
  - Hiệu chỉnh lại ma trận cảm ứng XPT2046 `setTouch({260, 3600, 350, 3450, 1})` cho board CYD 2.8" chiều ngang, bổ sung nhận diện chạm góc trên bên phải (`x >= 230, y <= 45`) đảm bảo bấm là ăn 100%.
- **Sửa tràn chữ & đè chữ ở hàng cảnh báo và card cảnh báo**:
  - Hàng trên: Rút gọn text cảnh báo vừa khít không đè nút HUD: `CAM ĐÈN ĐỎ (270 m)`.
  - Khung cảnh báo bên phải: Bố cục lại thành 2 dòng rõ ràng (Loại cảnh báo màu Cyan ở trên, Khoảng cách mét màu Vàng ở dưới), không còn bị đè chữ.
- **Tận dụng khoảng trắng giữa màn hình**:
  - Bổ sung **Đồng hồ thời gian thực** (Giờ hiện tại tính toán tự động từ Waze Telemetry) ngay dưới tốc độ và biển báo 60.
- **Thiết kế lại Footer chân màn hình (Split Footer)**:
  - Chia đôi 2 bên: Bên trái là tên đường hiện tại (`Phạm Hùng`), bên phải là thông tin chuyến đi (`21:04 • Còn 13 km`).
  - Co font nhỏ gọn 16px và nâng cao vị trí, không còn bị ngàm kẹp của đế giữ che mất.

---

## [v1.2.0] - 2026-09-14

### ✨ Tính năng mới (Added)
- **Nút chuyển đổi HUD góc phải trên Top Bar (`[ 🔄 HUD ]`)**:
  - Tách riêng chức năng lật gương thành nút bấm cảm ứng chuyên dụng trên thanh Alert Bar.
  - Chống chạm nhầm khi người dùng cầm nắm, lau màn hình hoặc căn chỉnh chân đế.
  - Tích hợp driver cảm ứng map tọa độ chạm chính xác vào hệ thống Event của LVGL.

### 🎨 Cải tiến giao diện (Changed)
- **Hàng 1 (Top Bar - 32px)**:
  - Tự động đổi sang nền đỏ tươi (`#D32F2F`) chữ trắng khi có cảnh báo khẩn cấp: `⚠ CAMERA ĐÈN ĐỎ (cách 100 m)`.
  - Giữ nền tối mờ tinh tế khi không có cảnh báo (`WazeHUD • Đã kết nối`).
- **Hàng 2 (Middle Dashboard - 164px) - Bố cục 3 cột cân đối**:
  - Cột trái: Mũi tên uốn lượn chỉ hướng (rẽ trái, phải, đi thẳng, quay đầu) + cự ly `dst` to rõ màu vàng + tên đường rẽ nhánh `st2`.
  - Cột giữa: Tốc độ xe màu trắng cực đại (tự chuyển đỏ khi quá tốc độ) + biển tròn báo giới hạn tốc độ viền đỏ nền trắng số đen.
  - Cột phải: Card cảnh báo chính (Camera / CSGT) nổi bật + 2 vòng tròn hiển thị cảnh báo phụ sắp tới (`alrs`).
- **Hàng 3 (Footer hành trình - 44px)**:
  - Tên đường hiện tại chữ trắng nền đen tuyền: `📍 Nguyễn Chí Thanh`.
  - Giờ đến nơi (ETA) và số km còn lại: `18:04 • Còn 7.0 km`.
  - Căn lề đẩy lên cao để không bị ngàm kẹp của đế đỡ trên xe che khuất.

---

## [v1.1.0] - 2026-09-14

### ✨ Tính năng mới (Added)
- **Chạm lật gương (Mirror Flip / Windshield HUD)**:
  - Cho phép người dùng chạm nhẹ vào bất kỳ vị trí nào trên màn hình để chuyển đổi qua lại giữa chế độ **Nhìn thẳng (Direct View)** và **Lật gương phản chiếu kính lái (Windshield Mirror)**.
  - Tối ưu bắt tín hiệu ngắt cứng phần cứng qua chân `PIN_TOUCH_IRQ (GPIO 36)` kết hợp đọc thô `getTouchRaw()`, siêu nhạy với cảm ứng điện trở XPT2046.
- **Quản lý phiên bản và lưu trữ file nhị phân (Binary Releases Archive)**:
  - Lưu trữ cố định các bản factory image tại thư mục `bin/` theo format: `wazehud_cyd_vX.Y.Z_factory_0x0.bin`.
- **Tự động hóa CI/CD**:
  - Thiết lập GitHub Actions tự động biên dịch, sinh file factory all-in-one và tự dọn dẹp chỉ giữ lại 3 releases mới nhất.

### 🎨 Cải tiến giao diện (Changed)
- **Thiết kế lại toàn bộ giao diện màn hình ngang 320x240 theo phong cách Dashboard xe hơi hiện đại**:
  - Loại bỏ khối Alert Bar màu đỏ choán chỗ ban đầu, chuyển sang nền đen tuyền (`#000000`) tối giản.
  - Tốc độ xe to rõ, tự đổi màu đỏ rực khi quá tốc độ.
  - Biển hạn chế tốc độ tròn viền đỏ nền trắng chuẩn giao thông Việt Nam.
  - Cụm cảnh báo chính (Camera / CSGT) màu Cyan kèm cự ly mét.
  - Cụm cảnh báo phụ tiếp theo (`alrs`) hiển thị 2 biển báo kèm khoảng cách dạng widget tròn thu nhỏ.
  - Tên đường hiển thị màu vàng ánh kim (`#FFD54F`), hỗ trợ font tiếng Việt không nén, tự động cuộn chữ mượt mà.

---

## [v1.0.0] - 2026-09-11

### ✨ Khởi tạo ban đầu (Initial Release)
- Thiết lập kiến trúc FreeRTOS 2-Core chạy song song tác vụ Render (Core 1) và Giao thức/Mạng (Core 0).
- Hỗ trợ giao thức **HLP/1 (HUD Link Protocol)** nhận dữ liệu từ **Waze Mod** ([wazemod.io.vn](https://wazemod.io.vn/)).
- Hỗ trợ Bluetooth Classic SPP (`WazeHUD`) và WiFi WebSocket (`ws://<ip>:8765/hlp`).
- Cấu hình driver ST7789 cho board CYD bản 2 cổng USB (Type-C + Micro-USB).
- Xuất bản file nạp tích hợp `wazehud_cyd_factory_all_in_one_0x0.bin` (nạp ở offset `0x0`).
