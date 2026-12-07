# Prompt Thiết Kế Giao Diện Cho Gemini Neon (EPFD-RAS — Qt6 Desktop GUI)

> **Mục đích file này:** Cung cấp ngữ cảnh kiến trúc **đúng 100% với mã nguồn C++17 / Qt6 hiện tại** của dự án, giúp **Gemini Neon** thiết kế lại giao diện (UI/UX, theme Neon Dark, Qt6 Widgets + QSS hoặc mockup layout) mà **tuyệt đối không bịa đặt (hallucinate)** các chức năng, API, màn hình hay thuật toán mà backend chưa cài đặt.

---

## 1. Cách sử dụng nhanh

1. Copy toàn bộ **Mục 2 (Prompt Chuẩn Cho Gemini Neon)** bên dưới.
2. Dán vào Gemini Neon kèm yêu cầu cụ thể của bạn (ví dụ: *"Thiết kế lại giao diện Dashboard và trang Quản lý Giao dịch theo phong cách Cyberpunk/Neon Dark bằng Qt6 QSS + layout C++"* hoặc *"Tạo bản thiết kế UI mockup cho 6 màn hình của ứng dụng"*).
3. Nếu Gemini đề xuất thêm tính năng mới ngoài danh sách ở **Mục 3**, yêu cầu giữ đúng phạm vi hoặc đánh dấu rõ là `[Chưa có trong code]`.

---

## 2. Prompt Chuẩn Để Copy Dán Cho Gemini Neon

