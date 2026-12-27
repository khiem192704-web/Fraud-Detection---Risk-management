# EPFD-RAS — Hệ Thống Phát Hiện Gian Lận & Quản Trị Rủi Ro Thanh Toán Điện Tử

> **Kiến Trúc Lai C++17 Hiệu Năng Cao • Native ML Predictor • Qt6 Neon Cyber-Fintech SOC**  
> Hệ thống mô phỏng phát hiện gian lận thanh toán thời gian thực, kết hợp bộ luật tất định (Rule Engine), suy luận Hồi quy Logistic thuần C++ (`NativeMLPredictor`), vòng lặp tự động tái huấn luyện Python (`scikit-learn`), và giao diện quản trị SOC trực quan bằng **Qt6 Widgets**.

*Dự án PBL2 — Thiết kế và phát triển bởi Hoàng và Khiêm.*

---

## ✨ Điểm Nổi Bật

- **Giao Diện Desktop Qt6 Hiện Đại (Neon Cyber-Fintech SOC)**: Thiết kế tối ưu cho điều phối viên SOC với 5 phân hệ quản trị, hỗ trợ chuyển đổi song ngữ **VI / EN**, tìm kiếm nhanh (`Ctrl + K`), và hộp thoại **Demo Kịch Bản** trực quan.
- **Động Cơ Luật Kết Hợp Học Máy (Hybrid Risk Engine)**:
  - **4 Luật Gian Lận (`IFraudRule` — Strategy Pattern)**: `VelocityRule` (cửa sổ trượt 60s), `HighAmountRule` (ngưỡng đột biến `$3,000` hoặc `3x` trung bình), `BlacklistRule` (IP / số thẻ / tài khoản), và `DeviceRiskRule` (máy ảo / thiết bị root).
  - **Suy Luận ML Thuần C++ (`NativeMLPredictor`)**: Tính xác suất gian lận qua hàm Sigmoid trên 4 đặc trưng (`amount`, `velocity_count`, `geo_distance_km` theo công thức Haversine, `is_device_risk`) với trọng số nạp từ `data/model_weights.json`.
  - **Tổng Hợp Điểm Rủi Ro & Phân Luồng (`RiskEngine` & `DecisionEngine`)**: Kết hợp điểm từ Rule (`50%`), ML (`40%`), và Hồ sơ khách hàng (`10%`) thành thang điểm `0–100` để ra quyết định `APPROVE` / `REVIEW` / `CHALLENGE` / `BLOCK`.
- **Tự Động Tái Huấn Luyện ML (Auto-Retrain Pipeline)**:
  - Khi chạy Demo kịch bản, nạp/rút tiền, xử lý Review Queue, hoặc khi `data/transactions.csv` thay đổi (`QFileSystemWatcher`), `MainWindow::triggerTrainModel` tự động chạy ngầm `python/train_model.py` qua `QProcess`.
  - Script Python huấn luyện `LogisticRegression` (đối chiếu với `RandomForestClassifier`), tối ưu ngưỡng phân loại (`optimal_threshold`), xuất `data/model_weights.json` và tự động nạp lại vào C++ Core mà không cần khởi động lại ứng dụng.
- **Cấu Trúc Dữ Liệu Tự Cài Đặt (Custom DSA)**: Tự hiện thực `Deque<T>` (Circular Buffer cho sliding window) và `PriorityQueue<T>` (Max-Heap cho hàng đợi thẩm định rủi ro).

---

## 🏗️ 1. Kiến Trúc Phân Tầng, Custom DSA & Design Patterns

Hệ thống được tổ chức theo mô hình **4 tầng tách biệt** (`UI -> BLL -> Core Engine -> DAL`), kết hợp lớp cầu nối `BackendBridge.h` để đồng bộ trực tiếp giữa lõi C++17 (`epfd_core`) và giao diện Qt6 (`epfd_gui`):

