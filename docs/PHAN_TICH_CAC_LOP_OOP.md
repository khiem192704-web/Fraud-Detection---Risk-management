# PHÂN TÍCH CHI TIẾT CÁC LỚP HƯỚNG ĐỐI TƯỢNG (OOP)

Tài liệu này tổng hợp chi tiết thuộc tính và phương thức của các lớp còn lại trong hệ thống (ngoài lớp `Account`), trình bày theo đúng cấu trúc báo cáo PBL2.

---

## I. NHÓM LỚP MÔ HÌNH DỮ LIỆU (`include/core/models/`)

### 1. Lớp `Customer`

* Lớp `Customer` gồm các thuộc tính:

- `customer_id`: mã định danh khách hàng
- `fullname`: họ và tên đầy đủ của khách hàng
- `email`: địa chỉ email liên hệ của khách hàng
- `phone_number`: số điện thoại của khách hàng
- `home_location`: vị trí địa lý thường trú của khách hàng (kiểu `Location`)
- `risk_tier`: phân hạng mức độ rủi ro của khách hàng (mặc định là `CustomerRiskTier::NEW`)
- `baseline_risk_score{10.0}`: điểm rủi ro nền của khách hàng (mặc định là `10.0`)
- `is_kyc_verified{false}`: trạng thái đã xác minh danh tính KYC hay chưa (mặc định là `false`)
- `linked_account_ids`: danh sách các mã tài khoản thanh toán liên kết với khách hàng
- `trusted_device_ids`: danh sách các mã thiết bị đáng tin cậy của khách hàng

* Lớp `Customer` gồm các phương thức:

- Phương thức constructor
  • `Customer()`: khởi tạo đối tượng khách hàng mặc định
  • `Customer(…)`: khởi tạo khách hàng với thông tin cơ bản (5 tham số) hoặc đầy đủ kèm phân hạng rủi ro và trạng thái KYC (6–7 tham số)
- Phương thức Getter, Setter: `getCustomerId()`, `getFullName()`, `getEmail()`, `getPhoneNumber()`, `getHomeLocation()`, `getRiskTier()`, `getBaselineRiskScore()`, `isKycVerified()`, `getLinkedAccountIds()`, `getTrustedDeviceIds()`, cùng các hàm `set...()` tương ứng.
- Phương thức xử lí nghiệp vụ:
  • `addLinkedAccount()`: thêm mã tài khoản liên kết vào hồ sơ khách hàng
  • `addTrustedDevice()`: thêm mã thiết bị vào danh sách thiết bị tin cậy của khách hàng
  • `isDeviceTrusted()`: kiểm tra xem một thiết bị có nằm trong danh sách tin cậy của khách hàng hay không

---

### 2. Lớp `Device`

* Lớp `Device` gồm các thuộc tính:

- `device_id`: mã định danh thiết bị
- `ip_address`: địa chỉ IP kết nối của thiết bị
- `device_fingerprint`: dấu vân tay thiết bị (chuỗi nhận diện đặc trưng phần cứng/phần mềm)
- `location`: vị trí địa lý hiện tại của thiết bị (kiểu `Location`)
- `is_virtual{false}`: cờ đánh dấu thiết bị là máy ảo / trình giả lập (mặc định là `false`)
- `is_hacker{false}`: cờ đánh dấu thiết bị có dấu hiệu can thiệp bảo mật / root / jailbreak (mặc định là `false`)

* Lớp `Device` gồm các phương thức:

- Phương thức constructor
  • `Device()`: khởi tạo đối tượng thiết bị mặc định
  • `Device(…)`: khởi tạo thiết bị với đầy đủ thông số hoặc khởi tạo nhanh (4–6 tham số)
- Phương thức Getter, Setter: `GetDevice_ID()`, `GetIP_Address()`, `GetDevice_Fingerprint()`, `GetLocation()`, `GetIs_Virtual()`, `GetIs_Hacker()`, `getDeviceId()`, `getIpAddress()`, cùng các hàm `Set...()` tương ứng.
- Phương thức xử lí nghiệp vụ:
  • `is_Safe()`: kiểm tra thiết bị có an toàn để thực hiện giao dịch hay không
  • `isHighRisk()`: kiểm tra nhanh thiết bị có thuộc nhóm rủi ro cao (`is_virtual || is_hacker`) hay không
  • `toString()`: xuất thông tin thiết bị thành chuỗi ký tự phục vụ hiển thị và lưu log