```markdown
Bạn là chuyên gia thiết kế UI/UX và lập trình giao diện Qt6 (C++17 Widgets + QSS) theo phong cách **Neon Dark Cybersecurity / Fintech SOC**.
Hãy thiết kế lại giao diện cho ứng dụng desktop **PBL2: Hệ thống Phát hiện Gian lận Thanh toán & Quản trị Rủi ro (EPFD-RAS)**.

### RÀNG BUỘC KIẾN TRÚC BẮT BUỘC (KHÔNG ĐƯỢC VI PHẠM):
1. **Công nghệ nền tảng**: Ứng dụng Desktop C++17 sử dụng **Qt6 (`Qt6::Widgets`, `Qt6::Core`, `Qt6::Gui`)** với entry point `sources/ui/main_gui.cpp`. KHÔNG phải Web App, KHÔNG có React/Next.js, KHÔNG có REST API, KHÔNG có WebSocket, KHÔNG có SQL Database.
2. **Song ngữ (I18n)**: Hỗ trợ chuyển đổi trực tiếp **Tiếng Việt / English** qua singleton `I18n::instance()` (`include/ui/I18n.h`).
3. **CHỈ thiết kế giao diện cho những chức năng và dữ liệu THỰC SỰ TỒN TẠI trong code hiện tại** (liệt kê ở bên dưới). **TUYỆT ĐỐI KHÔNG tự ý thêm** các tính năng chưa có trong code như:
   - Không thêm: Đăng ký tài khoản mới cho Admin, Quên mật khẩu, OTP qua SMS/Email thật, Phân quyền nhiều vai trò (RBAC), Chat/AI Copilot, Bản đồ GPS tương tác trực tiếp (Leaflet/Google Maps), Đồ thị mạng lưới gian lận (`FraudRingGraph`), Chargeback/OutcomeTracker/LabelStore, Export PDF/Excel, Cài đặt SMTP/Webhook, Huấn luyện lại ML trực tiếp trên UI bằng nút bấm, hay 12 luật gian lận (code thực tế chỉ có **4 luật**).

---

### CÁC MÀN HÌNH & CHỨC NĂNG CÓ THẬT TRONG MÃ NGUỒN:

#### A. Màn hình 0: Cổng Đăng Nhập (`LoginDialog` — `include/ui/LoginDialog.h`, `sources/ui/LoginDialog.cpp`)
- **Backend gọi trực tiếp**: `AuthService` (`data/admin.txt`).
- **Thông tin xác thực**: 1 tài khoản quản trị đơn (`AdminUser`: `username`, `password`, `fullName`, `role`, `department`, `lastLogin`).
- **Thành phần bắt buộc**:
  - Nút chuyển đổi ngôn ngữ (`VI / EN`).
  - Logo & tiêu đề cổng đăng nhập (`PBL2 SECURITY GATEWAY`).
  - Thẻ giới thiệu ngắn vai trò hệ thống.
  - Form nhập `username`, `password` (ẩn ký tự), vùng báo lỗi (`lblError_`), nút `Đăng nhập` và nút `Thoát`.

#### B. Khung chính (`MainWindow` — `include/ui/MainWindow.h`, `sources/ui/MainWindow.cpp`)
- **Top Header**:
  - Thương hiệu `PBL2` + phụ đề hệ thống.
  - Thanh tìm kiếm nhanh (`txtSearch_` + badge `Ctrl + K`): hiện lọc các dòng trong bảng Giao dịch gần đây (`tableRecent_`).
  - Nút `Giới thiệu hệ thống` (mở dialog kiến trúc), nút `Ngôn ngữ (VI/EN)`, chuông thông báo (`bellBtn`), pill trạng thái `Engine sẵn sàng`, menu hồ sơ Admin (`authService_->getSessionUsername()`, vai trò, nút `Đăng xuất`).
- **Left Sidebar (6 mục điều hướng tương ứng `QStackedWidget` 5 trang + 1 dialog)**:
  1. `Tổng quan` (Index 0 — Dashboard)
  2. `Giao dịch & Khách hàng` (Index 1)
  3. `Động cơ rủi ro` (Index 2)
  4. `Luật gian lận & Blacklist` (Index 3)
  5. `ML & Dữ liệu` (Index 4)
  6. `Demo kịch bản` (Mở `showDemoScenariosDialog()`)

#### C. Chi tiết từng trang (Map đúng với dữ liệu & service C++ hiện có):

1. **Trang 0 — Tổng quan (`createDashboardPage`)**:
   - **Banner Quy trình 3 bước**: Tiếp nhận Giao dịch → Thẩm định Đa tầng (60s Sliding Window + Blacklist + ML) → Ra Quyết định (`APPROVE`, `CHALLENGE`, `REVIEW`, `BLOCK`).
   - **4 thẻ KPI + Sparkline (`SparklineWidget`)**: Tổng giao dịch, Được chấp nhận (`APPROVE`), Cần rà soát (`REVIEW`), Bị chặn (`BLOCK`).
   - **2 biểu đồ custom QPainter (`include/ui/CustomWidgets.h`)**:
     - `TrendChartWidget`: Biểu đồ đường 2 chuỗi (Hợp lệ vs Đáng ngờ) + dropdown lọc ngày.
     - `DonutChartWidget`: Biểu đồ tròn khuyết phân bố quyết định (`APPROVE`, `REVIEW`, `BLOCK`) + legend phần trăm/số lượng.
   - **Bảng `Giao dịch gần đây` (`tableRecent_`, 9 cột)**: `#`, `Mã giao dịch`, `Thời gian`, `Số tiền ($)`, `Tần suất (60s)`, `Rủi ro thiết bị`, `Xác suất ML`, `Điểm rủi ro (0-100)`, `Quyết định`. Click vào dòng xem chi tiết (`handleRecentTableClicked`).
   - **Thanh kích hoạt 3 Kịch bản Demo nhanh (`createBottomScenarioBar`)**:
     - Kịch bản 1: Giao dịch bình thường (`Alice`, `$45.00`, thiết bị tin cậy `DEV_ALICE` → `APPROVE`).
     - Kịch bản 2: Quẹt thẻ liên tục (`Bob`, spam nhiều giao dịch trong 60s → kích hoạt `VelocityRule` → `BLOCK`).
     - Kịch bản 3: Số tiền lớn & vị trí/IP lạ (`Charlie`, `$8,200.00` tại Casino Paris → `REVIEW`).
   - **Cột phải (`createRightPanel`)**:
     - `Cảnh báo ưu tiên` (`FraudAlert`: mã cảnh báo, badge tên luật, giờ, điểm, tiêu đề, chi tiết, nút `Xem tất cả` nhảy sang trang 2).
     - `Bộ luật đang bật` (4 công tắc bật/tắt `IFraudRule::setEnabled(bool)` tương ứng 4 luật thực tế: `VelocityRule`, `HighAmountRule`, `BlacklistRule`, `DeviceRiskRule`).
     - `Trình dự báo ML` (`NativeMLPredictor`: trạng thái nạp `data/model_weights.json`, 4 tag đặc trưng `amount`, `velocity`, `distance`, `device_risk`, công thức Logistic Regression).