```mermaid
flowchart TB
    subgraph UI["Tầng Giao Diện (Presentation Layer)"]
        GUI["Qt6 Desktop GUI (MainWindow, LoginDialog)"]
        CLI["Console Showcase (ConsoleUI)"]
        BRIDGE["BackendBridge (GuiAppState & QFileSystemWatcher)"]
    end

    subgraph BLL["Tầng Nghiệp Vụ (Business Logic Layer)"]
        TXSVC["TransactionService"]
        AUTH["AuthService"]
        PQ["PriorityQueue&lt;RiskAssessment&gt; (Max-Heap)"]
    end

    subgraph ENGINE["Tầng Động Cơ Rủi Ro (Core Risk & ML Engine)"]
        FE["FeatureExtractor (Deque 60s + Haversine)"]
        RULES["4 Luật IFraudRule (Velocity, HighAmount, Blacklist, DeviceRisk)"]
        ML["NativeMLPredictor (Sigmoid C++17)"]
        RISK["RiskEngine (0.5·Rule + 0.4·ML + 0.1·Profile)"]
        DEC["DecisionEngine (Emergency Block + DecisionPolicy)"]
    end

    subgraph DAL["Tầng Truy Cập Dữ Liệu (DAL & Persistence)"]
        ADAL["AccountDAL (data/accounts.txt)"]
        CDAL["CustomerDAL (data/customers.txt)"]
        TDAL["TransactionDAL (data/transactions.csv)"]
        FILES["data/blacklist.txt • data/admin.txt • data/model_weights.json"]
    end

    GUI --> BRIDGE --> TXSVC
    GUI --> BRIDGE --> AUTH
    CLI --> TXSVC
    TXSVC --> RISK
    TXSVC --> DEC
    TXSVC --> PQ
    RISK --> FE
    RISK --> RULES
    RISK --> ML
    TXSVC --> ADAL
    TXSVC --> CDAL
    BRIDGE --> TDAL
    RULES --> FILES
    ML --> FILES
```

### Cấu Trúc Dữ Liệu & Mẫu Thiết Kế Trọng Tâm

| Thành Phần | Vị Trí Trong Mã Nguồn | Vai Trò Kỹ Thuật |
| :--- | :--- | :--- |
| **`Deque<T>` (Circular Buffer)** | `include/DSA/Deque.h` | Quản lý cửa sổ trượt thời gian 60 giây trong `VelocityRule` và `FeatureExtractor` với thao tác `pop_front()` / `push_back()` đạt $O(1)$ khấu hao. |
| **`PriorityQueue<T>` (Max-Heap)** | `include/DSA/priorityqueue.h` | Lưu trữ các `RiskAssessment` bị tạm giữ (`CHALLENGE` / `REVIEW` / `BLOCK`) trong `TransactionService`, ưu tiên điều tra viên xử lý giao dịch có điểm rủi ro cao nhất trước ($O(\log N)$). |
| **`std::unordered_map`** | `include/engine/rules/BlacklistRule.h` | Lưu bảng băm IP độc hại và số thẻ / Account ID bị chặn đọc từ `data/blacklist.txt`, kiểm tra tức thời $O(1)$. |
| **Strategy Pattern (`IFraudRule`)** | `include/engine/rules/IFraudRule.h` | Đa hình hóa bộ luật kiểm tra gian lận (`VelocityRule`, `HighAmountRule`, `BlacklistRule`, `DeviceRiskRule`), cho phép bật/tắt hoặc đăng ký thêm luật mới vào `RiskEngine` mà không sửa lõi chấm điểm. |
| **Bridge / Facade (`GuiAppState`)** | `include/ui/BackendBridge.h` | Cầu nối trung gian giữa `epfd_core` và Qt6 GUI, quản lý nạp/lưu dữ liệu, kịch bản Demo và reload trọng số ML. |

---

## ⚖️ 2. Luồng Xử Lý Giao Dịch & Chấm Điểm Rủi Ro Chi Tiết

Mỗi giao dịch đi vào hệ thống (qua `TransactionService::processTransaction` hoặc `GuiAppState::runDemoScenario`) đều trải qua quy trình thẩm định 5 bước khép kín:

```mermaid
sequenceDiagram
    autonumber
    participant Client as Giao dịch / Demo Kịch bản
    participant BLL as TransactionService
    participant FE as FeatureExtractor
    participant Rules as 4 Luật IFraudRule
    participant ML as NativeMLPredictor
    participant RE as RiskEngine
    participant DE as DecisionEngine

    Client->>BLL: processTransaction(tx)
    BLL->>BLL: Kiểm tra amount > 0, Account ACTIVE, đủ số dư
    alt Không hợp lệ / Đóng băng / Thiếu số dư
        BLL-->>Client: BLOCK ngay lập tức
    else Hợp lệ tiền điều kiện
        BLL->>RE: assessRisk(tx, customer)
        RE->>FE: extract(tx, customer)
        FE-->>RE: [amount, velocity_count, geo_distance_km, is_device_risk]
        par Nhánh Luật Tất Định (50%)
            RE->>Rules: evaluate(tx, customer, out_alert)
            Rules-->>RE: alerts[] + normalized_rule_score (max 100)
        and Nhánh Học Máy C++ (40%)
            RE->>ML: predictScore(features)
            ML-->>RE: P(fraud) * 100 via Sigmoid(bias + w·x)
        end
        RE->>RE: CombinedScore = 0.5·Rule + 0.4·ML + 0.1·Profile
        RE-->>BLL: RiskAssessment (level, alerts, reasons, score)
        BLL->>DE: decide(tx, customer, assessment)
        alt Customer BANNED hoặc có Alert CRITICAL
            DE-->>BLL: Emergency Override -> BLOCK
        else So sánh DecisionPolicy
            DE-->>BLL: APPROVE (<=39.99) | CHALLENGE (<=59.99) | REVIEW (<=79.99) | BLOCK (>=80)
        end
        BLL->>BLL: APPROVE -> trừ tiền & lưu accounts.txt | Ngược lại -> đẩy vào PriorityQueue
    end
```

### Công Thức & Ngưỡng Quyết Định Thực Tế Trong Mã Nguồn

1. **Vector 4 Đặc Trưng Đầu Vào (`FeatureExtractor::extract`)**:
   - `amount`: Giá trị giao dịch (USD).
   - `velocity_count`: Số lượng giao dịch trong cửa sổ trượt `60s` (`Deque<Timestamp>`).
   - `geo_distance_km`: Khoảng cách địa lý (km) tính theo công thức **Haversine** (`Location::distanceTo`) giữa vị trí giao dịch và địa chỉ nhà khách hàng.
   - `is_device_risk`: Giá trị nhị phân (`1.0` nếu máy ảo `is_virtual`, thiết bị bị can thiệp `is_hacker`, hoặc `!is_Safe()`; ngược lại `0.0`).
2. **Điểm Luật (`RiskEngine::assessRisk`)**:
   - `VelocityRule` (`> 5 tx / 60s`): `+30.0` điểm (`HIGH`).
   - `HighAmountRule` (`>= $3,000` hoặc `>= 3x` mức trung bình): `+25.0` điểm.
   - `DeviceRiskRule` (máy ảo / root / jailbreak): `+30.0` điểm (`CRITICAL` nếu là thiết bị hacker).
   - `BlacklistRule` (khớp IP, số thẻ hoặc Account ID trong `data/blacklist.txt`): `+50.0` điểm (`CRITICAL`, mặc định trong `TransactionService`).
   - Tổng điểm luật được giới hạn trần ở mức `100.0`.
3. **Điểm Học Máy (`NativeMLPredictor`)**:
   $$z = \text{bias} + \sum_{i=0}^{3} w_i \cdot x_i, \qquad P(\text{fraud}) = \frac{1}{1 + e^{-z}}, \qquad \text{MLScore} = P(\text{fraud}) \times 100.0$$
4. **Hợp Nhất Điểm Rủi Ro (`RiskPolicy`)**:
   $$\text{CombinedScore} = \text{clamp}\Big(0.5 \times \text{RuleScore} + 0.4 \times \text{MLScore} + 0.1 \times \text{ProfileScore},\ 0,\ 100\Big)$$
5. **Phân Luồng Hành Động (`DecisionEngine::decide`)**:
   - **Phủ quyết khẩn cấp (`checkEmergencyBlock`)**: Nếu khách hàng có hạng `CustomerRiskTier::BANNED` hoặc có ít nhất 1 `FraudAlert` mức `CRITICAL` $\rightarrow$ **`BLOCK`** ngay lập tức.
   - **Theo ngưỡng `DecisionPolicy`**:
     - `0.00 – 39.99`: **`APPROVE`** (chấp thuận, trừ số dư tài khoản và ghi xuống `data/accounts.txt`).
     - `40.00 – 59.99`: **`CHALLENGE`** (yêu cầu xác thực bổ sung OTP, đẩy vào `PriorityQueue`).
     - `60.00 – 79.99`: **`REVIEW`** (tạm giữ chờ điều tra viên thẩm định, đẩy vào `PriorityQueue`).
     - `80.00 – 100.00`: **`BLOCK`** (từ chối giao dịch, đẩy vào `PriorityQueue`).