---

### 3. Lớp `Location`

* Lớp `Location` gồm các thuộc tính:

- `country`: tên hoặc mã quốc gia
- `city`: tên thành phố
- `latitude{0.0}`: vĩ độ địa lý (mặc định là `0.0`)
- `longitude{0.0}`: kinh độ địa lý (mặc định là `0.0`)

* Lớp `Location` gồm các phương thức:

- Phương thức constructor
  • `Location()`: khởi tạo đối tượng vị trí mặc định
  • `Location(…)`: khởi tạo vị trí với quốc gia, thành phố, vĩ độ và kinh độ
- Phương thức Getter, Setter: `getCountry()`, `getCity()`, `getLatitude()`, `getLongitude()`, `setCountry()`, `setCity()`, `setCoordinates()`.
- Phương thức xử lí nghiệp vụ:
  • `isValid()`: kiểm tra tọa độ địa lý và thông tin vị trí có hợp lệ hay không
  • `distanceTo()`: tính khoảng cách địa lý (km) giữa vị trí hiện tại và một vị trí khác (dùng công thức Haversine)
  • `toString()`: chuyển đổi thông tin vị trí thành chuỗi ký tự

---

### 4. Lớp `Merchant`

* Lớp `Merchant` gồm các thuộc tính:

- `merchant_id`: mã định danh đơn vị chấp nhận thanh toán (đối tác/cửa hàng)
- `name`: tên đơn vị chấp nhận thanh toán
- `mcc`: mã ngành nghề kinh doanh (Merchant Category Code)
- `category`: phân loại ngành nghề kinh doanh (kiểu `MerchantCategory`)
- `location`: vị trí địa lý của đơn vị chấp nhận thanh toán (kiểu `Location`)
- `status`: trạng thái hoạt động của đối tác (`ACTIVE`, `SUSPENDED`,...)
- `risk_tier`: phân hạng mức độ rủi ro của đối tác (kiểu `MerchantRiskTier`)
- `baseline_risk_score`: điểm rủi ro nền của đối tác
- `created_at`: mốc thời gian tạo hồ sơ đối tác

* Lớp `Merchant` gồm các phương thức:

- Phương thức constructor
  • `Merchant()`: khởi tạo đối tượng đối tác mặc định
  • `Merchant(…)`: khởi tạo đối tác với thông tin cơ bản hoặc đầy đủ kèm phân loại, vị trí và điểm rủi ro nền
- Phương thức Getter, Setter: `getMerchantId()`, `getName()`, `getMcc()`, `getCategory()`, `getLocation()`, `getStatus()`, `getRiskTier()`, `getBaselineRiskScore()`, `getCreatedAt()`, cùng các hàm `set...()` tương ứng.
- Phương thức xử lí nghiệp vụ:
  • `activate()`: kích hoạt trạng thái hoạt động cho đối tác
  • `suspend()`: tạm ngưng hoạt động của đối tác
  • `blacklist()`: đưa đối tác vào danh sách đen
  • `isActive()`, `isSuspended()`: kiểm tra trạng thái hoạt động hiện tại của đối tác
  • `isBlacklisted()`, `isWhitelisted()`: kiểm tra đối tác có thuộc danh sách đen hoặc danh sách tin cậy hay không
  • `isHighRiskMcc()`, `isHighRisk()`: kiểm tra đối tác có thuộc nhóm ngành nghề rủi ro cao hay không
  • `getCategoryDescription()`: trả về mô tả chi tiết ngành nghề kinh doanh
  • `toString()`: chuyển thông tin đối tác thành chuỗi ký tự

---

### 5. Lớp `PaymentMethod`

* Lớp `PaymentMethod` gồm các thuộc tính:

- `payment_id`: mã định danh phương thức thanh toán
- `type{PaymentType::CARD}`: loại phương thức thanh toán (mặc định là `CARD`)
- `masked_card_number`: số thẻ đã được che bớt ký tự bảo mật
- `card_bin`: 6 chữ số đầu nhận diện ngân hàng phát hành thẻ (BIN)
- `last4`: 4 chữ số cuối của thẻ
- `card_holder_name`: tên chủ thẻ
- `expiry_month{0}`, `expiry_year{0}`: tháng và năm hết hạn của thẻ
- `billing_country`: quốc gia thanh toán đăng ký trên thẻ

* Lớp `PaymentMethod` gồm các phương thức:

- Phương thức constructor & Factory
  • `PaymentMethod()`: khởi tạo phương thức thanh toán mặc định
  • `PaymentMethod(…)`: khởi tạo phương thức thanh toán với thông tin thẻ chi tiết
  • `createBankTransfer()`, `createEWallet()`: phương thức tĩnh tạo nhanh phương thức thanh toán qua chuyển khoản ngân hàng hoặc ví điện tử
- Phương thức Getter, Setter: `getPaymentId()`, `getType()`, `getMaskedCardNumber()`, `getCardBin()`, `getLast4()`, `getCardHolderName()`, `getExpiryMonth()`, `getExpiryYear()`, `getBillingCountry()`, cùng các hàm `set...()` tương ứng.
- Phương thức xử lí nghiệp vụ:
  • `isCard()`: kiểm tra phương thức thanh toán có phải là thẻ hay không
  • `isExpired()`: kiểm tra thẻ đã hết hạn tại thời điểm giao dịch hay chưa
  • `validateLuhn()`: kiểm tra tính hợp lệ của số thẻ theo thuật toán Luhn
  • `maskPan()`: che số thẻ (chỉ giữ lại các số đầu/cuối) để bảo mật thông tin
  • `toString()`: xuất thông tin phương thức thanh toán thành chuỗi ký tự

---

### 6. Lớp `Transaction`

* Lớp `Transaction` gồm các thuộc tính:

- `transactionid`: mã định danh duy nhất của giao dịch
- `type{TransactionType::BUY}`: loại giao dịch (mặc định là `BUY`)
- `customerid`: mã khách hàng thực hiện giao dịch
- `recipientid`: mã người nhận (nếu là giao dịch chuyển khoản)
- `accountid`: mã tài khoản nguồn thực hiện giao dịch
- `amount{0.0}`: số tiền giao dịch (mặc định là `0.0`)
- `currency{"USD"}`: đơn vị tiền tệ giao dịch (mặc định là `USD`)
- `timestamp`: mốc thời gian thực hiện giao dịch
- `location`: vị trí địa lý phát sinh giao dịch (kiểu `Location`)
- `ip_address`: địa chỉ IP thực hiện giao dịch
- `device`: thiết bị thực hiện giao dịch (kiểu `Device`)
- `raw_card_number`: số thẻ thô dùng khi kiểm tra hợp lệ
- `merchant`: thông tin đơn vị nhận thanh toán (kiểu `Merchant`)
- `merchantid`: mã đơn vị nhận thanh toán
- `payment_method`: loại phương thức thanh toán (kiểu `PaymentType`)
- `status{TransactionStatus::PENDING}`: trạng thái xử lý của giao dịch (mặc định là `PENDING`)
- `created_at`, `updated_at`: mốc thời gian tạo và cập nhật gần nhất

* Lớp `Transaction` gồm các phương thức:

- Phương thức constructor
  • `Transaction()`: khởi tạo đối tượng giao dịch mặc định
  • `Transaction(…)`: khởi tạo giao dịch với đầy đủ thông tin tài khoản, số tiền, vị trí, thiết bị, đối tác và thời gian
- Phương thức Getter, Setter: `GetTransactionID()`, `GetType()`, `GetCustomerID()`, `GetRecipientID()`, `GetAccountID()`, `GetAmount()`, `GetCurrency()`, `GetTimestamp()`, `GetLocation()`, `GetIP_Address()`, `GetDevice()`, `GetMerchantID()`, `GetPayment_Method()`, `GetStatus()`, `GetCreated_At()`, `GetUpdated_At()`, cùng các hàm `Set...()` tương ứng.
- Phương thức xử lí nghiệp vụ:
  • `approve()`, `sendToReview()`, `challenge()`, `reject()`, `block()`, `settle()`, `chargeback()`, `dispute()`: các hàm chuyển đổi trạng thái vòng đời giao dịch (chấp nhận, đưa vào rà soát, yêu cầu OTP, từ chối/chặn, tất toán, hoàn tiền/tranh chấp)
  • `isCrossBorder()`: kiểm tra giao dịch có phải giao dịch xuyên biên giới hay không
  • `isHighValue()`: kiểm tra giao dịch có vượt ngưỡng giá trị lớn hay không
  • `toString()`: chuyển thông tin giao dịch thành chuỗi ký tự phục vụ hiển thị và lưu log

