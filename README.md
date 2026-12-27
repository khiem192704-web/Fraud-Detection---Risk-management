# EPFD-RAS — Hệ Thống Phát Hiện Gian Lận & Quản Trị Rủi Ro Thanh Toán Điện Tử

> **Kiến Trúc Lai C++17 Hiệu Năng Cao • Native ML Predictor • Qt6 Neon Cyber-Fintech SOC**  
> Hệ thống mô phỏng phát hiện gian lận thanh toán thời gian thực, kết hợp bộ luật tất định (Rule Engine), suy luận Hồi quy Logistic thuần C++ (`NativeMLPredictor`), vòng lặp tự động tái huấn luyện Python (`scikit-learn`), và giao diện quản trị SOC trực quan bằng **Qt6 Widgets**.

*Dự án PBL2 — Thiết kế và phát triển bởi Hoàng và Khiêm.*

---

## ✨ Điểm Nổi Bật Của Phiên Bản Mới

- **Giao Diện Desktop Qt6 Hiện Đại (Neon Cyber-Fintech SOC)**: Thiết kế tối ưu cho điều phối viên SOC với 5 phân hệ quản trị, hỗ trợ chuyển đổi song ngữ **VI / EN**, tìm kiếm nhanh (`Ctrl + K`), và hộp thoại **Demo Kịch Bản** trực quan.
- **Động Cơ Luật Kết Hợp Học Máy (Hybrid Risk Engine)**:
  - **4 Luật Gian Lận (`IFraudRule` — Strategy Pattern)**: `VelocityRule` (cửa sổ trượt 60s), `HighAmountRule` (ngưỡng đột biến `$3,000` hoặc `3x` trung bình), `BlacklistRule` (IP / số thẻ / tài khoản), và `DeviceRiskRule` (máy ảo / thiết bị root).
  - **Suy Luận ML Thuần C++ (`NativeMLPredictor`)**: Tính xác suất gian lận qua hàm Sigmoid trên 4 đặc trưng (`amount`, `velocity_count`, `geo_distance_km` theo công thức Haversine, `is_device_risk`) với trọng số nạp từ `data/model_weights.json`.
  - **Tổng Hợp Điểm Rủi Ro & Phân Luồng (`RiskEngine` & `DecisionEngine`)**: Kết hợp điểm từ Rule (`50%`), ML (`40%`), và Hồ sơ khách hàng (`10%`) thành thang điểm `0–100` để ra quyết định `APPROVE` / `REVIEW` / `CHALLENGE` / `BLOCK`.
- **Tự Động Tái Huấn Luyện ML (Auto-Retrain Pipeline)**:
  - Khi chạy Demo kịch bản, nạp/rút tiền, xử lý Review Queue, hoặc khi `data/transactions.csv` thay đổi (`QFileSystemWatcher`), `MainWindow::triggerTrainModel` tự động chạy ngầm `python/train_model.py` qua `QProcess`.
  - Script Python huấn luyện `LogisticRegression` (đối chiếu với `RandomForestClassifier`), tối ưu ngưỡng phân loại (`optimal_threshold`), xuất `data/model_weights.json` và tự động nạp lại vào C++ Core mà không cần khởi động lại ứng dụng.
- **Quản Lý Hàng Đợi Ưu Tiên & Dữ Liệu Thực Tế**: Sử dụng `PriorityQueue<RiskAssessment>` (Max-Heap) để điều tra viên xử lý các giao dịch rủi ro cao trước, hỗ trợ ghi đè phê duyệt hoặc xác nhận gian lận kèm đóng băng toàn bộ tài khoản liên quan.

---

## 🖼️ Giao Diện Ứng Dụng Desktop (`epfd_gui.exe`)

### 1. Cổng Xác Thực Bảo Mật (`LoginDialog`)
Xác thực tài khoản quản trị viên SOC qua `AuthService` (`data/admin.txt`, tài khoản mặc định: `admin` / `admin123`), hỗ trợ chuyển đổi ngôn ngữ `VI / EN` ngay tại màn hình đăng nhập.

![Cổng xác thực LoginDialog](docs/images/01_login.png)

### 2. Tổng Quan Hệ Thống (Dashboard)
Hiển thị luồng xử lý 3 bước, các thẻ KPI kèm Sparkline, biểu đồ xu hướng giao dịch thời gian thực (*Live Oscillation*), phân bố quyết định, cảnh báo ưu tiên, trạng thái 4 luật gian lận và `NativeMLPredictor`.

![Màn hình Tổng quan Dashboard](docs/images/02_dashboard.png)

### 3. Quản Lý Giao Dịch, Khách Hàng & Tài Khoản
Quản lý danh sách khách hàng (`CustomerDAL` — `data/customers.txt`) và tài khoản liên kết (`AccountDAL` — `data/accounts.txt`): thêm khách hàng, mở tài khoản, xác thực KYC, đổi hạng rủi ro, nạp/rút tiền và đóng băng/mở băng tài khoản.

![Quản lý Khách hàng và Tài khoản](docs/images/03_customers.png)

### 4. Động Cơ Rủi Ro & Hàng Đợi Ưu Tiên (Review Queue)
Hiển thị các giao dịch cần rà soát theo thứ tự điểm rủi ro giảm dần (`PriorityQueue<RiskAssessment>`), xem chi tiết phân rã điểm Rule / ML / Profile, ghi đè phê duyệt hoặc xác nhận gian lận để đóng băng tài khoản.