---

## 🤖 3. Luồng Dữ Liệu & Tự Động Tái Huấn Luyện ML (`Auto-Retrain Loop`)

Hệ thống kết nối chặt chẽ giữa dữ liệu giao dịch thời gian thực trên C++/Qt6 và pipeline huấn luyện Python để trọng số suy luận luôn tự thích nghi khi có giao dịch hoặc nhãn mới:

```mermaid
flowchart LR
    subgraph TRIGGERS["Sự Kiện Kích Hoạt Tự Động (MainWindow.cpp)"]
        T1["Demo Kịch Bản (handleRunDemoScenario)"]
        T2["Nạp / Rút Tiền (Deposit / Withdraw)"]
        T3["Điều Tra Review Queue (Approve / Confirm Fraud)"]
        T4["File CSV Thay Đổi Ngoài (QFileSystemWatcher)"]
        T5["Nút Thủ Công: Train lại Model"]
    end

    CSV[("data/transactions.csv")]
    PROC["MainWindow::triggerTrainModel()<br/>(QProcess + cờ chống đè mlRetrainPending_)"]

    subgraph PY["Pipeline Huấn Luyện Python (python/train_model.py)"]
        P1["DataLoader: Đọc CSV & Chia Train/Val/Test (60/20/20)"]
        P2["Fit LogisticRegression (StandardScaler + balanced) & RandomForest"]
        P3["Tìm optimal_threshold (target_recall = 0.80)"]
        P4["get_unscaled_params(): Quy đổi w_i, bias về hệ quy chiếu gốc"]
    end

    JSON[("data/model_weights.json")]
    RELOAD["state_.reloadMLAndDataset() -> NativeMLPredictor::loadModel()"]
    UI["Cập Nhật Dashboard & Trang ML (Không Cần Restart App)"]

    T1 & T2 & T3 --> CSV
    T1 & T2 & T3 & T4 & T5 --> PROC
    CSV --> P1
    PROC -->|"Chạy ngầm python/train_model.py"| P1
    P1 --> P2 --> P3 --> P4 -->|"ModelExporter.export_json()"| JSON
    JSON -->|"QProcess::finished (exitCode == 0)"| RELOAD --> UI
```

### Điểm Kỹ Thuật Quan Trọng Trong Pipeline ML
- **Hàng đợi chạy nối tiếp an toàn**: Trong `MainWindow::triggerTrainModel`, nếu `mlTrainProcess_` đang chạy một lượt huấn luyện trước đó, hệ thống không khởi chạy song song gây xung đột ghi file mà bật cờ `mlRetrainPending_ = true` để tự động huấn luyện lượt kế tiếp ngay khi tiến trình hiện tại kết thúc.
- **Unscaled Weights (Không cần Python hay Scaler ở Runtime C++)**: `LogisticRegressionFraudModel::get_unscaled_params()` trong `python/train_model.py` khử phép chuẩn hóa `StandardScaler` trực tiếp trên tham số:
  $$w_{\text{unscaled}, i} = \frac{w_i}{\sigma_i}, \qquad \text{bias}_{\text{unscaled}} = b - \sum_i \frac{w_i \cdot \mu_i}{\sigma_i}$$
  Nhờ vậy, `NativeMLPredictor` trong C++ chỉ cần thực hiện phép nhân vô hướng trực tiếp với dữ liệu thô (`amount`, `velocity_count`, `geo_distance_km`, `is_device_risk`) ở tốc độ cấp microsecond.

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

## 📁 Cấu Trúc Thư Mục Chính

```text
Fraud-Detection---Risk-management/
├── CMakeLists.txt              # Cấu hình build CMake (epfd_core, epfd_app, epfd_tests, epfd_gui)
├── Makefile                    # Cấu hình build nhanh bằng mingw32-make (Console & Tests)
├── data/                       # Dữ liệu runtime (transactions.csv, model_weights.json, blacklist.txt, ...)
├── docs/images/                # Ảnh chụp giao diện GUI dùng cho tài liệu
├── include/
│   ├── DSA/                    # Custom DSA: Deque.h, priorityqueue.h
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
git clone https://github.com/khiem192704-web/Fraud-Detection---Risk-management.git
cd Fraud-Detection---Risk-management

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