---

### 7. Lớp `FraudAlert`

* Lớp `FraudAlert` gồm các thuộc tính:

- `alert_id`: mã định danh cảnh báo
- `transaction_id`: mã giao dịch bị gắn cờ cảnh báo
- `rule_id`: mã định danh của luật gian lận đã kích hoạt cảnh báo
- `rule_name`: tên mô tả luật gian lận vi phạm
- `category`: nhóm phân loại cảnh báo (kiểu `FraudRuleCategory`)
- `score_contribution{0.0}`: điểm rủi ro mà cảnh báo này đóng góp vào tổng điểm (mặc định là `0.0`)
- `reason`: lý do chi tiết giải thích nguyên nhân kích hoạt cảnh báo
- `severity{RiskLevel::MEDIUM}`: mức độ nghiêm trọng của cảnh báo (mặc định là `MEDIUM`)
- `triggered_at`: mốc thời gian phát sinh cảnh báo

* Lớp `FraudAlert` gồm các phương thức:

- Phương thức constructor
  • `FraudAlert()`: khởi tạo đối tượng cảnh báo mặc định
  • `FraudAlert(…)`: khởi tạo cảnh báo với đầy đủ mã giao dịch, mã luật, lý do, điểm đóng góp và mức độ nghiêm trọng
- Phương thức Getter: `getAlertId()`, `getTransactionId()`, `getRuleId()`, `getRuleName()`, `getCategory()`, `getRiskContribution()`, `getReason()`, `getSeverity()`, `getTriggeredAt()`.
- Phương thức xử lí nghiệp vụ:
  • `isCritical()`: kiểm tra nhanh cảnh báo có ở mức nghiêm trọng (`CRITICAL`) hay không
  • `toString()`: xuất nội dung cảnh báo thành chuỗi ký tự để hiển thị trên giao diện và ghi log

---

### 8. Lớp `RiskAssessment`

* Lớp `RiskAssessment` gồm các thuộc tính:

- `assessment_id`: mã định danh phiên thẩm định rủi ro
- `transaction_id`: mã giao dịch được thẩm định
- `rule_score{0.0}`: tổng điểm rủi ro tính từ các luật nghiệp vụ
- `ml_score{0.0}`: điểm rủi ro dự đoán từ mô hình Học máy (ML)
- `combined_score{0.0}`: điểm rủi ro tổng hợp cuối cùng (thang 0–100)
- `risk_level{RiskLevel::VERY_LOW}`: mức phân loại rủi ro (`VERY_LOW`, `LOW`, `MEDIUM`, `HIGH`, `CRITICAL`)
- `decision{DecisionAction::APPROVE}`: quyết định xử lý giao dịch (`APPROVE`, `CHALLENGE`, `REVIEW`, `BLOCK`)
- `alerts`: danh sách các cảnh báo gian lận phát sinh (`std::vector<FraudAlert>`)
- `reasons`: danh sách các chuỗi lý do giải thích kết quả thẩm định
- `evaluated_at`: mốc thời gian hoàn tất thẩm định

* Lớp `RiskAssessment` gồm các phương thức:

- Phương thức constructor
  • `RiskAssessment()`: khởi tạo đối tượng kết quả thẩm định mặc định
  • `RiskAssessment(…)`: khởi tạo kết quả thẩm định với đầy đủ điểm thành phần, mức rủi ro, quyết định và danh sách cảnh báo