![Động cơ rủi ro và Hàng đợi ưu tiên](docs/images/04_risk_engine.png)

### 5. Quản Lý Danh Sách Đen & Tham Số Luật
Thêm/xóa IP độc hại, số thẻ, Account ID đồng bộ trực tiếp với `BlacklistRule` & `data/blacklist.txt`, đồng thời cho phép tinh chỉnh tham số của `VelocityRule`, `HighAmountRule` và trọng số `RiskPolicy`.

![Quản lý Danh sách đen và Luật gian lận](docs/images/05_blacklist.png)

### 6. Mô Hình Học Máy & Dữ Liệu (`NativeMLPredictor`)
Theo dõi thống kê tập dữ liệu `data/transactions.csv`, công thức Sigmoid & Risk Fusion, trọng số 4 đặc trưng đang hoạt động, công cụ mô phỏng rủi ro **What-If Sandbox**, và nút tái huấn luyện `train_model.py`.

![Mô hình Học máy và Dữ liệu](docs/images/06_ml_data.png)

---

## 🏗️ Kiến Trúc & Luồng Xử Lý

```mermaid
graph TD
    A[Giao Dịch / Demo Kịch Bản] --> B[FeatureExtractor]
    B -->|4 Đặc Trưng| C[4 Luật Gian Lận: Velocity, HighAmount, Blacklist, DeviceRisk]
    B -->|4 Đặc Trưng| D[NativeMLPredictor: Sigmoid + model_weights.json]
    C -->|Rule Score 50%| E[RiskEngine]
    D -->|ML Score 40%| E
    A -->|Customer Profile 10%| E
    E -->|Risk Score 0-100| F[DecisionEngine]
    F -->|APPROVE / REVIEW / CHALLENGE / BLOCK| G[Lưu CSV & Cập Nhật UI]
    F -->|REVIEW / BLOCK| H[PriorityQueue Hàng Đợi Điều Tra]
    G -->|QFileSystemWatcher / QProcess| I[python/train_model.py]
    I -->|Cập Nhật Trọng Số| D
```

---

## 📁 Cấu Trúc Thư Mục Chính

```text
Fraud-Detection---Risk-management/
├── CMakeLists.txt              # Cấu hình build CMake (epfd_core, epfd_app, epfd_tests, epfd_gui)
├── Makefile                    # Cấu hình build nhanh bằng mingw32-make (Console & Tests)
├── data/                       # Dữ liệu runtime (transactions.csv, model_weights.json, blacklist.txt, ...)
├── docs/images/                # Ảnh chụp giao diện GUI dùng cho tài liệu
├── include/
│   ├── core/                   # Models (Transaction, Account, Customer, RiskAssessment, ...)
│   ├── dal/ & bll/             # Data Access Layer & Business Logic Layer
│   ├── engine/                 # RiskEngine, DecisionEngine, FeatureExtractor, NativeMLPredictor, Rules
│   └── ui/                     # MainWindow, LoginDialog, BackendBridge, NeonTheme, I18n, ConsoleUI
├── python/
│   └── train_model.py          # Huấn luyện LogisticRegression / RandomForest & xuất model_weights.json
├── resources/                  # Qt resources & stylesheet neon_dark.qss
├── sources/                    # Mã nguồn hiện thực C++ (.cpp)
└── tests/                      # Bộ kiểm thử đơn vị (test_rules_step_by_step.cpp)
```

---

## ⚡ Hướng Dẫn Cài Đặt & Chạy Dự Án

### Yêu Cầu Môi Trường
- **C++17**: GCC / MinGW-w64 (`g++` hỗ trợ C++17)
- **Build System**: `CMake` 3.15+ (hoặc `mingw32-make` cho bản Console)
- **Qt6** *(cho bản GUI)*: Qt 6 (`Widgets`, `Core`, `Gui`)
- **Python 3.8+** *(cho huấn luyện ML)*: `pandas`, `scikit-learn`, `numpy`

### Cách 1: Build & Chạy Bằng CMake (Đầy Đủ GUI + Console + Tests)

```powershell
# 1. Clone repository
git clone https://github.com/Hoanglovecode/Electronic-Payment-Fraud-Detection---Risk-management.git
cd Electronic-Payment-Fraud-Detection---Risk-management

# 2. Cấu hình CMake (trỏ CMAKE_PREFIX_PATH tới thư mục Qt6 MinGW của bạn nếu build GUI)
cmake -B build_gui -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/mingw_64"

# 3. Biên dịch toàn bộ các target
cmake --build build_gui

# 4. Chạy ứng dụng Desktop GUI
.\build_gui\epfd_gui.exe

# Hoặc chạy ứng dụng Console
.\build_gui\epfd_app.exe

# Hoặc chạy kiểm thử
.\build_gui\epfd_tests.exe
```

### Cách 2: Build Nhanh Bản Console Bằng `mingw32-make`

```powershell
mingw32-make build
mingw32-make run
mingw32-make test
```

### Huấn Luyện Mô Hình ML Thủ Công (Tùy Chọn)

```powershell
python python/train_model.py
```
Lệnh trên đọc `data/transactions.csv`, đánh giá mô hình và xuất trọng số mới nhất ra `data/model_weights.json`.