2. **Trang 1 — Giao dịch, Khách hàng & Tài khoản (`createTransactionManagementPage`)**:
   - **Dữ liệu thực từ `CustomerDAL` (`data/customers.txt`) & `AccountDAL` (`data/accounts.txt`)**:
   - **Bảng Khách hàng (`tableCustomers_`, 8 cột)**: `Mã KH`, `Họ và Tên`, `Email`, `Số ĐT`, `Địa Chỉ (City)`, `Hạng Rủi Ro (NEW / ESTABLISHED / TRUSTED / SUSPICIOUS / BANNED)`, `Xác Thực KYC (VERIFIED / UNVERIFIED)`, `Số TK Liên Kết`.
   - **Các nút thao tác Khách hàng có thật**: `Thêm Khách Hàng Mới`, `Mở Tài Khoản Mới Cho Khách Hàng`, `Bật / Tắt Xác Thực KYC`, `Đổi Hạng Rủi Ro`.
   - **Bảng Tài khoản liên kết (`tableCustomerLinkedAccounts_`, 4 cột)**: `Mã Tài Khoản`, `Số Dư`, `Tiền Tệ (USD)`, `Trạng Thái (ACTIVE / FROZEN / CLOSED)`.
   - **Các nút thao tác Tài khoản có thật**: `Nạp Tiền (Deposit)`, `Rút Tiền (Withdraw)`, `Đóng Băng TK (Freeze)`, `Mở Băng TK (Unfreeze)`.

3. **Trang 2 — Động cơ rủi ro & Hàng đợi ưu tiên (`createRiskEnginePage`)**:
   - **Dữ liệu gắn với `PriorityQueue<RiskAssessment>` (`service_.getReviewQueue()`)**:
   - **Bảng Hàng đợi Rà soát (`tableReviewQueue_`, 6 cột)**: `Mã GD`, `Mã KH`, `Số Tiền`, `Điểm Rủi Ro`, `Lý Do Chính`, `Hành Động Đề Xuất`.
   - **Các nút xử lý có thật**: `Ghi Đè Phê Duyệt`, `Khẳng Định Gian Lận & Đóng Băng`, `Làm Mới Hàng Đợi`.

4. **Trang 3 — Quản lý Danh sách Đen (`createBlacklistPage`)**:
   - **Dữ liệu thực từ `BlacklistRule` & `data/blacklist.txt`**:
   - **Form thêm mới**: ComboBox chọn loại (`Địa chỉ IP độc hại` / `Số thẻ bị rò rỉ`), ô nhập giá trị, nút `Thêm Vào Danh Sách Đen`.
   - **2 Bảng song song**: Bảng `Địa Chỉ IP` (`IP Address | Status`) và Bảng `Số Thẻ` (`Card Number | Status`).