- Phương thức Getter, Setter: `getAssessmentId()`, `getTransactionId()`, `getRuleScore()`, `getMlScore()`, `getCombinedScore()`, `getRiskLevel()`, `getDecision()`, `getAlerts()`, `getReasons()`, `getEvaluatedAt()`, `setDecision()`.
- Phương thức xử lí nghiệp vụ:
  • `addAlert()`: thêm một cảnh báo `FraudAlert` vào kết quả thẩm định
  • `addReason()`: thêm một dòng giải thích lý do rủi ro
  • `isApproved()`, `isReview()`, `isChallenge()`, `isBlocked()`: các hàm kiểm tra nhanh hành động quyết định cuối cùng
  • `operator<()`: nạp chồng toán tử so sánh theo `combined_score` phục vụ sắp xếp trong hàng đợi ưu tiên `PriorityQueue`
  • `toString()`: xuất báo cáo tóm tắt kết quả thẩm định thành chuỗi ký tự

---

## II. NHÓM LỚP LUẬT GIAN LẬN (`include/engine/rules/`)

### 9. Lớp trừu tượng `IFraudRule`

* Lớp `IFraudRule` gồm các thuộc tính:

- `is_enabled{true}`: trạng thái bật/tắt của luật trong động cơ rủi ro (mặc định là `true`)

* Lớp `IFraudRule` gồm các phương thức:

- Phương thức constructor / destructor
  • `~IFraudRule()`: hàm hủy ảo (`virtual`) đảm bảo giải phóng bộ nhớ an toàn khi dùng đa hình
- Phương thức Getter, Setter: `isEnabled()`, `setEnabled()`, `getRuleName()`, `getRuleId()`.
- Phương thức thuần ảo (đa hình):
  • `getId()`: trả về mã định danh duy nhất của luật
  • `getName()`: trả về tên mô tả của luật
  • `getCategory()`: trả về danh mục phân loại của luật
  • `getRiskContribution()`: trả về số điểm rủi ro đóng góp khi vi phạm luật
  • `evaluate()`: hàm cốt lõi thẩm định giao dịch; nếu phát hiện vi phạm sẽ ghi thông tin vào `out_alert` và trả về `true`

---

### 10. Lớp `VelocityRule` *(kế thừa `IFraudRule`)*

* Lớp `VelocityRule` gồm các thuộc tính:

- `sliding_window`: hàng đợi hai đầu `Deque<Timestamp>` lưu mốc thời gian các giao dịch gần nhất
- `max_transactions`: số lượng giao dịch tối đa cho phép trong cửa sổ thời gian (mặc định là `5`)
- `window_duration`: độ dài cửa sổ thời gian kiểm tra (mặc định `60` giây)
- `risk_contribution`: điểm rủi ro đóng góp khi vi phạm (mặc định `30.0`)

* Lớp `VelocityRule` gồm các phương thức:

- Phương thức constructor
  • `VelocityRule(…)`: khởi tạo luật tần suất với số giao dịch tối đa, độ dài cửa sổ thời gian và điểm rủi ro đóng góp
- Phương thức Getter (override): `getId()`, `getName()`, `getCategory()`, `getRiskContribution()`.
- Phương thức xử lí nghiệp vụ:
  • `evaluate()`: thực hiện thuật toán cửa sổ trượt thời gian (`Sliding Time Window`), loại bỏ giao dịch quá hạn và phát cảnh báo nếu tần suất vượt `max_transactions`
  • `reset()`: làm rỗng hàng đợi `sliding_window` khi bắt đầu phiên kiểm thử mới

---

### 11. Lớp `HighAmountRule` *(kế thừa `IFraudRule`)*

* Lớp `HighAmountRule` gồm các thuộc tính:

* Lớp `VelocityRule` gồm các thuộc tính:

- `sliding_window`: hàng đợi hai đầu `Deque<Timestamp>` lưu mốc thời gian các giao dịch gần nhất
- `max_transactions`: số lượng giao dịch tối đa cho phép trong cửa sổ thời gian (mặc định là `5`)
- `window_duration`: độ dài cửa sổ thời gian kiểm tra (mặc định `60` giây)
- `risk_contribution`: điểm rủi ro đóng góp khi vi phạm (mặc định `30.0`)

* Lớp `VelocityRule` gồm các phương thức:

- Phương thức constructor
  • `VelocityRule(…)`: khởi tạo luật tần suất với số giao dịch tối đa, độ dài cửa sổ thời gian và điểm rủi ro đóng góp
