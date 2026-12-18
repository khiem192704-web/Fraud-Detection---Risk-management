# Tài liệu giải thích chi tiết mã nguồn dự án EPFD-RAS (PBL2)

> **EPFD-RAS** = **Electronic Payment Fraud Detection & Risk Assessment System** (Hệ thống Phát hiện Gian lận Thanh toán Điện tử & Đánh giá Rủi ro).

Tài liệu này giải thích chi tiết từng tầng kiến trúc, từng file, từng nhóm hàm/dòng code quan trọng: **tác dụng là gì**, **tại sao lại viết như vậy**, **tại sao lại đặt tên như vậy**, và **có thể thay bằng cách khác được không**.

---

## Mục lục

1. [Kiến trúc tổng thể &amp; Quy ước đặt tên (Naming Conventions)](#1-kiến-trúc-tổng-thể--quy-ước-đặt-tên)
2. [`CMakeLists.txt` — Cấu hình biên dịch từng dòng](#2-cmakeliststxt--cấu-hình-biên-dịch-từng-dòng)
3. [Tầng `include/dsa/` — Cấu trúc dữ liệu tự cài đặt](#3-tầng-dsa--cấu-trúc-dữ-liệu-tự-cài-đặt)
4. [Tầng `include/core/` — Kiểu dữ liệu dùng chung &amp; Models](#4-tầng-core--kiểu-dữ-liệu--models)
5. [Tầng `dal/` — Data Access Layer (Đọc/Ghi file dữ liệu)](#5-tầng-dal--data-access-layer)
6. [Tầng `engine/` — Động cơ phát hiện gian lận &amp; Machine Learning](#6-tầng-engine--động-cơ-phát-hiện-gian-lận--ml)
7. [Tầng `bll/` — Business Logic Layer (`AuthService`, `TransactionService`)](#7-tầng-bll--business-logic-layer)
8. [Tầng `ui/` — Giao diện Qt6 Neon (`main_gui.cpp`, `BackendBridge.h`, `LoginDialog`, `MainWindow`, `CustomWidgets`)](#8-tầng-ui--giao-diện-qt6-neon)

---

## 1. Kiến trúc tổng thể & Quy ước đặt tên

### 1.1. Kiến trúc phân tầng (Layered Architecture)

Dự án chia thành 5 tầng rõ ràng, tầng trên gọi tầng dưới, không phụ thuộc ngược:

```text
[ UI Layer ]      sources/ui/ (ConsoleUI + Qt6: main_gui, LoginDialog, MainWindow, BackendBridge)
      ↓ gọi
[ BLL Layer ]     include/bll/, sources/bll/ (AuthService, TransactionService)
      ↓ gọi
[ Engine Layer ]  include/engine/, sources/engine/ (RiskEngine, DecisionEngine, 4 IFraudRule, NativeMLPredictor)
      ↓ gọi
[ DAL Layer ]     include/dal/, sources/dal/ (CustomerDAL, AccountDAL, TransactionDAL)
      ↓ dùng
[ Core & DSA ]    include/core/, include/dsa/ (Models, Types.h, PriorityQueue, Vector, Deque)
```

**Tại sao chia 5 tầng thay vì viết hết vào `main.cpp` hoặc `MainWindow.cpp`?**

- **Tái sử dụng**: Cả giao diện Console (`epfd_app`), giao diện Qt6 (`epfd_gui`) và Unit Test (`epfd_tests`) đều dùng chung một thư viện lõi `epfd_core`.
- **Dễ bảo trì & kiểm thử**: Thay giao diện từ Console sang Qt6 không phải sửa logic tính điểm rủi ro hay logic đọc file.
- **Có thay bằng mô hình khác được không?** Có thể dùng MVC/MVVM, nhưng với C++17 Desktop/Console thì mô hình **DAL → Engine → BLL → UI** là chuẩn mực, gọn và dễ trình bày nhất cho đồ án PBL2.

### 1.2. Tại sao đặt tên file, biến và hàm như vậy?

| Đối tượng                          | Quy ước trong dự án                                                                                | Ý nghĩa / Lý do đặt tên                                                                                                                                                                                                    | Có đổi được không?                                                                                                                      |
| -------------------------------------- | ------------------------------------------------------------------------------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------- |
| **Thư mục**                    | `core`, `dsa`, `dal`, `engine`, `bll`, `ui`, `data`, `resources`                       | Đặt theo đúng vai trò tầng: **D**ata **A**ccess **L**ayer (`dal`), **B**usiness **L**ogic **L**ayer (`bll`), **D**ata **S**tructures & **A**lgorithms (`dsa`). | Có thể đổi, nhưng phải sửa lại `#include` và `CMakeLists.txt`.                                                                    |
| **Header guard**                 | `#pragma once` (lõi C++) hoặc `#ifndef EPFD_UI_...` (Qt UI)                                      | Tránh lỗi biên dịch trùng định nghĩa (`redefinition`) khi 1 file `.h` được `#include` ở nhiều nơi.                                                                                                           | `#pragma once` ngắn gọn hơn; `#ifndef` chuẩn C++ cổ điển 100% trình biên dịch đều hiểu. Hai cách thay thế cho nhau được. |
| **Class / Struct**               | `PascalCase`: `TransactionService`, `RiskEngine`, `LoginDialog`                                | Phân biệt ngay lập tức **kiểu dữ liệu/lớp** với biến thường.                                                                                                                                                   | Chuẩn chung C++/Qt, không nên đổi sang chữ thường.                                                                                     |
| **Interface**                    | Tiền tố `I`: `IFraudRule`                                                                        | Chữ `I` = **Interface** (lớp thuần ảo, chỉ định nghĩa hợp đồng hàm chứ không cài đặt).                                                                                                                  | Có thể đặt `FraudRuleBase`, nhưng tiền tố `I` giúp nhận ra ngay là interface.                                                    |
| **Biến thành viên lớp lõi** | `snake_case`: `risk_engine`, `account_dal`, `is_enabled`                                       | Dễ đọc trong C++ thuần (STL style).                                                                                                                                                                                          | Đổi được trong nội bộ class (miễn nhất quán).                                                                                        |
| **Biến thành viên Qt UI**     | Hậu tố `_`: `state_`, `authService_`, `tableCustomers_`                                      | Quy ước phổ biến trong Qt/Google C++ Style: nhìn vào `state_` biết ngay đó là biến thành viên (`member variable`) của class, tránh trùng tên với tham số truyền vào hàm.                               | Có thể đổi sang `m_state` (tiền tố `m_`), miễn nhất quán.                                                                         |
| **Widget Qt**                    | Tiền tố loại control: `lblTitle_`, `btnLogin_`, `txtUser_`, `tableCustomers_`, `cmbType_` | `lbl` = QLabel, `btn` = QPushButton, `txt` = QLineEdit/QTextEdit, `table` = QTableWidget, `cmb` = QComboBox. Giúp code UI hàng trăm control không bị nhầm loại widget.                                          | Đổi được, nhưng giữ tiền tố rất tiện khi code slot/signal.                                                                          |

---

## 2. `CMakeLists.txt` — Cấu hình biên dịch từng dòng

File [CMakeLists.txt](CMakeLists.txt) điều khiển cách CMake + MinGW g++ biên dịch toàn bộ dự án:

- **`cmake_minimum_required(VERSION 3.15)`**: Yêu cầu CMake từ bản 3.15 trở lên để hỗ trợ đầy đủ target properties hiện đại.
- **`project(epfd_ras VERSION 1.0.0 LANGUAGES CXX)`**: Đặt tên project và khai báo dùng ngôn ngữ C++ (`CXX`).
- **`set(CMAKE_CXX_STANDARD 17)` / `REQUIRED ON` / `EXTENSIONS OFF`**: Bắt buộc dùng **chuẩn C++17** (để dùng `std::clamp`, `std::string_view`, structured bindings...) và tắt các phần mở rộng riêng của GCC để code chuẩn mực, chạy được trên nhiều trình biên dịch.
- **`file(GLOB_RECURSE CORE_SRCS "sources/core/*.cpp" "sources/engine/*.cpp" "sources/dal/*.cpp" "sources/bll/*.cpp" "sources/ui/ConsoleUI.cpp")`**: Gom tất cả file `.cpp` phần lõi.
- **`add_library(epfd_core STATIC ${CORE_SRCS})`**: Đóng gói phần lõi thành **thư viện tĩnh** (`libepfd_core.a`).
  - *Tại sao dùng `STATIC` thay vì gộp thẳng vào `add_executable`?* Vì dự án có **3 file chạy (`.exe`)**: `epfd_app.exe` (Console), `epfd_tests.exe` (Unit test), và `epfd_gui.exe` (Qt6). Gom vào `epfd_core` giúp biên dịch phần lõi **1 lần**, link vào cả 3 file `.exe` nhanh hơn và tránh trùng lặp.
- **`target_include_directories(epfd_core PUBLIC include)`**: Mọi target link với `epfd_core` tự động nhìn thấy thư mục `include/` (nên viết `#include "bll/AuthService.h"` được mà không cần `../include/...`).
- **`find_package(Qt6 COMPONENTS Widgets Core Gui QUIET)`**: Tìm bộ thư viện Qt6. Dùng `QUIET` để nếu máy không cài Qt6 thì vẫn build được bản Console (`epfd_app`) và `epfd_tests` bình thường mà không báo lỗi CMake.
- **`set(CMAKE_AUTOMOC ON)` / `CMAKE_AUTORCC ON`**:
  - `AUTOMOC`: Tự động chạy **Meta-Object Compiler** của Qt cho các class có macro `Q_OBJECT` (bắt buộc để dùng `signals`/`slots` trong `MainWindow`, `LoginDialog`, `CustomWidgets`).
  - `AUTORCC`: Tự động biên dịch file tài nguyên `resources/resources.qrc` (chứa file CSS/QSS `neon_dark.qss`) nhúng thẳng vào trong file `.exe` để khi chạy không bị thiếu theme.
- **`target_compile_definitions(epfd_gui PRIVATE EPFD_STANDALONE_GUI=1)`**: Định nghĩa macro tiền xử lý cho riêng `epfd_gui`.
- **`target_link_libraries(epfd_gui PRIVATE epfd_core Qt6::Widgets Qt6::Core Qt6::Gui)`**: Nối `epfd_gui` với lõi C++17 `epfd_core` và 3 module Qt6.

---

## 3. Tầng `dsa/` — Cấu trúc dữ liệu tự cài đặt

Ví dụ tiêu biểu: [priorityqueue.h](include/dsa/priorityqueue.h) (`PriorityQueue<T>`).

### Giải thích từng phần trong `PriorityQueue<T>`

- **`template<typename T>`**: Cho phép hàng đợi ưu tiên chứa bất kỳ kiểu dữ liệu nào miễn có toán tử `<` (trong dự án là `PriorityQueue<RiskAssessment>` để sắp xếp giao dịch nghi vấn theo điểm rủi ro).
- **`std::vector<T> heap;`**: Dùng mảng động biểu diễn cây **Max-Heap** (cây nhị phân hoàn chỉnh):
  - Phần tử lớn nhất luôn nằm ở gốc `heap[0]`.
  - Con trái của `index` ở `2*index + 1`, con phải ở `2*index + 2`, cha ở `(index - 1) / 2`.
- **`heapifyUp(int index)`**: Khi `push(value)` thêm vào cuối mảng, hàm này đẩy phần tử lên trên nếu nó lớn hơn cha (`heap[p] < heap[index]`) — độ phức tạp $O(\log n)$.
- **`heapifyDown(int index)`**: Khi `pop()` lấy phần tử lớn nhất ở `heap[0]` ra, ta đổi chỗ `heap[0]` với phần tử cuối, xóa cuối, rồi đẩy gốc mới xuống đúng vị trí — độ phức tạp $O(\log n)$.
- **`top()`**: Trả về `heap[0]` (giao dịch có `combined_score` cao nhất cần rà soát trước tiên). Nếu rỗng thì ném `std::out_of_range`.

**Tại sao tự viết thay vì dùng `std::priority_queue`?**

- Đây là yêu cầu học thuật của đồ án PBL2/DSA (tự cài đặt CTDL `Vector`, `Deque`, `PriorityQueue` bằng C++).
- *Có thay bằng `std::priority_queue<RiskAssessment>` được không?* Hoàn toàn được về mặt chức năng (vì `RiskAssessment` đã nạp chồng `operator<`), nhưng nên giữ bản tự viết để đúng yêu cầu môn học.

---

## 4. Tầng `core/` — Kiểu dữ liệu & Models

### 4.1. `include/core/common/Types.h`

Định nghĩa toàn bộ hằng số phân loại bằng **`enum class`**:

- `TransactionType`: `BUY`, `TRANSFER`, `WITHDRAW`, `TOPUP`, `REFUND`, `PAY_BILL`.
- `TransactionStatus`: `PENDING` (0), `APPROVED` (1), `WAIT_REVIEW` (2), `VERIFY_OTP` (3), `BLOCKED` (4), `FAILED` (5), `SUCCESS` (6), `DISPUTED` (7), `REFUNDED_FRAUD` (8).
- `RiskLevel`: `VERY_LOW`, `LOW`, `MEDIUM`, `HIGH`, `CRITICAL`.
- `DecisionAction`: `APPROVE`, `REVIEW`, `CHALLENGE`, `BLOCK`.
- `CustomerRiskTier`: `NEW`, `ESTABLISHED`, `TRUSTED`, `SUSPICIOUS`, `BANNED`.

**Tại sao dùng `enum class` thay vì `enum` thường hoặc `int` / `std::string`?**

- `enum class` có **phạm vi riêng (scoped)** và **an toàn kiểu (type-safe)**: tránh đụng tên giữa các enum (ví dụ `TRUSTED` có trong cả `MerchantRiskTier` và `CustomerRiskTier`), và không bị ép kiểu nhầm sang `int`.
- Dùng `std::string` để so sánh trạng thái dễ sai chính tả (`"APROVED"` vs `"APPROVED"`), còn `enum class` trình biên dịch bắt lỗi ngay.

### 4.2. Các lớp Model (`Customer`, `Account`, `Transaction`, `Device`, `Location`, `RiskAssessment`, `FraudAlert`)

- **`Customer`**: Lưu thông tin cá nhân, `Location home_location`, `CustomerRiskTier`, `kyc_verified`, danh sách tài khoản liên kết (`linked_account_ids`) và thiết bị tin cậy (`trusted_devices`).
- **`Account`**: Lưu `account_id`, `customer_id`, `balance`, `currency`, `AccountStatus` (`ACTIVE` / `FROZEN` / `CLOSED`) và các hành động nghiệp vụ `deposit()`, `withdraw()`, `freeze()`, `unfreeze()`, `hasSufficientBalance()`.
- **`Transaction`**: Lưu đầy đủ ngữ cảnh giao dịch (số tiền, vị trí `Location`, thiết bị `Device`, số thẻ, merchant, thời điểm `Timestamp`, trạng thái `TransactionStatus`).
- **`RiskAssessment`**: Kết quả thẩm định gồm `rule_score`, `ml_score`, `combined_score`, `RiskLevel`, `DecisionAction`, danh sách `FraudAlert`, và nạp chồng `operator<` so sánh `combined_score` để `PriorityQueue` xếp rủi ro cao lên đầu.

---

## 5. Tầng `dal/` — Data Access Layer

Gồm 3 lớp: `CustomerDAL` (`data/customers.txt`), `AccountDAL` (`data/accounts.txt`), `TransactionDAL` (`data/transactions.csv`).

- **Cơ chế hoạt động**:
  - `loadFromFile()` / `loadFromDisk()`: Đọc từng dòng file text (phân tách bằng `|` ở `.txt` hoặc `,` ở `.csv`), tạo đối tượng C++ đưa vào `std::vector`.
  - `insert()` / `getById()` / `update()`: Thao tác trên `std::vector` trong RAM.
  - `saveToFile()` / `syncToDisk()`: Ghi toàn bộ dữ liệu xuống file để lưu vĩnh viễn.
- **Tại sao dùng file `.txt` và `.csv` thay vì SQLite/MySQL?**
  - Không cần cài thêm thư viện database ngoài hay cấu hình server CSDL, chạy được ngay trên mọi máy có C++17.
  - Dữ liệu dễ mở bằng Notepad/Excel để giảng viên hoặc người dùng kiểm tra trực tiếp.
  - *Có thay bằng SQLite được không?* Có — chỉ cần sửa code bên trong `sources/dal/*.cpp` mà không cần sửa `BLL`, `Engine` hay `UI` (nhờ tách riêng tầng DAL).

---

## 6. Tầng `engine/` — Động cơ phát hiện gian lận & ML

### 6.1. Giao diện `IFraudRule` & 4 luật gian lận (Strategy Pattern)

Trong [IFraudRule.h](include/engine/rules/IFraudRule.h):

- Định nghĩa hàm thuần ảo `evaluate(const Transaction& tx, const Customer& customer, FraudAlert& out_alert) = 0;` và cờ `is_enabled` (`isEnabled()`, `setEnabled()`).
- 4 lớp con kế thừa `IFraudRule`:
  1. `HighAmountRule`: Phạt **+25 điểm** nếu số tiền vượt ngưỡng (mặc định `> $3,000` hoặc vượt hệ số trung bình).
  2. `VelocityRule`: Phạt **+30 điểm** nếu quẹt liên tục quá `5` giao dịch trong cửa sổ `60` giây.
  3. `DeviceRiskRule`: Phạt **+30 điểm** nếu `tx.getDevice().isHighRisk()` (`is_virtual` máy ảo/giả lập hoặc `is_hacker`).
  4. `BlacklistRule`: Phạt **+50 điểm** nếu IP hoặc số thẻ khớp danh sách đen trong `data/blacklist.txt`.

**Tại sao dùng `IFraudRule*` đa hình thay vì viết `if/else` thẳng trong `RiskEngine`?**

- Áp dụng **Open/Closed Principle**: muốn thêm luật thứ 5 (ví dụ `GeoVelocityRule`) chỉ cần tạo class mới kế thừa `IFraudRule` và gọi `risk_engine.registerRule(...)`, không cần sửa code lõi `RiskEngine`.
- Dễ dàng bật/tắt từng luật lúc chạy (`rule->setEnabled(false)`) khi người dùng gạt công tắc trên giao diện Qt6.

### 6.2. `NativeMLPredictor` ([NativeMLPredictor.h](include/engine/NativeMLPredictor.h))

- Cài đặt thuật toán **Logistic Regression** thuần C++17 (không cần Python runtime lúc chạy app).
- Đọc trọng số từ `data/model_weights.json`: `bias` ($w_0$) và mảng `weights` ($w_1 \dots w_4$ tương ứng `amount`, `velocity_count`, `geo_distance_km`, `is_device_risk`).
- Tính tổ hợp tuyến tính $z = w_0 + \sum w_i x_i$, rồi đưa qua hàm **Sigmoid**:
  $$
  P(\text{fraud}) = \frac{1}{1 + e^{-z}} \in [0, 1]
  $$

  và quy đổi sang thang điểm `[0.0, 100.0]` qua `predictScore()`.

### 6.3. `RiskEngine` ([RiskEngine.cpp](sources/engine/RiskEngine.cpp))

- Nhận `Transaction` và `Customer`:
  1. Gọi `feature_extractor.extract(tx, customer)` lấy vector 4 đặc trưng.
  2. Gọi `ml_predictor.predictScore(features)` lấy `ml_score`.
  3. Duyệt qua toàn bộ `rules` đang bật (`isEnabled()`), cộng dồn điểm phạt vào `raw_rule_score` rồi giới hạn tối đa `100.0` (`normalized_rule_score`).
  4. Lấy `profile_score = customer.getBaselineRiskScore()`.
  5. Tính điểm rủi ro tổng hợp theo `RiskPolicy` mặc định:
     $$
     \text{combined\_score} = 0.5 \times \text{normalized\_rule\_score} + 0.4 \times \text{ml\_score} + 0.1 \times \text{profile\_score}
     $$

     rồi kẹp trong `[0.0, 100.0]` và xác định `RiskLevel`.

### 6.4. `DecisionEngine` ([DecisionEngine.h](include/engine/DecisionEngine.h))

- Tách riêng bước **ra quyết định** khỏi bước **chấm điểm**:
  - `<= 39.99`: `APPROVE` (chấp thuận).
  - `<= 59.99`: `CHALLENGE` (yêu cầu xác thực OTP).
  - `<= 79.99`: `REVIEW` (tạm giữ đưa vào hàng đợi rà soát).
  - `> 79.99` (hoặc `checkEmergencyBlock` khi khách hàng `BANNED` / có cảnh báo `CRITICAL`): `BLOCK` (chặn ngay).
- *Tại sao tách `DecisionEngine` khỏi `RiskEngine`?* Để có thể thay đổi ngưỡng chính sách (`DecisionPolicy`) mà không phải sửa công thức chấm điểm của `RiskEngine`.

---

## 7. Tầng `bll/` — Business Logic Layer

### 7.1. `AuthService` ([AuthService.h](include/bll/AuthService.h), [AuthService.cpp](sources/bll/AuthService.cpp))

- Quản lý phiên đăng nhập quản trị viên:
  - `loadFromDisk("data/admin.txt")` đọc dòng `username|password|full_name|role|department|last_login`.
  - `login(u, p)` so khớp (có `trim` khoảng trắng) và cập nhật `lastLogin`.
  - `saveToDisk(...)` ghi lại thông tin phiên.

### 7.2. `TransactionService` ([TransactionService.h](include/bll/TransactionService.h), [TransactionService.cpp](sources/bll/TransactionService.cpp))

- Là nhạc trưởng điều phối toàn bộ quy trình xử lý 1 giao dịch (`processTransaction`):
  1. Kiểm tra số tiền `> 0`.
  2. Tra cứu `Account` qua `account_dal.getById(...)`, kiểm tra `acc.isActive()` và `acc.hasSufficientBalance(...)`.
  3. Tra cứu `Customer` qua `customer_dal.getById(...)`.
  4. Gọi `risk_engine.assessRisk(tx, cust)` lấy `RiskAssessment`.
  5. Gọi `decision_engine.decide(tx, cust, assessment)` lấy `DecisionAction`.
  6. Nếu `APPROVE`: gọi `acc.withdraw(tx.GetAmount())`, `tx.approve()`, và lưu `account_dal.saveToFile(...)`. Nếu `CHALLENGE` / `REVIEW` / `BLOCK`: đẩy `assessment` vào `PriorityQueue<RiskAssessment> review_queue`.
  7. Lưu `tx` vào `transaction_history`.

---

## 8. Tầng `ui/` — Giao diện Qt6 Neon

### 8.1. `sources/ui/main_gui.cpp`

- Khởi tạo `QApplication`, nạp font `Segoe UI` và stylesheet `NeonTheme::loadNeonStyleSheet(app)`.
- Tạo 1 đối tượng `GuiAuthAdapter authService` dùng chung cho vòng lặp `LoginDialog` ↔ `MainWindow`:
  - Mở `LoginDialog(&authService)` dạng modal (`exec()`). Nếu đăng nhập thành công (`QDialog::Accepted`), mở `MainWindow(&authService)`.
  - Nếu người dùng bấm Đăng xuất (`logoutRequested`), gọi `authService.logout()`, đóng `MainWindow` và quay lại `LoginDialog`.

### 8.2. `include/ui/BackendBridge.h` (Adapter Pattern)

- **Tại sao cần `BackendBridge.h`?**
  - Tầng lõi `epfd_core` dùng kiểu `std::string`, `std::vector`, còn giao diện Qt6 dùng `QString`, `QVector`, `QDateTime`. `BackendBridge.h` làm cầu nối chuyển đổi dữ liệu qua lại và giải quyết đường dẫn file `data/` (`resolveEpfdDataPath`) để dù chạy `.exe` từ thư mục gốc hay từ `build_gui/` vẫn đọc đúng dữ liệu thật.
- **`GuiAuthAdapter`**: Bọc `AuthService auth_` thật, đồng bộ đăng nhập/đăng xuất với `data/admin.txt`.
- **`GuiBackendState`**:
  - Giữ `TransactionService txService_` thật (dùng chung `CustomerDAL`, `AccountDAL`, `RiskEngine`, `DecisionEngine`, 4 luật `IFraudRule`).
  - Đọc toàn bộ giao dịch lịch sử từ `data/transactions.csv`, danh sách đen từ `data/blacklist.txt`, trọng số ML từ `data/model_weights.json`.
  - Cung cấp các hàm lưu trực tiếp xuống đĩa (`addAndSaveCustomer`, `updateAndSaveCustomer`, `addAndSaveAccount`, `updateAndSaveAccount`, `addAndSaveBlacklist`, `recordAccountTransaction`, `updateTransactionStatusAndSave`).

### 8.3. `LoginDialog` (`include/ui/LoginDialog.h`, `sources/ui/LoginDialog.cpp`)

- Kế thừa `QDialog`.
- Vẽ biểu tượng **khiên bảo mật có dấu tick** bằng `QPainter` + `QPainterPath` trên `QPixmap` độ phân giải cao (`dpr = 2.0`) gắn vào `lblShield` (`QLabel`), kết hợp `NeonTheme::applyNeonGlow(...)` tạo hiệu ứng phát sáng.
- Ô mật khẩu dùng `QLineEdit::Password` để che ký tự.
- Hỗ trợ chuyển ngôn ngữ Anh/Việt trực tiếp qua `I18n::instance()` và `retranslateUi()`.

### 8.4. `MainWindow` (`include/ui/MainWindow.h`, `sources/ui/MainWindow.cpp`)

- Kế thừa `QMainWindow`.
- Bố cục gồm **Header trên** (tìm kiếm `Ctrl+K`, đổi ngôn ngữ `VI/EN`, chuông cảnh báo, trạng thái Engine, menu tài khoản), **Sidebar trái** (chuyển trang + nút Demo kịch bản), và vùng nội dung chính dùng **`QStackedWidget`** (chứa 5 trang: Tổng quan, Khách hàng & Tài khoản, Động cơ rủi ro & Hàng đợi, Luật & Blacklist, ML & Dữ liệu).
- **Cơ chế Signals & Slots của Qt6**: Thay cho vòng lặp `std::cin` ở Console, mọi nút bấm/bảng/công tắc dùng `connect(sender, &Class::signal, this, &MainWindow::slot)` để phản ứng theo sự kiện (ví dụ gạt `NeonToggleSwitch` → gọi `handleRuleToggled()` → gọi `state_.setRuleEnabled()` cập nhật thẳng vào `IFraudRule*` trong `txService_`).

### 8.5. `CustomWidgets.h`, `NeonTheme.h`, `I18n.h`

- **`CustomWidgets.h`**: Các widget tự vẽ bằng `QPainter` vì Qt mặc định không có sẵn kiểu dáng Neon: `SparklineWidget` (biểu đồ đường nhỏ trong 4 thẻ KPI), `NeonDonutChart` (biểu đồ tròn phân bố quyết định), `NeonTrendChart` (biểu đồ xu hướng 7 ngày), `NeonToggleSwitch` (nút gạt tròn bật/tắt luật có animation).
- **`NeonTheme.h`**: Lưu bảng màu cố định (`NEON_CYAN`, `NEON_GREEN`, `NEON_AMBER`, `NEON_CRIMSON`, nền tối) và nạp file `:/neon_dark.qss` từ Qt Resource.
- **`I18n.h`**: Singleton quản lý từ điển song ngữ `vi_` / `en_`, phát tín hiệu `languageChanged()` mỗi khi người dùng bấm nút đổi ngôn ngữ để toàn bộ giao diện tự dịch lại tức thì.