5. **Trang 4 — Mô hình Học máy & Dữ liệu (`createMlDatasetPage`)**:
   - Hiển thị thông số `NativeMLPredictor` (Logistic Regression, file `data/model_weights.json`, 4 đặc trưng `amount`, `velocity_count`, `geo_distance_km`, `is_device_risk`, công thức Sigmoid `z = bias + sum(w_i * x_i)`, `P = 1 / (1 + exp(-z))`).

### YÊU CẦU PHONG CÁCH NEON:
- Thiết kế theo phong cách **Neon Cyber-Fintech Dark Mode** (nền Deep Navy `#070B19` / `#0B132B`, bề mặt thẻ `#101935` với viền phát sáng nhẹ `#1E3A8A` / cyan `#00F0FF`, accent Neon Cyan `#00E5FF`, Neon Emerald `#00FF9D` cho `APPROVE`, Neon Amber `#FFB800` cho `REVIEW`/`CHALLENGE`, Neon Crimson `#FF3366` cho `BLOCK`/`CRITICAL`).
- Đảm bảo khả năng triển khai trực tiếp bằng **Qt6 QSS + `QPainter`** (tránh hiệu ứng CSS web không được Qt6 QSS hỗ trợ như `backdrop-filter: blur()`, `box-shadow` phức tạp, grid layout CSS thuần; nếu dùng glow, mô tả cách làm bằng viền gradient/alpha border hoặc `QGraphicsDropShadowEffect`).
- Xuất kết quả rõ ràng gồm: (1) Bảng Design Tokens (màu sắc, font, spacing, radius), (2) Layout chi tiết từng màn hình đúng với danh sách widget ở trên, (3) Bộ QSS hoàn chỉnh áp dụng được ngay cho `LoginDialog` và `MainWindow`.
```

---

## 3. Bản Đồ Đối Chiếu Kiến Trúc Code Hiện Tại (Ground Truth)

Phần này dùng để bạn tự kiểm tra hoặc đính kèm thêm cho Gemini khi cần code chi tiết từng class.

### 3.1. Công nghệ & Cấu trúc thư mục thực tế
- **Ngôn ngữ / Build**: C++17, CMake (`CMakeLists.txt`), target GUI là `epfd_gui` liên kết `epfd_core` + `Qt6::Widgets`, `Qt6::Core`, `Qt6::Gui`.
- **Giao diện GUI hiện có**:
  - `sources/ui/main_gui.cpp` — Vòng lặp `LoginDialog` ↔ `MainWindow` (hỗ trợ đăng xuất quay lại màn hình đăng nhập).
  - `include/ui/LoginDialog.h`, `sources/ui/LoginDialog.cpp` — Hộp thoại đăng nhập cố định `500x530`.
  - `include/ui/MainWindow.h`, `sources/ui/MainWindow.cpp` — Cửa sổ chính (`1440x900`, min `1280x800`) với `QStackedWidget` gồm 5 trang + `showAboutDialog()` + `showDemoScenariosDialog()`.
  - `include/ui/CustomWidgets.h` — 3 widget vẽ bằng `QPainter`: `SparklineWidget`, `TrendChartWidget`, `DonutChartWidget`.
  - `include/ui/I18n.h` — Singleton chuyển đổi `Language::VIETNAMESE` / `Language::ENGLISH`.

### 3.2. Các tầng Backend & Dữ liệu thực sự có sẵn

| Tầng | Class / File chính | Chức năng & Dữ liệu thực tế |
| :--- | :--- | :--- |
| **Auth** | `AuthService` (`include/bll/AuthService.h`) | Đăng nhập/đăng xuất 1 admin (`data/admin.txt`: `username\|password\|fullName\|role\|department\|lastLogin`). |
| **BLL** | `TransactionService` (`include/bll/TransactionService.h`) | `processTransaction(...)` trả về `TransactionResult { success, action, message, assessment }`; quản lý `review_queue` (`PriorityQueue<RiskAssessment>`), `transaction_history`. |
| **Risk Engine** | `RiskEngine` (`include/engine/RiskEngine.h`) | Công thức kết hợp: `0.5 * normalized_rule_score + 0.4 * ml_score + 0.1 * profile_score` (clamp `[0, 100]`). Phân mức: `VERY_LOW (<20)`, `LOW (<40)`, `MEDIUM (<60)`, `HIGH (<80)`, `CRITICAL (>=80)`. |
| **Decision Engine** | `DecisionEngine` (`include/engine/DecisionEngine.h`) | Ngưỡng mặc định: `APPROVE (<=39.99)`, `CHALLENGE (<=59.99)`, `REVIEW (<=79.99)`, `BLOCK (>79.99)`. Có `checkEmergencyBlock` (nếu `CustomerRiskTier::BANNED` hoặc có alert `CRITICAL`). |
| **4 Luật Gian Lận** | `include/engine/rules/*.h` | Chỉ có **4 luật** được đăng ký trong `TransactionService`:<br>1. `VelocityRule` (`RULE_001_VELOCITY`, `5` GD / `60s`, `+30` điểm)<br>2. `HighAmountRule` (`RULE_002_HIGH_AMOUNT`, ngưỡng `$3000`, `+25` điểm)<br>3. `BlacklistRule` (`RULE_003_BLACKLIST_MATCH`, IP/Account/Card trong `data/blacklist.txt`, `+50` điểm)<br>4. `DeviceRiskRule` (`RULE_004_DEVICE_RISK`, `is_virtual` / `is_hacker`, `+30` điểm) |
| **Feature & ML** | `FeatureExtractor`, `NativeMLPredictor` | Trích xuất **4 đặc trưng**: `amount`, `velocity_count` (60s deque), `geo_distance_km` (Haversine), `is_device_risk`. Logistic Regression đọc `data/model_weights.json` (train offline bằng `python/train_model.py`). |
| **Models** | `include/core/models/*.h` | `Customer`, `Account`, `Transaction`, `RiskAssessment`, `FraudAlert`, `Device`, `Location`, `Merchant`, `PaymentMethod` (có `maskPan` che số thẻ, `validateLuhn`). |
| **DAL & Storage** | `CustomerDAL`, `AccountDAL`, `TransactionDAL` | Lưu file text/CSV: `data/customers.txt`, `data/accounts.txt`, `data/transactions.csv`, `data/blacklist.txt`, `data/admin.txt`, `data/model_weights.json`. |
| **Custom DSA** | `include/DSA/` | `Deque.h`, `priorityqueue.h` (Max-Heap), `vector.h`. |

---

## 4. Lưu Ý Các Điểm Hiện Đang Hardcode / Chưa Nối Đủ Trong `MainWindow.cpp`

Để Gemini Neon không hiểu nhầm các phần demo trên UI là API backend có sẵn, cần nắm rõ trạng thái thực tế trong `sources/ui/MainWindow.cpp`:

1. **KPI & Biểu đồ Dashboard**:
   - `countTotalSample_ = 5000`, `countApproved_ = 4612`, `countReview_ = 276`, `countBlocked_ = 112` và dữ liệu `TrendChartWidget` / `SparklineWidget` hiện là **số khởi tạo demo** (cập nhật tăng dần khi bấm 3 kịch bản demo), chưa tự tổng hợp từ `data/transactions.csv` lúc mở app.
   - Dropdown `7 ngày qua / 30 ngày qua` (`cmbDays`) hiện chưa gắn slot xử lý lọc lại biểu đồ.
2. **Bảng `tableRecent_` & Thanh tìm kiếm**:
   - Khởi tạo sẵn 10 dòng mẫu (`TXN-20260624-1001` ... `1010`), chỉ thêm dòng mới lên đầu khi chạy 3 kịch bản demo.
   - Ô tìm kiếm `txtSearch_` chỉ lọc chuỗi trên các dòng đang hiển thị trong `tableRecent_`; phím tắt `Ctrl + K` hiện mới là nhãn hiển thị (`lblKbd`), chưa cài đặt `QShortcut`.
3. **Chuông thông báo (`bellBtn`)**:
   - Hiện hiển thị tĩnh `"🔔 3"`, chưa gắn sự kiện click để mở danh sách thông báo.
4. **Trang Động cơ rủi ro (`createRiskEnginePage`)**:
   - `refreshReviewQueueTable()` hiện đang hiển thị 1 dòng mẫu cố định; `handleReviewQueueApprove()` và `handleReviewQueueConfirmFraud()` hiện chỉ bật `QMessageBox` thông báo, chưa lấy phần tử từ `service_.getReviewQueue()` hay cập nhật `AccountDAL`.
   - Có khai báo `lblQueueCount_`, `txtReviewDetail_` trong `MainWindow.h` nhưng chưa dựng vào layout trong `createRiskEnginePage()`.
5. **Trang Giao dịch & Khách hàng (`createTransactionManagementPage`)**:
   - Hiện thực quản lý **Khách hàng (`CustomerDAL`)** và **Tài khoản liên kết (`AccountDAL`)** hoạt động thật và ghi xuống file `.txt`.
   - **Chưa có** form tạo giao dịch thủ công trực tiếp trên GUI (chỉ có 3 nút kích hoạt kịch bản demo ở Dashboard, trong khi nhập thủ công hiện chỉ có ở bản `ConsoleUI`).
6. **Chuyển đổi tên luật ở Right Panel**:
   - Trong `handleRuleToggled`, tên luật truyền từ UI (`"VelocityRule"`, `"HighAmountRule"`, `"BlacklistRule"`, `"DeviceRiskRule"`) được so sánh với `rules[i]->getRuleName()`. Lưu ý trong C++, `getName()` trả về chuỗi mô tả như `"High Transaction Frequency (Velocity)"` chứ không phải `"VelocityRule"` — khi thiết kế UI/kết nối lại cần giữ đúng lưu ý này nếu chỉnh code C++ sau đó.

---

## 5. Danh Sách Cấm Bịa Đặt Khi Prompt Cho Gemini (Anti-Hallucination Checklist)

Khi duyệt output từ Gemini Neon, loại bỏ ngay nếu thấy xuất hiện bất kỳ thành phần nào sau đây (vì code hiện tại **chưa có**):

- ❌ Form/nút **"Nhập giao dịch thủ công"** nếu không nằm trong kế hoạch bạn tự code thêm vào `MainWindow`.
- ❌ Biểu đồ / bảng cho **12 luật**, **18 đặc trưng**, `ImpossibleTravelRule`, `CardTestingRule`, `GeoVelocityRule`.
- ❌ Tabs hoặc widget cho **Case Management nâng cao**: `ReviewCase`, `OutcomeTracker`, `Chargeback`, `LabelStore`, `4-Eyes Approval`, `FraudRingGraph` (đồ thị mạng lưới).
- ❌ **Retrain Model / Upload CSV / So sánh RandomForest vs LogisticRegression** trực tiếp trên UI (hiện `train_model.py` chạy offline độc lập).
- ❌ **Server / API / Live Stream**: Webhook, Kafka, Redis, SQL, REST endpoint, WebSocket live feed.
- ❌ **Multi-user / Settings phức tạp**: Quản lý nhiều tài khoản nhân viên, đổi mật khẩu/phân quyền trên UI, cấu hình ngưỡng `RiskPolicy` / `DecisionPolicy` bằng slider (hiện chưa có UI chỉnh trọng số `0.5 / 0.4 / 0.1` hay ngưỡng `39.99 / 59.99 / 79.99`).
- ❌ **CSS Web không chạy được trong Qt6 QSS**: `backdrop-filter`, `box-shadow`, `display: grid/flex`, `linear-gradient` dùng cú pháp CSS web thay vì `qlineargradient(...)` của Qt.