- Phương thức Getter (override): `getId()`, `getName()`, `getCategory()`, `getRiskContribution()`.
- Phương thức xử lí nghiệp vụ:
  • `evaluate()`: thực hiện thuật toán cửa sổ trượt thời gian (`Sliding Time Window`), loại bỏ giao dịch quá hạn và phát cảnh báo nếu tần suất vượt `max_transactions`
  • `reset()`: làm rỗng hàng đợi `sliding_window` khi bắt đầu phiên kiểm thử m
- `max_amount_threshold`: ngưỡng số tiền tối đa cho một giao dịch bình thường (mặc định `5000.0`)
- `multiplier_threshold`: hệ số nhân ngưỡng bất thường (mặc định `5.0`)
- `risk_contribution`: điểm rủi ro đóng góp khi vi phạm (mặc định `25.0`)

* Lớp `HighAmountRule` gồm các phương thức:

- Phương thức constructor
  • `HighAmountRule(…)`: khởi tạo luật với ngưỡng tiền tối đa, hệ số nhân và điểm đóng góp
- Phương thức Getter (override): `getId()`, `getName()`, `getCategory()`, `getRiskContribution()`.
- Phương thức xử lí nghiệp vụ:
  • `evaluate()`: kiểm tra số tiền giao dịch có vượt ngưỡng cho phép hay không và tạo cảnh báo tương ứng

---

### 12. Lớp `BlacklistRule` *(kế thừa `IFraudRule`)*

* Lớp `BlacklistRule` gồm các thuộc tính:

- `risk_contribution`: điểm rủi ro đóng góp khi khớp danh sách đen (mặc định `40.0`)
- `blacklisted_ips`: bảng băm (`std::unordered_map`) lưu các địa chỉ IP bị chặn và lý do chặn
- `blacklisted_accounts`: bảng băm (`std::unordered_map`) lưu các mã tài khoản/thẻ bị chặn và lý do chặn

* Lớp `BlacklistRule` gồm các phương thức:

- Phương thức constructor
  • `BlacklistRule(…)`: khởi tạo luật danh sách đen với điểm đóng góp mặc định `40.0`
- Phương thức Getter (override): `getId()`, `getName()`, `getCategory()`, `getRiskContribution()`.
- Phương thức xử lí nghiệp vụ:
  • `addBlacklistedIP()`, `addBlacklistedAccount()`, `addBlacklistedIp()`, `addBlacklistedCard()`: thêm IP, tài khoản hoặc số thẻ vào bảng băm danh sách đen với độ phức tạp `O(1)`
  • `loadBlacklistFromFile()`: đọc danh sách đen từ file `data/blacklist.txt` vào bộ nhớ
  • `appendBlacklistToFile()`: ghi bổ sung đối tượng mới vi phạm vào file `data/blacklist.txt`
  • `isIPBlacklisted()`, `isAccountBlacklisted()`: tra cứu nhanh `O(1)` xem IP hoặc tài khoản có nằm trong danh sách đen không
  • `evaluate()`: kiểm tra giao dịch hiện tại có liên quan đến IP hoặc tài khoản trong danh sách đen hay không

---

### 13. Lớp `DeviceRiskRule` *(kế thừa `IFraudRule`)*

* Lớp `DeviceRiskRule` gồm các thuộc tính:

- `risk_contribution`: điểm rủi ro đóng góp khi phát hiện thiết bị bất thường (mặc định `30.0`)

* Lớp `DeviceRiskRule` gồm các phương thức:

- Phương thức constructor
  • `DeviceRiskRule(…)`: khởi tạo luật kiểm tra thiết bị với điểm đóng góp mặc định `30.0`
- Phương thức Getter (override): `getId()`, `getName()`, `getCategory()`, `getRiskContribution()`.
- Phương thức xử lí nghiệp vụ:
  • `evaluate()`: kiểm tra thiết bị thực hiện giao dịch có phải máy ảo, bị can thiệp (`is_hacker`), hoặc không nằm trong danh sách thiết bị tin cậy của khách hàng hay không

---

## III. NHÓM LỚP ĐỘNG CƠ RỦI RO, HỌC MÁY & NGHIỆP VỤ (`include/engine/`, `include/bll/`)

