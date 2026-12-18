# BỘ CÂU HỎI VẤN ĐÁP CODE TOÀN DIỆN — ĐỒ ÁN PBL 2 (EPFD-RAS)

> **Dự án:** Hệ Thống Phát Hiện Gian Lận & Quản Trị Rủi Ro Thanh Toán Điện Tử (*Electronic Payment Fraud Detection & Risk Management*)
> **Kiến trúc:** Phân tầng 3 lớp (**UI – BLL – DAL**) kết hợp **Core Models**, **DSA tự cài đặt**, **Hybrid Risk Engine (Rule-based + Logistic Regression ML)** và **Qt6 GUI**.

Tài liệu này tổng hợp toàn bộ câu hỏi vấn đáp bảo vệ code, đi sâu vào **tên file / tên thư mục**, **chức năng từng dòng code**, và các câu hỏi tình huống dạng **"Viết thế này được không? Viết thế kia được không? Đổi tên/cấu trúc được không?"**.

---

## MỤC LỤC
1. [Phần 1: Kiến trúc Tổng thể, Tên Thư mục (Folder) & Tên File](#phần-1-kiến-trúc-tổng-thể-tên-thư-mục-folder--tên-file)
2. [Phần 2: Cấu trúc Dữ liệu tự cài đặt (`include/dsa/`)](#phần-2-cấu-trúc-dữ-liệu-tự-cài-đặt-includeda)
3. [Phần 3: Tầng Core Models & Types (`include/core/`, `sources/core/`)](#phần-3-tầng-core-models--types-includecore-sourcescore)
4. [Phần 4: Động cơ Phát hiện Gian lận (`include/engine/`, `sources/engine/`)](#phần-4-động-cơ-phát-hiện-gian-lận-includeengine-sourcesengine)
5. [Phần 5: Machine Learning & Python (`python/`, `data/model_weights.json`)](#phần-5-machine-learning--python-python-datamodel_weightsjson)
6. [Phần 6: Tầng Truy xuất Dữ liệu (`dal/`) & Nghiệp vụ (`bll/`)](#phần-6-tầng-truy-xuất-dữ-liệu-dal--nghiệp-vụ-bll)
7. [Phần 7: Tầng Giao diện Console & Qt6 GUI (`ui/`, `main.cpp`)](#phần-7-tầng-giao-diện-console--qt6-gui-ui-maincpp)
8. [Phần 8: Hệ thống Build (`CMakeLists.txt`, `Makefile`) & Kiểm thử (`tests/`)](#phần-8-hệ-thống-build-cmakeliststxt-makefile--kiểm-thử-tests)

---

## PHẦN 1: KIẾN TRÚC TỔNG THỂ, TÊN THƯ MỤC (FOLDER) & TÊN FILE

### Câu 1.1: Tại sao dự án lại chia thành các thư mục `include/`, `sources/`, `data/`, `python/`, `tests/`? Đặt chung hết vào một thư mục có được không?
* **Giải thích:**
  * `include/`: Chỉ chứa các file tiêu đề (`.h`, `.hpp`) để khai báo giao diện lớp (Class Declaration).
  * `sources/`: Chỉ chứa các file cài đặt (`.cpp`) định nghĩa thân hàm (Implementation).
  * `data/`: Chứa dữ liệu lưu trữ dạng text/CSV/JSON (`accounts.txt`, `customers.txt`, `blacklist.txt`, `transactions.csv`, `admin.txt`, `model_weights.json`).
  * `python/`: Chứa script huấn luyện mô hình Học máy (`train_model.py`).
  * `tests/`: Chứa mã nguồn kiểm thử tự động.
* **Đổi / Viết cách khác được không?**
  * *Hỏi: "Gộp hết `.h` và `.cpp` vào chung một thư mục `src/` được không?"*
    * **Trả lời:** **Được** về mặt kỹ thuật, nhưng khi dự án có hơn 30 file, việc gộp chung sẽ làm rối cấu trúc và khó quản lý đường dẫn `#include`. Tách `include/` và `sources/` giúp khi biên dịch chỉ cần truyền cờ `-Iinclude` là mọi file `.cpp` đều tìm thấy header sạch sẽ (ví dụ `#include "bll/TransactionService.h"`).
  * *Hỏi: "Đổi tên thư mục `sources` thành `src`, `include` thành `inc` được không?"*
    * **Trả lời:** **Được**, miễn là cập nhật lại đường dẫn tương ứng trong `CMakeLists.txt` (dòng `file(GLOB_RECURSE CORE_SRCS ...)`), `Makefile`, và cờ `-Iinc` khi biên dịch.

### Câu 1.2: Ý nghĩa tên các thư mục con `core/`, `dsa/`, `dal/`, `engine/`, `bll/`, `ui/` là gì?
* **`core/`** (*models* & *common*): Chứa các thực thể nghiệp vụ cốt lõi (`Account`, `Customer`, `Transaction`, `Device`, `Location`, `Merchant`, `PaymentMethod`, `FraudAlert`, `RiskAssessment`) và các kiểu dùng chung (`Types.h`).
* **`dsa/`** (*Data Structures & Algorithms*): Chứa các cấu trúc dữ liệu tự cài đặt (`vector.h`, `deque.h`, `queue.h`, `priorityqueue.h`).
* **`dal/`** (*Data Access Layer*): Tầng truy xuất dữ liệu — chịu trách nhiệm đọc/ghi file ở thư mục `data/` (`AccountDAL`, `CustomerDAL`, `TransactionDAL`).
* **`engine/`**: Bộ máy tính toán cốt lõi — chứa các luật gian lận (`rules/`), bộ trích xuất đặc trưng (`FeatureExtractor`), bộ dự đoán ML (`NativeMLPredictor`), `RiskEngine` và `DecisionEngine`.
* **`bll/`** (*Business Logic Layer*): Tầng điều phối nghiệp vụ (`TransactionService`, `AuthService`) — kết nối `UI`, `DAL` và `Engine`.
* **`ui/`** (*User Interface*): Tầng giao diện gồm bản Console (`ConsoleUI`) và bản đồ họa Qt6 (`MainWindow`, `LoginDialog`, `BackendBridge`, `CustomWidgets`, `NeonTheme`, `I18n`).

### Câu 1.3: Tại sao một số file lại đặt tên chữ thường (`device.cpp`, `location.cpp`, `vector.h`) còn một số file lại viết hoa PascalCase (`Account.cpp`, `TransactionService.h`, `MainWindow.h`)? Đổi thống nhất hết được không?
* **Trả lời:** Việc không đồng bộ chữ hoa/thường xuất phát từ quá trình làm việc nhóm nhiều thành viên (mỗi thành viên phụ trách module riêng).
* **Trên Windows vs Linux:** Windows **không phân biệt hoa thường** trong tên file (`#include "core/models/location.h"` và `"core/models/Location.h"` đều mở được file `Location.h`). Tuy nhiên, **trên Linux/macOS sẽ báo lỗi biên dịch ngay** nếu `#include` không khớp chính xác từng chữ hoa/thường với tên file thực tế trên đĩa.
* **Đổi được không?** **Nên đổi cho thống nhất** (ví dụ chuẩn PascalCase cho file chứa Class như `Device.cpp`, `Location.cpp`, và sửa lại các dòng `#include` tương ứng + cập nhật `CMakeLists.txt`/`Makefile`).

### Câu 1.4: Tại sao dùng `#pragma once` ở đầu các file `.h`, thay bằng `#ifndef ... #define ... #endif` được không?
* Trong dự án đang dùng cả hai: đa số dùng `#pragma once` (như `Account.h`, `TransactionService.h`), còn các file Qt UI dùng Include Guard truyền thống (`#ifndef EPFD_UI_MAINWINDOW_H ...` trong `MainWindow.h`, `BackendBridge.h`).
* **Đổi qua lại được không?** **Được**.
  * `#pragma once`: Ngắn gọn, tránh gõ nhầm tên macro, được hầu hết trình biên dịch hiện đại (GCC, Clang, MSVC) hỗ trợ.
  * `#ifndef ... #define ... #endif`: Chuẩn C++ thuần túy (portable 100%), nhưng dài dòng hơn và dễ trùng tên macro nếu copy-paste.

---

## PHẦN 2: CẤU TRÚC DỮ LIỆU TỰ CÀI ĐẶT (`include/dsa/`)

### Câu 2.1: Tại sao trong thư mục `include/dsa/` chỉ có file `.h` mà không có file `.cpp` trong `sources/`? Tách ra file `.cpp` được không?
* **Giải thích:** Các lớp `Vector<T>`, `Deque<T>`, `Queue<T>`, `PriorityQueue<T>` đều là **Class Template**. Trình biên dịch C++ cần thấy toàn bộ phần định nghĩa hàm của template tại thời điểm khởi tạo kiểu (instantiation) ở các file gọi nó.
* **Tách ra `.cpp` được không?** Nếu tách bình thường ra `.cpp` mà không dùng kỹ thuật *explicit template instantiation* hoặc `#include` file `.tpp`, linker sẽ báo lỗi `undefined reference`. Vì vậy, viết toàn bộ trong `.h` là cách chuẩn và phổ biến nhất cho template trong C++.

### Câu 2.2: Giải thích từng dòng quan trọng trong `include/dsa/vector.h`
* **`T* data; int size_; int capacity_;`**: Con trỏ mảng động trên Heap, số phần tử hiện có (`size_`) và sức chứa tối đa đã cấp phát (`capacity_`).
* **Hàm `grow()`:** `reserve((capacity_ == 0) ? 1 : capacity_ * 2);` — Chiến lược nhân đôi dung lượng (Amortized $O(1)$ cho `push_back`).
* **Trong `push_back(const T& value)`:**
  ```cpp
  T val = value; // Copy trước khi gọi grow()
  grow();
  this->data[this->size_++] = val;
  ```
  * *Tại sao phải copy ra biến tạm `T val = value` trước khi gọi `grow()`?*
    * **Trả lời:** Để tránh lỗi **dangling reference** (tham chiếu treo) khi người dùng truyền vào phần tử nằm chính trong vector đó, ví dụ `v.push_back(v[0]);`. Nếu `grow()` xóa mảng cũ `delete[] data` trước khi gán, `value` sẽ trỏ vào vùng nhớ đã giải phóng!
* **Quy tắc bộ ba (Rule of Three):** `~Vector()`, Copy Constructor `Vector(const Vector& other)`, và `operator=`.
  * *Nếu bỏ Copy Constructor hoặc `operator=` đi thì sao?*
    * **Trả lời:** Trình biên dịch tự sinh copy nông (shallow copy), dẫn đến 2 đối tượng `Vector` cùng trỏ vào 1 vùng nhớ `data` $\rightarrow$ khi hủy sẽ bị **Double Free** (crash chương trình).

### Câu 2.3: Trong `include/dsa/deque.h`, thuật toán mảng vòng (Circular Array) hoạt động như thế nào?
* **Thuộc tính:** `capacity` (mặc định 8), `frontIndex` (vị trí phần tử đầu), `count` (số lượng phần tử hiện tại).
* **Công thức truy cập phần tử thứ `i`:** `data[(frontIndex + i) % capacity]`.
* **Công thức `push_back`:** `int index = (frontIndex + count) % capacity;`.
* **Công thức `push_front`:** `int index = (frontIndex - 1 + capacity) % capacity;` — Cộng thêm `capacity` trước khi chia lấy dư `%` để tránh chỉ số bị âm khi `frontIndex == 0`.
* **Lưu ý lỗi nhỏ cần biết khi vấn đáp:** Trong `push_front` của `deque.h` hiện tại, `data[index] = value; count++;` nhưng chưa cập nhật `frontIndex = index;` (nếu thầy/cô hỏi đọc kỹ code thì nhận xét thẳng thắn: có thể sửa thêm `frontIndex = index;` để `push_front` chuẩn xác hoàn toàn; hiện tại trong dự án mới dùng `push_back` và `pop_front` cho Sliding Window nên chưa chạm bug này).
* **Dùng `std::deque` của STL thay cho `Deque` tự viết được không?**
  * **Trả lời:** Về mặt chạy thực tế thì được (và thực tế `FeatureExtractor` & `VelocityRule` đang dùng `std::deque`), nhưng theo tiêu chí chấm điểm PBL 2, việc tự cài đặt `Deque` và `PriorityQueue` chứng minh khả năng hiểu bản chất cấp phát bộ nhớ và độ phức tạp $O(1)$ khi trượt cửa sổ.

### Câu 2.4: Trong `include/dsa/queue.h`, tại sao không viết mảng mới mà lại bọc `Deque<T> data;` bên trong?
* **Giải thích:** Đây là mẫu thiết kế **Adapter (Container Adapter)** — giống hệt cách `std::queue` trong C++ STL bọc `std::deque`.
* `EnQueue(value)` gọi `data.push_back(value)` ($O(1)$).
* `DeQueue()` gọi `data.pop_front()` ($O(1)$).
* **Đổi tên `EnQueue` / `DeQueue` thành `push` / `pop` được không?** **Được**, nhưng cần sửa đồng bộ mọi nơi gọi nó.

### Câu 2.5: Trong `include/dsa/priorityqueue.h`, đây là Min-Heap hay Max-Heap? Điều kiện để `PriorityQueue<RiskAssessment>` hoạt động là gì?
* **Giải thích:**
  * Nhìn dòng 18: `if (heap[p] < heap[index]) swap(heap[p], heap[index]);` $\rightarrow$ Phần tử lớn hơn được đẩy lên cha $\rightarrow$ Đây là **Max-Heap** (giao dịch có điểm rủi ro cao nhất nằm ở `top()`).
  * `heapifyUp` có độ phức tạp $O(\log N)$, `heapifyDown` có độ phức tạp $O(\log N)$, `top()` là $O(1)$.
* **Điều kiện bắt buộc với kiểu `T` (ví dụ `RiskAssessment`):**
  * Kiểu `T` bắt buộc phải nạp chồng toán tử `operator<` (hoặc có thể so sánh `<`), vì bên trong `heapifyUp` và `heapifyDown` dùng `heap[p] < heap[index]`. Trong `RiskAssessment.h` phải có `bool operator<(const RiskAssessment& other) const` so sánh `combined_score` (hoặc các tiêu chí ưu tiên).
* **Viết `PriorityQueue` bằng `std::vector` thay cho `Vector<T>` được không?** **Được**, nhưng dùng `Vector<T>` tự viết giúp 100% cấu trúc dữ liệu hàng đợi ưu tiên không phụ thuộc container STL.

---

## PHẦN 3: TẦNG CORE MODELS & TYPES (`include/core/`, `sources/core/`)

### Câu 3.1: Trong `include/core/common/Types.h`, tại sao lại dùng `enum class` mà không dùng `enum` thường?
* **Trả lời:**
  * `enum class` (Scoped Enum trong C++11/17) tránh xung đột tên giữa các enum (ví dụ `ACTIVE` có thể tồn tại ở cả `AccountStatus::ACTIVE` và `MerchantStatus::ACTIVE`).
  * Không tự động ép kiểu ngầm sang `int` gây lỗi logic. Khi muốn ép sang `int` để lưu file phải viết tường minh `static_cast<int>(status)`.
* **Dùng `enum` thường hoặc hằng số `const int` được không?** Không nên, vì `MerchantStatus::ACTIVE` và `AccountStatus::ACTIVE` sẽ trùng tên ngay lập tức gây lỗi biên dịch.
* **Tại sao lại có `using Timestamp = std::chrono::system_clock::time_point;`?** Tạo bí danh kiểu (Type Alias) cho ngắn gọn, dễ đọc, và nếu sau này đổi sang `steady_clock` hay kiểu thời gian khác chỉ cần sửa 1 dòng tại `Types.h`.

### Câu 3.2: Giải thích các hàm chuyển đổi `toString(...)` và `operator<<` trong `Types.h` / `Types.cpp`. Tại sao có hàm trả về `std::string_view`, có hàm trả về `std::string`?
* `std::string_view` (C++17) chỉ trỏ tới chuỗi hằng (string literal) nằm trong vùng nhớ tĩnh, **không cấp phát bộ nhớ Heap**, tốc độ cực nhanh.
* `std::string` tạo bản sao chuỗi mới (tốn bộ nhớ hơn một chút nhưng an toàn khi nối chuỗi).
* **Đổi tất cả về `std::string` hoặc `std::string_view` được không?** **Được**, miễn đồng bộ khai báo giữa `.h` và `.cpp`.

### Câu 3.3: Lớp `Account` (`Account.h` / `Account.cpp`) — Giải thích từng phương thức và câu hỏi biến thể
* **Thuộc tính:** `account_id`, `customer_id`, `balance{0.0}`, `currency{"USD"}`, `status{AccountStatus::ACTIVE}`, `created_at`.
* **Tại sao tham số trong constructor & setter đều dùng `const std::string&`?**
  * Truyền tham chiếu hằng (`const &`) để **tránh copy chuỗi không cần thiết** (tối ưu hiệu năng) và `const` đảm bảo hàm không sửa dữ liệu gốc người gọi truyền vào.
  * *Truyền `std::string` (theo giá trị) được không?* Được, nhưng chậm hơn vì phải cấp phát và sao chép chuỗi.
* **Tại sao các hàm `getBalance()`, `isActive()`, `hasSufficientBalance()` có từ khóa `const` ở cuối?**
  * Khẳng định đây là hàm chỉ đọc, không làm thay đổi bất kỳ thuộc tính nào của đối tượng `Account`. Nhờ có `const`, ta mới gọi được các hàm này trên một đối tượng `const Account&`.
* **Trong `withdraw(double amount)`:** Tại sao trả về `bool` còn `deposit(double amount)` trả về `void`?
  * Rút tiền có thể thất bại (nếu `amount <= 0`, tài khoản bị khóa/đóng băng, hoặc không đủ số dư) nên trả về `bool` để tầng BLL biết giao dịch rút có thành công không.

### Câu 3.4: Lớp `Location` (`Location.h` / `location.cpp`) — Thuật toán Haversine hoạt động ra sao?
* **Hàm `distanceTo(const Location& other) const`:**
  * Bước 1: Kiểm tra `!isValid() || !other.isValid()` $\rightarrow$ ném `std::invalid_argument`.
  * Bước 2: Quy đổi độ sang radian: `lat * M_PI / 180.0` (với `M_PI = acos(-1.0)`).
  * Bước 3: Áp dụng công thức **Haversine** tính khoảng cách đường chim bay trên mặt cầu Trái Đất với bán kính `R = 6371.0` km:
    $$a = \sin^2\left(\frac{\Delta\phi}{2}\right) + \cos(\phi_1)\cos(\phi_2)\sin^2\left(\frac{\Delta\lambda}{2}\right), \quad c = 2 \cdot \text{atan2}(\sqrt{a}, \sqrt{1-a}), \quad d = R \cdot c$$
* **Dùng công thức Euclid $\sqrt{(x_2-x_1)^2 + (y_2-y_1)^2}$ thay cho Haversine được không?**
  * **Không chính xác**, vì Trái Đất hình cầu, chênh lệch 1 độ kinh tuyến ở xích đạo khác hoàn toàn ở gần cực. Dùng Haversine là chuẩn thực tế cho hệ thống GIS và chống gian lận.

### Câu 3.5: Lớp `PaymentMethod` (`PaymentMethod.h` / `PaymentMethod.cpp`) — Thuật toán Luhn & Che số thẻ (PAN Masking)
* **`validateLuhn(const std::string& raw_pan)`:**
  * Lọc chỉ lấy ký tự số `'0'..'9'`, kiểm tra độ dài thẻ hợp lệ từ 13 đến 19 số.
  * Duyệt từ phải sang trái (`i = length - 1` về `0`), các chữ số ở vị trí chẵn tính từ phải (biến `alternate`) được nhân đôi (`n *= 2`); nếu `n > 9` thì trừ đi 9 (`n -= 9`).
  * Cộng tổng tất cả lại, thẻ hợp lệ khi `sum % 10 == 0`.
* **`maskPan(const std::string& raw_pan)`:**
  * Giữ lại 6 số đầu (`card_bin` — mã ngân hàng phát hành) và 4 số cuối (`last4`), toàn bộ phần ở giữa thay bằng dấu `'*'` (ví dụ `411111******1111`).
  * *Tại sao không lưu luôn số thẻ đầy đủ `raw_pan` vào thuộc tính của `PaymentMethod`?*
    * **Trả lời:** Để tuân thủ chuẩn bảo mật dữ liệu thẻ thanh toán **PCI-DSS** — không lưu trữ số thẻ gốc dạng plaintext trong bộ nhớ hoặc log.
* **Tại sao `createBankTransfer` và `createEWallet` là hàm `static`?**
  * Đây là **Static Factory Method**, giúp tạo đối tượng `PaymentMethod` cho chuyển khoản hoặc ví điện tử rõ ràng về ngữ nghĩa mà không cần nhớ thứ tự tham số constructor của thẻ tín dụng.

### Câu 3.6: Lớp `Device` (`Device.h` / `device.cpp`)
* **`is_Safe()`:** `return !is_hacker && !is_virtual;` (phải dùng `&&`, nếu dùng `||` sẽ sai logic De Morgan: thiết bị bị root nhưng không phải máy ảo lại bị coi là an toàn!).
* **`isHighRisk()`:** `return is_virtual || is_hacker;`.

### Câu 3.7: Lớp `Transaction` (`Transaction.h` / `Transaction.cpp`) — Vòng đời trạng thái (State Machine)
* **Các trạng thái chuyển đổi:** `approve()`, `sendToReview()`, `challenge()`, `reject()`, `settle()`, `chargeback()`, `dispute()`.
* **Tại sao không dùng mỗi hàm `SetStatus()` mà phải viết riêng `approve()`, `reject()`, `settle()`?**
  * **Trả lời:** Để kiểm soát **chuyển đổi trạng thái hợp lệ (State Transition Validation)**. Ví dụ `settle()` chỉ cho phép chuyển sang `SUCCESS` khi giao dịch đang ở trạng thái `APPROVED` (không thể `settle()` một giao dịch đã bị `BLOCKED`).
* **Trong `SetAmount(double amount)`:** Nếu `amount <= 0.0` thì ném ngoại lệ `std::invalid_argument`. Khi khởi tạo bằng constructor có tham số, gọi luôn `SetAmount(amount)` để tái sử dụng logic kiểm tra (tránh lặp code).

### Câu 3.8: Lớp `FraudAlert` & `RiskAssessment`
* **`FraudAlert::isCritical()`:** Kiểm tra `severity == RiskLevel::CRITICAL`.
* **`RiskAssessment`:** Lưu tổng hợp kết quả thẩm định gồm `rule_score`, `ml_score`, `combined_score`, `risk_level`, `decision`, danh sách `alerts`, danh sách `reasons`.
* **Lưu ý tên hàm:** Cần đảm bảo mọi chỗ gọi đều thống nhất dùng `toString()` (không lẫn lộn với `getSummary()`).

---

## PHẦN 4: ĐỘNG CƠ PHÁT HIỆN GIAN LẬN (`include/engine/`, `sources/engine/`)

### Câu 4.1: Mô hình Design Pattern nào được dùng cho các luật gian lận (`IFraudRule`)? Tại sao lại dùng?
* **Pattern:** **Strategy Pattern** (mẫu thiết kế Chiến lược).
* **`IFraudRule` (`include/engine/rules/IFraudRule.h`):** Là lớp trừu tượng (Interface) có hàm thuần ảo:
  `virtual bool evaluate(const Transaction& tx, const Customer& customer, FraudAlert& out_alert) = 0;`
* **4 lớp con kế thừa:** `VelocityRule`, `HighAmountRule`, `BlacklistRule`, `DeviceRiskRule`.
* **Lợi ích:** `RiskEngine` chỉ cần giữ danh sách `std::vector<IFraudRule*> rules;`. Khi muốn thêm luật thứ 5 (ví dụ `GeoVelocityRule`), chỉ cần tạo class mới kế thừa `IFraudRule` và gọi `registerRule()`, **không cần sửa code của `RiskEngine`** (đáp ứng nguyên lý **Open/Closed Principle** trong SOLID).

### Câu 4.2: Tại sao `IFraudRule` phải có `virtual ~IFraudRule() = default;`? Nếu bỏ chữ `virtual` thì hậu quả gì xảy ra?
* **Trả lời:** Trong `RiskEngine::~RiskEngine()`, ta duyệt mảng con trỏ lớp cha `IFraudRule*` và gọi `delete rules[i];`.
* Nếu destructor của lớp cha **không có `virtual`**, C++ chỉ gọi destructor của `IFraudRule` mà **không gọi destructor của lớp con** (ví dụ `VelocityRule` có `std::deque` hoặc `BlacklistRule` có `unordered_map`), gây **rò rỉ bộ nhớ (Memory Leak)**.

### Câu 4.3: Viết `std::vector<IFraudRule>` (lưu trực tiếp đối tượng) thay cho `std::vector<IFraudRule*>` (con trỏ) được không?
* **Không được!**
  1. `IFraudRule` là lớp trừu tượng (có hàm thuần ảo `= 0`), không thể tạo đối tượng trực tiếp.
  2. Kể cả nếu không thuần ảo, lưu theo giá trị sẽ gây hiện tượng **Object Slicing** (cắt xén đối tượng) — mất toàn bộ thuộc tính và hàm ghi đè của lớp con, mất luôn tính Đa hình (Polymorphism).
* *Đổi sang `std::unique_ptr<IFraudRule>` được không?* **Được**, thậm chí an toàn hơn về mặt quản lý bộ nhớ (Smart Pointer tự giải phóng, không lo quên `delete` trong `~RiskEngine()`). Nhưng dùng raw pointer `IFraudRule*` kết hợp tự `delete` giúp thể hiện rõ kỹ năng quản lý bộ nhớ thủ công trong môn C++ cơ sở.

### Câu 4.4: Giải thích hoạt động chi tiết của từng Luật (Rules)
1. **`VelocityRule` (`VelocityRule.cpp`):**
   * Dùng **Cửa sổ trượt thời gian (Sliding Window)** với `sliding_window`.
   * Vòng lặp `while (!sliding_window.empty())` tính `diff = now - sliding_window.front()` theo giây. Nếu `diff > window_duration.count()` thì `pop_front()` loại bỏ giao dịch quá hạn.
   * Đẩy `now` vào cuối (`push_back`), nếu `sliding_window.size() > max_transactions` $\rightarrow$ tạo `FraudAlert` mức `HIGH` và trả về `true`.
2. **`HighAmountRule` (`HighAmountRule.cpp`):**
   * Kiểm tra `tx.GetAmount() >= max_amount_threshold` (mặc định `3000.0`).
   * *Hỏi: "Tham số `multiplier` trong constructor dùng để làm gì?"* — Thiết kế dự phòng để so sánh số tiền giao dịch vượt quá `multiplier` lần mức chi tiêu trung bình lịch sử của khách hàng.
3. **`BlacklistRule` (`BlacklistRule.cpp`):**
   * Dùng `std::unordered_map` lưu `blacklisted_ips` và `blacklisted_accounts` (hoặc số thẻ) để tra cứu với độ phức tạp trung bình **$O(1)$**.
   * Mức độ cảnh báo: `RiskLevel::CRITICAL` $\rightarrow$ kích hoạt chặn ngay lập tức.
   * *Đổi `unordered_map` sang `vector` rồi duyệt vòng `for` được không?* Được, nhưng độ phức tạp tăng từ $O(1)$ lên $O(N)$, chậm khi danh sách đen lên tới hàng trăm nghìn mục.
4. **`DeviceRiskRule` (`DeviceRiskRule.cpp`):**
   * Kiểm tra `dev.GetIs_Virtual() || dev.GetIs_Hacker()`.
   * Nếu `dev.GetIs_Hacker()` $\rightarrow$ mức `CRITICAL`; nếu chỉ là máy ảo `is_virtual` $\rightarrow$ mức `HIGH`.

### Câu 4.5: Giải thích `RiskEngine.cpp` — Công thức tính điểm rủi ro tổng hợp
* **Trọng số mặc định (`RiskPolicy`):**
  * `weight_rules = 0.5` (50%)
  * `weight_ml = 0.4` (40%)
  * `weight_profile = 0.1` (10%)
* **Quy trình trong `assessRisk`:**
  1. Chạy vòng lặp qua tất cả `rules`, cộng dồn `raw_rule_score`.
  2. Chuẩn hóa điểm luật: `normalized_rule_score = (raw_rule_score > 100.0) ? 100.0 : raw_rule_score;` (không vượt quá 100).
  3. Lấy điểm nền khách hàng: `profile_score = customer.getBaselineRiskScore();`.
  4. Tính điểm tổng hợp:
     $$\text{combined\_score} = 0.5 \times \text{rule\_score} + 0.4 \times \text{ml\_score} + 0.1 \times \text{profile\_score}$$
  5. Kẹp giá trị trong đoạn `[0.0, 100.0]` và gọi `policy.determineRiskLevel(combined_score)`.
* **Tại sao `RiskEngine` có 2 hàm `assessRisk` cùng tên (Overloading)?**
  * Bản 2 tham số `(tx, customer)`: Tự động gọi `feature_extractor.extract(tx, customer)` và `ml_predictor.predictScore(features)` (chạy tự chủ).
  * Bản 3 tham số `(tx, customer, ml_score)`: Cho phép truyền điểm ML thủ công từ ngoài vào để dễ viết Unit Test cô lập từng phần.

### Câu 4.6: Giải thích `DecisionEngine.cpp` — Tại sao phải có `checkEmergencyBlock`?
* **Ngưỡng quyết định mặc định (`DecisionPolicy`):**
  * $\le 39.99$: `APPROVE` (Chấp thuận)
  * $\le 59.99$: `CHALLENGE` (Yêu cầu OTP / 3DS)
  * $\le 79.99$: `REVIEW` (Chuyển chuyên viên thẩm định)
  * $\ge 80.0$: `BLOCK` (Từ chối)
* **Cơ chế Phủ quyết khẩn cấp (`checkEmergencyBlock`):**
  * Kiểm tra trước khi xét điểm trung bình cộng: Nếu `customer.getRiskTier() == CustomerRiskTier::BANNED` hoặc có bất kỳ cảnh báo nào có `alerts[i].isCritical() == true` $\rightarrow$ lập tức trả về `DecisionAction::BLOCK`.
  * *Tại sao cần cơ chế này?* Giả sử `BlacklistRule` (50 điểm, `CRITICAL`) kích hoạt nhưng `ml_score = 0` và `profile_score = 0` $\rightarrow$ `combined_score` chỉ là `0.5 * 50 = 25.0` ($\le 39.99$). Nếu không có `checkEmergencyBlock`, giao dịch từ tài khoản/IP bị cấm vẫn bị `APPROVE`! Đây là lỗ hổng nghiệp vụ cực kỳ nguy hiểm mà `checkEmergencyBlock` giải quyết triệt để.

### Câu 4.7: Giải thích `FeatureExtractor.cpp` & `NativeMLPredictor.cpp`
* **`FeatureExtractor::extract`:** Trả về vector 4 số thực đúng thứ tự mà mô hình Python đã huấn luyện:
  1. `amount`: `tx.GetAmount()`
  2. `velocity_count`: Số giao dịch trong 60s gần nhất (dùng `sliding_window`).
  3. `geo_distance_km`: Khoảng cách `tx_loc.distanceTo(home_loc)` (bằng 0.0 nếu tọa độ chưa hợp lệ).
  4. `is_device_risk`: `1.0` nếu thiết bị có rủi ro, ngược lại `0.0`.
* **`NativeMLPredictor::predictProbability`:**
  * Tính tổ hợp tuyến tính: $z = \text{bias} + \sum_{i=0}^{n-1} w_i \cdot x_i$.
  * Áp dụng hàm Sigmoid: $P = \frac{1}{1 + e^{-z}}$ (`1.0 / (1.0 + std::exp(-z))`).
  * Hàm `predictScore` nhân `P * 100.0` để quy đổi xác suất $[0, 1]$ sang thang điểm $[0, 100]$.
* **Tại sao trong `loadModel()` lại tự parse JSON bằng `std::ifstream` + `find` + `stod` mà không dùng thư viện `nlohmann/json`?**
  * **Trả lời:** Để giữ cho Core C++ **không phụ thuộc thư viện bên thứ ba** (zero external dependencies), dễ biên dịch thuần bằng `g++` trên mọi máy sinh viên và giảng viên mà không cần cài đặt thêm vcpkg/Conan. Tuy nhiên cách parse thủ công đòi hỏi file `model_weights.json` phải giữ đúng format xuống dòng chuẩn.

---

## PHẦN 5: MACHINE LEARNING & PYTHON (`python/`, `data/model_weights.json`)

### Câu 5.1: Tại sao không gọi thẳng Python từ C++ mỗi lần có giao dịch (ví dụ dùng `system("python predict.py")`) mà lại huấn luyện ở Python rồi xuất `model_weights.json` cho C++?
* **Trả lời:**
  * Mở một tiến trình Python (`system(...)`) cho mỗi giao dịch tốn hàng trăm mili-giây (rất chậm, không đáp ứng hệ thống thanh toán thời gian thực).
  * Huấn luyện offline bằng `scikit-learn` ở Python, trích xuất `coef_` (weights) và `intercept_` (bias) ra file `data/model_weights.json`, sau đó C++ chỉ cần làm phép nhân cộng và hàm `exp()` trong **vài micro-giây**.

### Câu 5.2: Giải thích các dòng quan trọng trong `python/train_model.py`
* `LogisticRegression(class_weight='balanced', max_iter=1000)`:
  * *Tại sao dùng `class_weight='balanced'`?* Trong dữ liệu thanh toán thực tế, số giao dịch gian lận rất ít (mất cân bằng dữ liệu - Imbalanced Dataset). Nếu không cân bằng trọng số, mô hình sẽ đoán tất cả là "hợp lệ" để đạt độ chính xác ảo 99% nhưng không bắt được gian lận.
* `train_test_split(..., stratify=y)`: Chia tập train/test (80/20) nhưng giữ nguyên tỷ lệ nhãn gian lận ở cả 2 tập.
* `roc_auc_score(y_test, y_pred_prob)`: Dùng chỉ số **ROC-AUC** thay vì chỉ dùng Accuracy để đánh giá khả năng phân tách 2 lớp của mô hình trên dữ liệu mất cân bằng.

---

## PHẦN 6: TẦNG TRUY XUẤT DỮ LIỆU (`dal/`) & NGHIỆP VỤ (`bll/`)

### Câu 6.1: Tại sao lại đổi tên từ `Repo` (`AccountRepo`, `CustomerRepo`) sang `DAL` (`AccountDAL`, `CustomerDAL`, `TransactionDAL`)? Khác nhau thế nào?
* **Trả lời:** Về bản chất kỹ thuật, cả Repository Pattern và DAL đều đóng gói việc đọc/ghi dữ liệu. Đổi tên sang `DAL` (*Data Access Layer*) giúp đồng bộ hoàn toàn tên gọi theo mô hình kiến trúc **3 lớp chuẩn (UI – BLL – DAL)** được trình bày trong báo cáo PBL 2.

### Câu 6.2: Trong `AccountDAL`, `CustomerDAL`, `TransactionDAL`, tại sao lại lưu file text bằng dấu phân cách `|` (pipe) và `,` mà không dùng JSON hay SQLite?
* **Trả lời:**
  * Dấu `|` ít khi xuất hiện trong tên người, email hay địa chỉ (khác với dấu `,` dễ đụng độ khi chuỗi có dấu phẩy).
  * Lưu file `.txt` / `.csv` dễ dàng mở kiểm tra trực tiếp bằng mắt thường, dễ sửa dữ liệu test khi demo, và đọc ghi cực nhanh chỉ bằng `std::getline(ss, field, '|')` của thư viện chuẩn C++.
  * *Đổi sang SQLite được không?* Được, nhờ tách riêng tầng DAL nên nếu sau này nâng cấp lên SQLite chỉ cần viết lại phần cài đặt bên trong các file `.cpp` của `dal/`, tầng BLL và Engine không bị ảnh hưởng gì.

### Câu 6.3: Tại sao thời gian `created_at` khi lưu xuống file lại ép thành số nguyên `long long` (Unix Epoch Seconds)?
* **Trả lời:** `Timestamp` (`std::chrono::system_clock::time_point`) là kiểu đối tượng thời gian trong C++ không ghi trực tiếp ra file text được. Quy đổi sang số giây tính từ mốc `1970-01-01` (`duration_cast<seconds>(t.time_since_epoch()).count()`) giúp lưu gọn nhẹ chỉ bằng 1 con số, không phụ thuộc múi giờ (timezone) hay định dạng ngày tháng `dd/mm/yyyy` vs `mm/dd/yyyy`, khi đọc lại chỉ cần `Timestamp(std::chrono::seconds(val))`.

### Câu 6.4: Giải thích luồng xử lý giao dịch trong `TransactionService::processTransaction` (`sources/bll/TransactionService.cpp`)
1. **Bước 1–3 (Validation & Account Check):** Kiểm tra `amount > 0`, tìm `Account` và `Customer` qua `account_dal` / `customer_dal`, kiểm tra `acc.isActive()` và `acc.hasSufficientBalance()`. Nếu sai $\rightarrow$ `tx.reject()` và trả về ngay (không cần tốn tài nguyên chạy Engine).
2. **Bước 4 (`RiskEngine`):** Gọi `risk_engine.assessRisk(tx, cust)`.
3. **Bước 5 (`DecisionEngine`):** Gọi `decision_engine.decide(tx, cust, assessment)` và gán ngược `assessment.setDecision(action)`.
4. **Bước 6 (Thực thi tài chính & Hàng đợi ưu tiên):**
   * `APPROVE`: Gọi `acc.withdraw(tx.GetAmount())`, `tx.approve()`, và đồng bộ `account_dal.saveToFile(...)`.
   * `CHALLENGE` / `REVIEW` / `BLOCK`: Đẩy biên bản `assessment` vào `review_queue` (`PriorityQueue<RiskAssessment>`) để chuyên viên rà soát từ giao dịch rủi ro cao nhất xuống thấp nhất.
5. **Bước 7:** Lưu giao dịch vào `transaction_history`.

### Câu 6.5: Trong `AuthService` (`include/bll/AuthService.h`), việc lưu mật khẩu dạng chữ rõ (`admin123`) trong `data/admin.txt` có an toàn không?
* **Trả lời thẳng thắn khi vấn đáp:** Trong phạm vi đồ án PBL 2 mô phỏng, việc lưu plaintext trong `admin.txt` giúp dễ cấu hình và demo đăng nhập. Trong hệ thống thực tế (Production), mật khẩu bắt buộc phải băm một chiều (ví dụ SHA-256 hoặc bcrypt kèm Salt) trước khi lưu xuống file/DB.

---

## PHẦN 7: TẦNG GIAO DIỆN CONSOLE & QT6 GUI (`ui/`, `main.cpp`)

### Câu 7.1: Tại sao trong dự án lại có tận 2 hàm `main()` — một ở `sources/main.cpp` và một ở `sources/ui/main_gui.cpp`? Có bị lỗi `multiple definition of main` không?
* **Giải thích:** Không bị lỗi vì khi cấu hình trong `CMakeLists.txt`:
  * Target `epfd_app` (bản Console) chỉ link `epfd_core` + `sources/main.cpp`.
  * Target `epfd_gui` (bản Qt6 GUI) chỉ link `epfd_core` + `sources/ui/main_gui.cpp` (+ `MainWindow.cpp`, `LoginDialog.cpp`).
  * Cả hai bản giao diện dùng chung **100% lõi nghiệp vụ `epfd_core`**, chứng minh kiến trúc tách biệt giao diện khỏi nghiệp vụ rất tốt.

### Câu 7.2: Vai trò của `include/ui/BackendBridge.h` trong bản Qt6 GUI là gì?
* **Giải thích:** Làm lớp cầu nối (Adapter) chuyển đổi giữa kiểu dữ liệu C++ thuần (`std::string`, `std::vector`, `Transaction`, `RiskAssessment`) của tầng `bll`/`dal` sang kiểu dữ liệu của Qt (`QString`, `QVector`, `TransactionRowRecord`) để hiển thị lên bảng `QTableWidget` và biểu đồ.
* **Hàm `resolveEpfdDataPath(filename)`:** Tự động dò tìm thư mục `data/` ở nhiều cấp (`./data`, `../data`, `../../data`) để dù chạy `epfd_gui.exe` từ thư mục gốc hay từ bên trong `build_gui/`, chương trình vẫn tìm đúng file dữ liệu.

### Câu 7.3: Trong `MainWindow.h` và `LoginDialog.h`, macro `Q_OBJECT`, `signals:`, `private slots:` là gì?
* **`Q_OBJECT`:** Macro bắt buộc của Qt để kích hoạt **Meta-Object System** (MOC — Meta-Object Compiler, được bật bằng `set(CMAKE_AUTOMOC ON)` trong `CMakeLists.txt`), cho phép class sử dụng cơ chế Signal/Slot.
* **Signal & Slot:** Cơ chế giao tiếp hướng sự kiện của Qt. Ví dụ trong `main_gui.cpp`:
  ```cpp
  QObject::connect(&mainWin, &MainWindow::logoutRequested, [&]() { ... });
  ```
  Khi người dùng bấm Đăng xuất trong `MainWindow`, nó phát tín hiệu `logoutRequested()`, vòng lặp ở `main_gui.cpp` bắt được và mở lại `LoginDialog`.

### Câu 7.4: Các file `NeonTheme.h`, `I18n.h`, `CustomWidgets.h` dùng để làm gì?
* `NeonTheme.h`: Chứa bộ stylesheet (QSS) định nghĩa bảng màu giao diện tối (Dark/Neon theme) cho toàn bộ `QApplication`.
* `I18n.h` (*Internationalization*): Hỗ trợ chuyển đổi ngôn ngữ song ngữ Việt / Anh động trên giao diện qua nút `btnLang_` và hàm `retranslateUi()`.
* `CustomWidgets.h`: Tự vẽ các widget đồ họa tùy biến bằng `QPainter` (như `SparklineWidget`, `TrendChartWidget`, `DonutChartWidget`) mà thư viện Qt Widgets mặc định không có sẵn.

---

## PHẦN 8: HỆ THỐNG BUILD (`CMakeLists.txt`, `Makefile`) & KIỂM THỬ (`tests/`)

### Câu 8.1: Dự án có cả `CMakeLists.txt` và `Makefile` — khi nào dùng cái nào?
* **`Makefile`:** Dùng để biên dịch nhanh bản Console (`epfd_app.exe`) và file test (`test_rules_step.exe`) chỉ bằng lệnh `mingw32-make` (không cần bước cấu hình phức tạp).
* **`CMakeLists.txt`:** Dùng để quản lý build đa nền tảng và đặc biệt là tìm kiếm thư viện **Qt6** (`find_package(Qt6 COMPONENTS Widgets Core Gui QUIET)`), tự động chạy `AUTOMOC` để biên dịch target `epfd_gui`.

### Câu 8.2: Trong `CMakeLists.txt`, tại sao lại tạo thư viện tĩnh `add_library(epfd_core STATIC ${CORE_SRCS})` rồi mới link vào `epfd_app`, `epfd_tests`, `epfd_gui`?
* **Trả lời:** Gom toàn bộ code lõi (`core/`, `engine/`, `dal/`, `bll/`, `ConsoleUI.cpp`) vào một Static Library `epfd_core` giúp:
  1. Không phải biên dịch lại phần lõi nhiều lần cho 3 file thực thi khác nhau (tăng tốc độ build).
  2. Tái sử dụng trọn vẹn phần lõi cho cả Console App, Qt GUI App và Unit Test.

### Câu 8.3: Giải thích ý nghĩa các cờ biên dịch trong `Makefile`: `-std=c++17 -Wall -Wextra -O2 -Iinclude`
* `-std=c++17`: Sử dụng chuẩn C++17 (cần cho `std::string_view`, khởi tạo biến thành viên inline, `std::chrono`).
* `-Wall -Wextra`: Bật hầu hết các cảnh báo của trình biên dịch (như biến không dùng, so sánh `int` với `size_t`) để giữ code sạch.
* `-O2`: Bật tối ưu hóa hiệu năng mức 2 khi chạy.
* `-Iinclude`: Khai báo thư mục gốc chứa header là `include/`, giúp viết `#include "bll/TransactionService.h"` ngắn gọn ở mọi nơi.

---

## 💡 MẸO TRẢ LỜI VẤN ĐÁP GHI ĐIỂM CAO
1. **Khi bị hỏi "Tại sao không dùng tính năng có sẵn của C++ (STL) mà tự viết?"**: Trả lời rõ *"Em tự cài đặt `Vector`, `Deque`, `PriorityQueue` để nắm vững quản lý bộ nhớ Heap, quy tắc bộ ba (Rule of Three) và thuật toán Heap/Sliding Window theo đúng yêu cầu môn PBL 2; còn ở tầng giao diện/service có kết hợp STL để đảm bảo ổn định."*
2. **Khi bị hỏi "Nếu sửa/nâng cấp phần này thì sửa ở đâu?"**: Luôn chỉ đúng tên **tầng** và **file** (ví dụ: thêm luật mới $\rightarrow$ kế thừa `IFraudRule` ở `engine/rules/` và đăng ký ở `TransactionService`; đổi lưu file sang Database $\rightarrow$ chỉ sửa `dal/`).
3. **Khi bị hỏi về điểm hạn chế của code hiện tại**: Thừa nhận thẳng thắn các điểm có thể cải tiến (như `AuthService` đang lưu mật khẩu plaintext để dễ demo, `NativeMLPredictor::loadModel` parse JSON thủ công nên phụ thuộc format file) và nêu hướng khắc phục (băm mật khẩu SHA-256, dùng parser JSON chuẩn).
