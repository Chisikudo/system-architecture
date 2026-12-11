# Phase 3 — Concurrency & TCP Framing

## 1. Mục tiêu

Hiểu và tự triển khai bằng C++ hai phần cốt lõi rồi ghép thành một chương trình hoàn chỉnh:
1. **Concurrency**: bảo vệ shared state bằng `mutex`, phối hợp thread bằng `condition_variable`, tránh deadlock ➔ tự viết `BoundedQueue`.
2. **TCP Framing**: hiểu bản chất byte-stream của TCP, xử lý partial `send`/`recv` và EOF ➔ tự viết length-prefixed framer.
3. **Tích hợp (Project 3)**: nối lại thành luồng `TCP Client -> Server (Framer) -> BoundedQueue -> Worker Threads` và dừng sạch (clean shutdown).

## 2. Nguồn đọc

| Nguồn | Phần cần đọc | Dùng cho |
| --- | --- | --- |
| [OSTEP Ch. 28 — Locks](https://pages.cs.wisc.edu/~remzi/OSTEP/threads-locks.pdf) | 28.1, 28.2, 28.4 | Critical section, mutual exclusion |
| [OSTEP Ch. 30 — Condition Variables](https://pages.cs.wisc.edu/~remzi/OSTEP/threads-cv.pdf) | 30.1–30.2 | Producer–consumer, `while` predicate, 2 CV |
| [OSTEP Ch. 32.3 — Deadlock Bugs](https://pages.cs.wisc.edu/~remzi/OSTEP/threads-bugs.pdf) | 32.3 | 4 điều kiện deadlock, lock ordering |
| [Beej Ch. 5–6](https://beej.us/guide/bgnet/html/split/system-calls-or-bust.html) | 5.1–5.9, 6.1–6.2 | Vòng đời TCP socket (`socket`, `bind`, `listen`, `accept`, `connect`) |
| [Beej 7.4 & 7.6](https://beej.us/guide/bgnet/html/split/slightly-advanced-techniques.html) | 7.4, 7.6 | Partial `send`/`recv`, serialization và framing |
| Linux man-pages | `recv(2)`, `send(2)` | Giá trị trả về (`>0`, `0`, `-1`) và `errno` |

**Ngoài phạm vi Phase 3:** lock-free, `memory_order_*`, tự viết futex/semaphore, `epoll`/event loop, raw sockets, benchmark hiệu năng hay cache/false sharing.

---

## 3. Concurrency: Shared State, Condition Variable & Deadlock

### 3.1. Data race vs Race condition
- **Data race**: nhiều thread cùng truy cập một vùng nhớ, ít nhất một bên ghi, và không có đồng bộ ➔ undefined behavior trong C++.
- **Race condition**: kết quả logic sai do thứ tự xen kẽ giữa các thread, kể cả khi từng thao tác nhỏ đều có lock (ví dụ: khóa để check `size() < K`, nhả khóa, rồi khóa lại để `push()` ➔ hai producer cùng vượt qua check làm queue vượt `K`).
- **Quy tắc dùng mutex**: mutex bảo vệ **quan hệ (invariant)** giữa các biến dùng chung, không chỉ bảo vệ từng dòng truy cập lẻ. Kiểm tra điều kiện và cập nhật state phải nằm trong cùng một critical section; không giữ mutex khi đang chờ I/O hoặc đang xử lý task của worker.

### 3.2. Condition Variable & Bounded Queue
- `cv.wait(lock, pred)` nhả `lock` và ngủ một cách nguyên tử; khi tỉnh dậy (do `notify` hoặc spurious wakeup) nó tự lấy lại `lock` và kiểm tra lại `pred` trong vòng lặp `while`.
- Với `BoundedQueue` dung lượng `K` (dùng 1 `mutex`, 2 CV `not_full` và `not_empty`, cùng cờ `closed`):
  - `push(msg)`: chờ trên `not_full` tới khi `closed || size < K`. Nếu `closed` thì trả `false`; ngược lại thêm vào queue và `not_empty.notify_one()`.
  - `pop()`: chờ trên `not_empty` tới khi `closed || !empty`. Nếu còn phần tử thì lấy ra và `not_full.notify_one()`; nếu `closed && empty` thì trả `std::nullopt` để worker biết mà thoát.
  - `close()`: dưới mutex đặt `closed = true`, rồi gọi `notify_all()` trên cả `not_full` và `not_empty` để mọi thread đang chờ đều tỉnh và thoát sạch.

### 3.3. Deadlock Bugs
- **Vì sao hay gặp trong thực tế**: phụ thuộc chéo giữa các module và tính đóng gói (**encapsulation**) — một hàm gọi hàm khác mà không biết bên trong nó đang khóa mutex nào.
- **4 điều kiện xảy ra deadlock** (phải thỏa đủ cả 4):
  1. **Mutual exclusion**: tài nguyên chỉ thuộc về 1 thread tại một thời điểm.
  2. **Hold-and-wait**: thread đang giữ ít nhất 1 lock trong khi chờ lấy thêm lock khác.
  3. **No preemption**: không thể cưỡng chế thu hồi lock từ thread đang giữ.
  4. **Circular wait**: tồn tại vòng chờ khép kín (`T1` giữ `A` chờ `B`, `T2` giữ `B` chờ `A`).
- **4 hướng phá điều kiện (Prevention)**:
  - **Phá Circular Wait — Lock Ordering** *(dùng nhiều nhất)*: quy ước thứ tự khóa cố định (total order cho lock cố định, partial order cho nhóm lock liên quan; với 2 object cùng kiểu như `transfer(a, b)`, sắp xếp theo địa chỉ con trỏ `&a < &b`).
  - **Phá Hold-and-Wait**: khóa nhiều mutex cùng lúc (trong C++17+ dùng `std::scoped_lock(m1, m2)`). Nhược điểm: khó áp dụng khi lock bị ẩn sau nhiều lớp encapsulation.
  - **Phá No Preemption**: dùng `try_lock()` — nếu không lấy được lock thứ hai thì nhả lock thứ nhất rồi thử lại. Nhược điểm: có nguy cơ **livelock** (hai thread liên tục nhả và thử lại mà không bên nào tiến triển).
  - **Phá Mutual Exclusion**: bỏ lock hoàn toàn bằng thao tác atomic (lock-free / wait-free) — chỉ hiểu khái niệm ở Phase 3, không tự triển khai cấu trúc lock-free.
- **Hai chiến lược khác**: **Avoidance** (lập lịch biết trước thứ tự lock — kém thực tế vì giảm song song) và **Detect & Recover** (phát hiện chu trình trên đồ thị chờ rồi rollback/khởi động lại — thường dùng trong database).
- **Các kiểu deadlock thường gặp ngoài bài toán 2 mutex (AB-BA)**:
  - **Self-deadlock**: một thread khóa cùng một `std::mutex` (non-recursive) 2 lần liên tiếp (thường do hàm public gọi chéo sang một hàm public khác của cùng class).
  - **Join-while-holding-lock**: thread chính giữ queue mutex rồi gọi `worker.join()`, trong khi worker cần chính mutex đó để `pop()` và thoát. Luôn nhả mutex và gọi `close()` trước khi `join()`.
  - **CV hang (deadlock logic)**: producer/consumer chờ trên `condition_variable` nhưng thiếu `notify_all()` khi `close()` hoặc dùng `notify_one()` sai chỗ khiến một thread ngủ vĩnh viễn.

---

## 4. TCP Stream & Protocol Framing

### 4.1. Vòng đời socket và Partial I/O
- Server: `socket` ➔ `bind` ➔ `listen` ➔ `accept` (trả về FD riêng cho từng kết nối). Client: `socket` ➔ `connect`.
- TCP là **dòng byte liên tục**, không có ranh giới gói tin: 1 lần `send()` có thể bị tách thành nhiều lần `recv()`, hoặc nhiều lần `send()` bị gộp vào 1 lần `recv()`.
- Giá trị trả về của `recv()` khi yêu cầu đọc `> 0` byte:
  - `> 0`: số byte thực sự đọc được (có thể ít hơn yêu cầu).
  - `0`: peer đã đóng chiều gửi (EOF).
  - `-1`: lỗi (nếu `errno == EINTR` thì thử lại).
- Tương tự, `send()` có thể gửi ít hơn số byte yêu cầu ➔ cần vòng lặp `send_all()` cập nhật offset đến khi gửi đủ.

### 4.2. Length-Prefixed Framing
Dùng một định dạng đơn giản, cố định để khôi phục đúng message từ dòng byte:
- **Header**: 4 byte unsigned int (`uint32_t`) theo network byte order (`htonl` / `ntohl`), biểu thị độ dài payload.
- **Payload**: đúng `length` byte (cho phép rỗng `length == 0` hoặc chứa byte `\0`), có giới hạn trần (ví dụ `MAX_PAYLOAD = 65536`).
- **Xử lý biên & lỗi**:
  - `length > MAX_PAYLOAD`: báo lỗi protocol và đóng kết nối **trước khi** cấp phát bộ nhớ.
  - EOF đúng lúc bắt đầu đọc header (chưa đọc byte nào của frame mới): kết thúc stream bình thường.
  - EOF rơi vào giữa header hoặc giữa payload: frame bị cắt cụt (truncated) ➔ báo lỗi, không đẩy dữ liệu dở dang vào queue.

---

## 5. Hai Lab Thực Nghiệm (Dùng Thẳng Cho Project 3)

Làm xong 2 lab này bằng C++ trên Linux/WSL2 là có sẵn 2 khối chính (`BoundedQueue` và `Framer`) để ghép vào Project 3. Khi kiểm tra concurrency, biên dịch kèm TSan: `g++ -std=c++20 -g -O1 -fsanitize=thread -pthread ...`.

---

### Lab 3.1 — Hàng đợi có giới hạn (`BoundedQueue`)

**Bài toán:**
Có 2 thread tạo việc (**producer**) và 2 thread xử lý việc (**consumer**) dùng chung một hàng đợi (`std::queue<std::string>`), giới hạn tối đa `K = 5` phần tử để tránh phình RAM khi producer nhanh hơn consumer.

**Yêu cầu cài đặt:**
- `push(msg)`: đầy (`size == K`) thì ngủ chờ có chỗ trống; nếu hàng đợi đã đóng thì trả về `false`.
- `pop()`: rỗng (`size == 0`) thì ngủ chờ có việc; nếu hàng đợi đã đóng **và** rỗng thì trả về `std::nullopt` để consumer thoát vòng lặp.
- `close()`: đánh dấu đóng và đánh thức toàn bộ thread đang chờ.

**Kiểm chứng:**
- Cho 2 producer đẩy tổng cộng N message (ví dụ 10.000), 2 consumer lấy ra xử lý và ghi nhận kết quả.
- Tổng số message xử lý được phải bằng đúng N, kích thước hàng đợi không bao giờ vượt `K`, mọi thread `join()` sạch và chạy không có cảnh báo dưới `TSan` (`TSAN_OPTIONS=detect_deadlocks=1`).
- Nếu gặp treo trong lúc code, mở `gdb` gõ `info threads` và `thread apply all bt` để tìm chỗ kẹt.

---

### Lab 3.2 — Truyền tin nhắn qua TCP (Partial I/O & Framing)

**Bài toán:**
Gửi nhiều chuỗi tin nhắn từ Client sang Server qua TCP trên cùng máy (`127.0.0.1`). Vì TCP truyền dòng byte liên tục (không giữ ranh giới tin nhắn), `"hello"` + `"world"` có thể đến thành `"helloworld"` hoặc bị xé thành từng mảnh lẻ.

**Yêu cầu cài đặt:**
- Định dạng mỗi frame: **4 byte đầu** lưu độ dài payload (`uint32_t`, `htonl` / `ntohl`), theo sau là đúng `length` byte nội dung.
- Tự viết `send_all(fd, buf, n)` và `read_exact(fd, buf, n)`.
- Giới hạn trần `MAX_PAYLOAD = 65536`: header báo lớn hơn thì từ chối và đóng kết nối **trước khi** cấp phát bộ nhớ.

**Test case cần chạy qua:**
1. Client gửi 1 tin nhắn thành nhiều mảnh nhỏ (1–3 byte/lần `send`).
2. Client nối 2 tin nhắn chung 1 buffer rồi gọi `send` đúng 1 lần.
3. Tin nhắn rỗng (`length = 0`) và tin nhắn có byte `'\0'` ở giữa.
4. Header giả có `length > MAX_PAYLOAD`.
5. Client gửi mới được nửa tin nhắn rồi đóng socket (phân biệt với đóng sạch sau khi gửi xong tin cuối).

**Đạt khi:** server đọc đúng toàn bộ case hợp lệ, chặn được case lỗi và không crash.

---

## 6. Project 3 — Framed TCP Worker Server (C++)

Project tích hợp toàn bộ kiến thức Phase 3 (Locks, Condition Variables, Deadlock, TCP Socket và Length-Prefixed Framing), tái sử dụng trực tiếp hai khối đã làm ở Lab 3.1 và Lab 3.2.

### 6.1. Bài toán
Xây một server TCP nhận chuỗi tác vụ (message) từ client qua dòng byte TCP, điều phối qua hàng đợi có giới hạn (`BoundedQueue`) để nhóm worker thread xử lý song song và thu thập/trả kết quả.

Vấn đề cốt lõi cần giải quyết:
- **Ranh giới bản tin trên TCP**: client gửi liên tục, bị xé lẻ hoặc gộp gói ➔ server phải tách đúng từng bản tin và chặn dữ liệu lỗi trước khi đưa vào xử lý.
- **Lệch tốc độ gửi/xử lý (Backpressure)**: client gửi nhanh hơn worker xử lý ➔ hàng đợi giới hạn `K` phải chặn luồng nhận thay vì để RAM phình vô hạn.
- **Thực thi song song an toàn**: worker xử lý ngoài khóa của hàng đợi; truy cập trạng thái dùng chung không data race, không deadlock.
- **Đóng sạch khi hết dữ liệu hoặc gặp lỗi**: xử lý nốt các bản tin hợp lệ đã vào hàng đợi, đánh thức và `join()` hết mọi thread mà không bị treo hay `std::terminate`.

### 6.2. Phạm vi chức năng
- **TCP & Framing**: nhận dữ liệu theo định dạng `[4-byte length][payload]` (trần `65536` byte), xử lý đúng partial `recv`, frame rỗng (`0` byte), byte `\0`, quá trần (`> 65536`), EOF đúng ranh giới và frame cắt cụt.
- **Bounded Queue & Worker Pool**: hàng đợi có sức chứa cố định `K` (ví dụ `K = 5`) đồng bộ bằng `mutex` + `condition_variable`; 2–4 worker thread lấy bản tin ra xử lý song song **bên ngoài mutex của hàng đợi**.
- **Xác nhận kết quả**: mỗi bản tin hợp lệ được xử lý và kiểm tra được tính toàn vẹn (đủ số lượng, đúng nội dung/ID, không mất, không trùng).
- **Xử lý lỗi & Shutdown**: khi client đóng kết nối sạch hoặc gửi frame lỗi, ngừng đẩy thêm vào hàng đợi, đóng hàng đợi, cho worker xử lý nốt phần hợp lệ còn lại rồi thoát sạch.

### 6.3. Giới hạn phạm vi (Không làm)
- Không dùng `epoll` / non-blocking event loop.
- Không viết giao thức ứng dụng phức tạp (không HTTP, không KV/Redis parser, không lưu đĩa).
- Không dùng lock-free hay tối ưu benchmark hiệu năng.

### 6.4. Các nhóm thiết kế cần tự quyết định
Người học tự chọn kiến trúc và cách cài đặt cho 5 vấn đề sau (không có code mẫu):
1. **Luồng thực thi & Ownership**: tổ chức quan hệ giữa luồng đọc socket, `BoundedQueue`, nhóm worker và nơi chứa kết quả (xử lý 1 kết nối hay nhiều kết nối; ghi nhận kết quả tại server hay gửi phản hồi ngược về client).
2. **Biên giao thức TCP**: cách phân biệt rạch ròi giữa EOF hợp lệ, frame cắt cụt và header quá trần để không đưa dữ liệu dở dang vào hàng đợi.
3. **Bất biến hàng đợi & Backpressure**: đảm bảo `0 <= size <= K` ở mọi thời điểm và chứng minh luồng nhận thực sự chờ khi queue đầy.
4. **Phạm vi khóa & Tránh Deadlock**: giữ lock đủ ngắn để worker chạy song song; đảm bảo thứ tự khóa nếu dùng từ 2 mutex trở lên và không giữ lock trong lúc `join()`.
5. **Vòng đời Shutdown**: thứ tự đóng kết nối, gọi `close()` trên hàng đợi, drain các bản tin còn lại và `join()` mọi worker (kể cả khi dừng sớm vì frame lỗi).

### 6.5. Tiêu chí hoàn thành
- **Toàn vẹn dữ liệu**: gửi nhiều bản tin (gồm gửi xé lẻ 1–3 byte, gửi gộp nhiều bản tin, bản tin rỗng và chứa `\0`) ➔ tất cả bản tin hợp lệ được xử lý **đúng 1 lần**, khớp hoàn toàn số lượng và nội dung.
- **Backpressure**: khi làm chậm worker hơn tốc độ gửi của client, kích thước hàng đợi không bao giờ vượt `K` và luồng nhận bị chặn chờ đúng cơ chế.
- **Biên lỗi**: khi client gửi header `> 65536` hoặc đóng socket giữa chừng ➔ server từ chối trước khi cấp phát bộ nhớ, không đẩy frame cụt vào hàng đợi, không crash và không làm treo worker.
- **Concurrency sạch**: chạy toàn bộ các kịch bản dưới `TSan` (`TSAN_OPTIONS=detect_deadlocks=1`) không báo data race hay `lock-order-inversion`; mọi thread kết thúc sạch.

---

## 7. Exit Gate 3

Đạt Phase 3 khi làm được 4 việc sau:
- [ ] **Giải thích**: phân biệt data race với race condition; vì sao `cv.wait` bắt buộc có vòng `while`; 4 điều kiện deadlock + cách phá từng điều kiện (và hạn chế của chúng); vì sao TCP cần framing.
- [ ] **Debug**: dùng `TSan` định vị một data race hoặc `lock-order-inversion`, và dùng `GDB` (`thread apply all bt`) chỉ ra nguyên nhân treo của deadlock.
- [ ] **Sửa code**: sửa trực tiếp một lỗi đồng bộ/shutdown trong `BoundedQueue`, một lỗi deadlock, hoặc một vòng `recv` giả định đọc đủ trong 1 lần gọi.
- [ ] **Chạy kiểm chứng Project 3**: vượt qua đủ 4 tiêu chí ở mục 6.5 dưới `TSan` và giải thích được các quyết định thiết kế ở mục 6.4.