### 14. Lớp `FeatureExtractor`

* Lớp `FeatureExtractor` gồm các thuộc tính:

- `sliding_window`: hàng đợi hai đầu `std::deque<Timestamp>` theo dõi tần suất giao dịch gần đây
- `window_duration`: độ dài cửa sổ thời gian tính tần suất (mặc định `60` giây)

* Lớp `FeatureExtractor` gồm các phương thức:

- Phương thức constructor
  • `FeatureExtractor(…)`: khởi tạo bộ trích xuất đặc trưng với độ dài cửa sổ thời gian tùy chỉnh
- Phương thức Getter: `getFeatureNames()`.
- Phương thức xử lí nghiệp vụ:
  • `extract()`: trích xuất vector gồm 4 đặc trưng số học `[amount, velocity_count, geo_distance_km, is_device_risk]` phục vụ suy luận Học máy
  • `reset()`: xóa dữ liệu cửa sổ trượt về trạng thái ban đầu
  • `extractAmount()`, `extractVelocity()`, `extractGeoDistance()`, `extractDeviceRisk()`: các hàm nội bộ trích xuất từng đặc trưng riêng lẻ từ giao dịch và hồ sơ khách hàng

---

### 15. Lớp `NativeMLPredictor`

* Lớp `NativeMLPredictor` gồm các thuộc tính:

- `model_name`: tên mô hình suy luận (mặc định `"Native_Logistic_Predictor"`)
- `model_version`: phiên bản mô hình (`"1.0.0"`)
- `ready{true}`: cờ báo trạng thái mô hình đã sẵn sàng dự đoán hay chưa
- `bias{-2.8}`: hệ số chặn $w_0$ của mô hình hồi quy Logistic
- `weights`: vector lưu danh sách trọng số đặc trưng $[w_1, w_2, \dots]$
- `feature_names`: danh sách tên các đặc trưng đầu vào

* Lớp `NativeMLPredictor` gồm các phương thức:

- Phương thức constructor
  • `NativeMLPredictor()`: khởi tạo bộ dự đoán với bộ trọng số tiền huấn luyện mặc định
  • `NativeMLPredictor(…)`: khởi tạo với giá trị `bias` và vector `weights` truyền vào từ bên ngoài
- Phương thức Getter, Setter: `isReady()`, `setReady()`, `getModelName()`, `getModelVersion()`.
- Phương thức xử lí nghiệp vụ:
  • `loadModel()`: đọc và nạp trọng số `weights` cùng `bias` từ file JSON (`data/model_weights.json`)
  • `predictProbability()`: tính xác suất gian lận $P(\text{fraud}) \in [0.0, 1.0]$ bằng hàm Sigmoid
  • `predictScore()`: quy đổi xác suất gian lận sang thang điểm rủi ro $[0.0, 100.0]$

---

### 16. Lớp `RiskEngine`

* Lớp `RiskEngine` gồm các thuộc tính:

- `rules`: danh sách con trỏ `std::vector<IFraudRule*>` quản lý các luật gian lận đang hoạt động
- `policy`: cấu trúc `RiskPolicy` chứa trọng số kết hợp (`weight_rules = 0.5`, `weight_ml = 0.4`, `weight_profile = 0.1`) và các ngưỡng phân cấp rủi ro
- `feature_extractor`: đối tượng trích xuất 4 đặc trưng giao dịch (kiểu `FeatureExtractor`)
- `ml_predictor`: đối tượng suy luận điểm rủi ro bằng mô hình Học máy (kiểu `NativeMLPredictor`)

* Lớp `RiskEngine` gồm các phương thức:

- Phương thức constructor / destructor
  • `RiskEngine(…)`: khởi tạo động cơ rủi ro với chính sách mặc định hoặc tùy chỉnh
  • `~RiskEngine()`: giải phóng bộ nhớ các luật đã đăng ký
- Phương thức Getter, Setter: `getRuleCount()`, `setPolicy()`, `getPolicy()`, `getRules()`, `getBlacklistRule()`, `getMLPredictor()`, `getFeatureExtractor()`.
- Phương thức xử lí nghiệp vụ:
  • `registerRule()`: đăng ký thêm một luật gian lận mới vào danh sách kiểm tra
  • `assessRisk()`: chạy toàn bộ các luật đang bật, trích xuất đặc trưng, gọi mô hình ML tính điểm, tổng hợp điểm rủi ro cuối cùng và trả về đối tượng `RiskAssessment`

---

### 17. Lớp `DecisionEngine`

* Lớp `DecisionEngine` gồm các thuộc tính:

- `policy`: cấu trúc `DecisionPolicy` quy định các ngưỡng ra quyết định (`approve_max_score = 39.99`, `challenge_max_score = 59.99`, `review_max_score = 79.99`)

* Lớp `DecisionEngine` gồm các phương thức:

- Phương thức constructor
  • `DecisionEngine(…)`: khởi tạo bộ ra quyết định với chính sách ngưỡng mặc định hoặc tùy chỉnh
- Phương thức Getter, Setter: `setPolicy()`, `getPolicy()`.
- Phương thức xử lí nghiệp vụ:
  • `decide()`: căn cứ vào điểm rủi ro tổng hợp trong `RiskAssessment` và trạng thái khách hàng để đưa ra hành động (`APPROVE`, `CHALLENGE`, `REVIEW`, `BLOCK`), đồng thời cập nhật trạng thái tương ứng cho `Transaction`
  • `checkEmergencyBlock()`: kiểm tra tình huống chặn khẩn cấp nếu khách hàng bị cấm hoặc có cảnh báo mức `CRITICAL`

---

### 18. Lớp `AuthService`

* Lớp `AuthService` gồm các thuộc tính:

- `admin_user`: cấu trúc `AdminUser` lưu thông tin tài khoản quản trị (`username`, `password`, `fullName`, `role`, `department`, `lastLogin`)
- `is_authenticated{false}`: cờ đánh dấu phiên làm việc hiện tại đã đăng nhập thành công hay chưa
- `current_session_user`: tên người dùng đang đăng nhập trong phiên hiện tại

* Lớp `AuthService` gồm các phương thức:

- Phương thức constructor
  • `AuthService()`: khởi tạo dịch vụ xác thực và nạp thông tin tài khoản quản trị
- Phương thức Getter, Setter: `isAuthenticated()`, `getCurrentUser()`, `getSessionUsername()`, `setAdminCredentials()`.
- Phương thức xử lí nghiệp vụ:
  • `login()`: kiểm tra tên đăng nhập và mật khẩu để cấp quyền truy cập hệ thống
  • `logout()`: đăng xuất và xóa trạng thái phiên đăng nhập hiện tại
  • `loadFromDisk()`, `saveToDisk()`: đọc và lưu thông tin xác thực quản trị viên xuống file `data/admin.txt`

---

### 19. Lớp `TransactionService`

* Lớp `TransactionService` gồm các thuộc tính:

- `risk_engine`: động cơ đánh giá rủi ro (`RiskEngine`)
- `decision_engine`: động cơ ra quyết định (`DecisionEngine`)
- `account_dal`, `customer_dal`: các đối tượng truy xuất dữ liệu tài khoản và khách hàng từ tầng DAL
- `transaction_history`: danh sách lưu lịch sử các giao dịch đã xử lý
- `review_queue`: hàng đợi ưu tiên `PriorityQueue<RiskAssessment>` lưu các giao dịch cần rà soát theo mức độ rủi ro giảm dần

* Lớp `TransactionService` gồm các phương thức:

- Phương thức constructor
  • `TransactionService()`: khởi tạo dịch vụ giao dịch, nạp dữ liệu và đăng ký các luật gian lận mặc định
- Phương thức Getter: `getRiskEngine()`, `getReviewQueue()`, `getReviewQueueSize()`, `getAccountDAL()`, `getCustomerDAL()`, `getHistory()`.
- Phương thức xử lí nghiệp vụ:
  • `processTransaction()`: điều phối toàn bộ quy trình xử lý một giao dịch (kiểm tra tài khoản, chấm điểm rủi ro, ra quyết định, trừ tiền nếu hợp lệ, đưa vào hàng đợi ưu tiên nếu cần rà soát và lưu lịch sử)
  • `addRule()`: bổ sung luật gian lận mới vào `RiskEngine` thông qua tầng nghiệp vụ
