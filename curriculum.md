# Lộ Trình Học Systems & Architecture

Mục tiêu: nắm vững nền tảng hệ thống (OS, bộ nhớ, concurrency, mạng) bằng cách tự viết và debug C++ trên Linux/WSL2, sau đó học cách tổ chức kiến trúc phần mềm và xử lý lỗi trong hệ thống phân tán.

Hạn hoàn thành: trước 02/2027.

---

## 1. Thứ tự các Phase

```mermaid
flowchart LR
    P1["Phase 1\nProcess, FD, Pipe"] --> P2["Phase 2\nCache, VM, Caching"]
    P1 --> P3["Phase 3\nConcurrency & TCP"]
    P2 --> P3
    P3 --> P4["Phase 4\nSoftware Architecture"]
    P3 --> P5["Phase 5\nDistributed Resilience"]
    P4 --> P5
```

- **Phase 1 ➔ 2, 3**: nắm cách OS cô lập process và quản lý tài nguyên (FD, pipe) trước khi học bộ nhớ ảo/cache và chia sẻ bộ nhớ giữa các thread.
- **Phase 2 ➔ 3**: hiểu cache line và chi phí truy cập bộ nhớ giúp hiểu vì sao tranh chấp lock làm chậm chương trình đa luồng.
- **Phase 3 ➔ 4**: tự viết code trộn lẫn socket, thread và logic xử lý sẽ thấy rõ vì sao cần tách module và đảo chiều phụ thuộc.
- **Phase 4 ➔ 5**: biết tách ranh giới code rõ ràng trước khi xử lý lỗi mạng, timeout và quá tải.

---

## 2. Cách học

- **Đọc chọn lọc**: đọc đúng chương cần thiết, tóm tắt lại cơ chế bằng lời của mình; không học vẹt cờ hay API (cần thì tra `man`).
- **Tự code C++ để kiểm chứng**: mỗi cơ chế đều viết chương trình nhỏ trên Linux/WSL2, cố tình gây lỗi (deadlock, race, leak, tràn buffer...) rồi dùng công cụ quan sát và tự sửa.
- **Prototype gọn**: ưu tiên chương trình nhỏ đủ chứng minh cơ chế, tránh sa lầy viết parser hay framework thừa thãi.
- **Xong một Phase** khi tự giải thích được cơ chế, tự debug được lỗi cơ bản bằng công cụ và hoàn thành project của Phase đó.

---

## 3. Chi tiết 5 Phase

### Phase 1 — Process, File Descriptors, Pipe & Signals

**Học:**
- User mode / Kernel mode và chi phí vượt ranh giới qua syscall.
- Process và không gian địa chỉ ảo (Text, Data, BSS, Heap, Stack); cô lập lỗi giữa các process.
- Vòng đời process: `fork` (Copy-on-Write), `execve`, `waitpid`, `_exit`; zombie và orphan.
- Quyền và định danh: UID/GID (Real vs Effective), quyền `rwx` trên file/thư mục, Set-UID và hạ quyền (drop privileges).
- Mô hình 3 tầng (FD Table ➔ Open File Description ➔ Inode), reference count, kế thừa FD qua `fork`/`exec`, cờ `O_CLOEXEC` và race khi đa luồng.
- Pipe: bộ đệm giới hạn trong kernel, blocking/backpressure khi đầy, điều kiện EOF (đóng hết write-end), `SIGPIPE`/`EPIPE`.
- Signal cơ bản: `SIGINT`, `SIGTERM`, `SIGCHLD`, nguyên tắc async-signal-safe.

**Bỏ qua:** bảng GDT/IDT/TSS của x86, nhớ thanh ghi syscall, real-time signals/queued signals, POSIX IPC nâng cao.

**Đọc:** OSTEP Ch. 4–6; TLPI Ch. 8–9, 15, 24–27, 44 (chọn mục tương ứng); `man 2 fork`, `execve`, `dup`, `man 7 pipe`.

**Project 1 — Mini-Shell (C++):**
- Chạy chương trình ngoài (tìm qua `PATH`), chờ kết thúc và xử lý exit status.
- Built-in: `cd` và `exit`.
- Pipeline: `cmd1 | cmd2` (có thể mở rộng nhiều lệnh), quản lý đúng FD để không treo.
- Redirection: `<`, `>`, `>>` (mở file lỗi thì báo lỗi và không chạy lệnh).
- Signal: `Ctrl-C` (`SIGINT`) dừng lệnh đang chạy nhưng không thoát shell.
- Không làm: scripting, job control (`&`), globbing, env expansion, parser quoting/escaping đầy đủ.

**Xong Phase 1 khi:**
- Giải thích được mô hình 3 tầng FD và vì sao quên đóng write-end ở cha làm treo pipeline.
- Giải thích được vì sao `cd` phải là built-in, phân biệt Real/Effective UID, và tái hiện/sửa lỗi rò FD khi thiếu `O_CLOEXEC`.
- Dùng `strace` đọc được chuỗi syscall của lệnh đơn và pipeline; kiểm tra không còn zombie hay rò FD (`/proc/<pid>/fd`).

---

### Phase 2 — Cache, Virtual Memory & Caching

**Học:**
- Phân tầng độ trễ (L1/L2/L3, RAM, SSD, mạng), cache line (64B), spatial/temporal locality, chi phí pointer chasing.
- Bố cục dữ liệu AoS vs SoA, memory alignment và padding.
- Bộ nhớ ảo: page (4KB), page table, TLB, minor vs major page fault, working set, swap, thrashing và OOM killer.
- Caching ở tầng ứng dụng: cache-aside, write-through, write-back; cache invalidation và rủi ro dữ liệu cũ (stale data).

**Bỏ qua:** tự viết allocator (`malloc`), bitmask của Page Table Entry, đọc assembly để profile.

**Đọc:** CS:APP Ch. 6 (6.1–6.4); OSTEP Ch. 18–19; *Latency Numbers Every Programmer Should Know*.

**Project 2 — Micro-benchmark AoS vs SoA & TLB (C++):**
- So sánh AoS và SoA trên 1 triệu phần tử (`g++ -O2`); tăng kích thước payload trong AoS (32B ➔ 128B) và đo L1 cache miss bằng `perf stat`.
- Đo TLB: duyệt mảng cách nhau 1 page (4KB), tăng dần số page chạm (1, 2, 4, ... 1024+) để tìm điểm độ trễ nhảy bậc (lặp nhiều lần, lấy median).
- Quan sát minor page fault khi chạm từng trang 4KB bằng `/usr/bin/time -v`.

**Xong Phase 2 khi:**
- Giải thích được vì sao SoA nhanh hơn AoS qua cache line 64B và khi nào vẫn nên giữ AoS.
- Đọc hiểu các chỉ số `L1-dcache-load-misses`, `cycles`, `instructions` trong `perf stat`.
- Giải thích được TLB miss, minor/major page fault, thrashing và đánh đổi giữa 3 chiến lược cache.

---

### Phase 3 — Concurrency, Deadlock & TCP Framing

**Học:**
- Data race vs race condition; `std::mutex` bảo vệ invariant (tránh lỗi check-then-act).
- `std::condition_variable`: `while` predicate chống spurious wakeup, 2 CV (`not_full`/`not_empty`) và `close()` để thoát sạch.
- Deadlock bugs: 4 điều kiện, 4 cách phá (lock ordering / sắp theo địa chỉ, `std::scoped_lock`, `try_lock` + rủi ro livelock, khái niệm lock-free), avoidance, detect & recover; self-deadlock, join-while-holding-lock và CV hang.
- TCP socket (`socket`, `bind`, `listen`, `accept`, `connect`), bản chất byte-stream, partial `send`/`recv` và EOF.
- Length-prefixed framing (`[4-byte length][payload]`, giới hạn trần payload, phân biệt EOF đúng biên với frame bị cắt cụt).

**Bỏ qua:** cấu trúc lock-free, `memory_order_*`, tự cài futex/semaphore, `epoll`/event loop, raw sockets, sửa IP/TCP headers.

**Đọc:** OSTEP Ch. 28 (28.1–28.2, 28.4), Ch. 30 (30.1–30.2), Ch. 32.3; Beej Ch. 5–6, 7.4, 7.6; `man 2 recv`, `send`.

**Project 3 — Framed TCP Worker Server (C++):**
- Tái sử dụng `BoundedQueue` (Lab 3.1) và length-prefixed framing (Lab 3.2): nhận chuỗi bản tin qua TCP, điều phối qua hàng đợi giới hạn `K` để nhóm worker thread (2–4 thread) xử lý song song ngoài mutex và kiểm chứng tính toàn vẹn.
- Tự quyết định kiến trúc luồng, cách thu thập/phản hồi kết quả, khóa tránh deadlock và trình tự shutdown sạch khi EOF hoặc gặp frame lỗi (quá trần / cắt cụt).
- Kiểm chứng: gửi xé lẻ/gộp/rỗng/`\0`, làm chậm worker để xác nhận backpressure (`size <= K`), biên lỗi không crash hay treo worker, chạy sạch dưới `TSan`.

**Xong Phase 3 khi:**
- Phân biệt được data race với race condition; giải thích vì sao `cv.wait` cần vòng `while`, 4 điều kiện deadlock và vì sao TCP cần framing.
- Dùng `TSan` định vị được data race / `lock-order-inversion` và `GDB` (`thread apply all bt`) chỉ ra nguyên nhân treo của deadlock.
- Tự sửa được lỗi đồng bộ/shutdown trong `BoundedQueue`, lỗi deadlock hoặc vòng `recv` giả định đọc đủ trong 1 lần.
- Project 3 vượt qua các tiêu chí toàn vẹn dữ liệu, backpressure, biên lỗi, shutdown sạch và `TSan`.

---

### Phase 4 — Software Architecture & Modularity

**Học:**
- Deep modules vs shallow modules, che giấu thông tin (information hiding), hạn chế thay đổi lan truyền.
- Coupling, cohesion, chiều phụ thuộc (dependency direction) và tránh phụ thuộc vòng.
- Dependency Inversion / Ports & Adapters: tách logic nghiệp vụ khỏi socket, file, database qua interface.
- Viết unit test chạy hoàn toàn trong bộ nhớ (in-memory fake/mock).
- Định lượng yêu cầu phi chức năng (latency p50/p99, throughput, availability) và ghi lại quyết định thiết kế bằng ADR (bối cảnh, phương án, lựa chọn, đánh đổi).

**Bỏ qua:** học thuộc 23 GoF design patterns, framework Dependency Injection phức tạp.

**Đọc:** *A Philosophy of Software Design* (Ch. 2, 4, 5, 6, 10); *Clean Architecture* (Ch. 15, 19, 22).

**Project 4 — Tách Core Logic khỏi I/O & In-Memory Test (C++):**
- Định nghĩa interface thuần ảo `IStream` (`read`, `write`) và cài `InMemoryStream` dùng `std::vector<uint8_t>`.
- Viết lớp xử lý nghiệp vụ `OrderProcessor` chỉ phụ thuộc `IStream&` (không đụng socket hay file).
- Viết bộ unit test chạy hoàn toàn trong RAM (< 1 giây) kiểm tra các trường hợp hợp lệ và lỗi.
- Viết 1 bản ADR ngắn cho quyết định tách `IStream` khỏi `OrderProcessor`.

**Xong Phase 4 khi:**
- Giải thích được deep vs shallow module, coupling/cohesion và chiều phụ thuộc.
- Thay đổi tầng I/O (TCP / in-memory / file) mà không phải sửa `OrderProcessor`.
- Chỉ ra được chỗ rò rỉ chi tiết hạ tầng (leaky abstraction) và giải thích được đánh đổi trong bản ADR đã viết.

---

### Phase 5 — Distributed Systems, Resilience & Diagnostics

**Học:**
- State authority: server là nguồn trạng thái duy nhất, xác thực và từ chối đề xuất sai từ client.
- Lỗi trong hệ thống phân tán: node crash, mất/lặp gói tin, mạng chậm, network partition.
- Phân biệt phát hiện lỗi (heartbeat, timeout, lease) với xử lý lỗi (dọn stale state, retry có exponential backoff + jitter, circuit breaker).
- Backpressure và load shedding: chặn, drop hoặc từ chối (`ERR_OVERLOAD` / 429) khi quá tải để tránh sập dây chuyền.
- Đánh đổi nhất quán và sẵn sàng: CAP, PACELC, quorum (`R + W > N`).
- Quan sát sự cố cơ bản: structured logging, đếm lỗi/timeout, đo latency p50/p99, dựng lại timeline và tìm nguyên nhân gốc.

**Bỏ qua:** tự code Raft/Paxos, tự cài 2-Phase Commit (chỉ hiểu vì sao nó dễ gây block), triển khai stack giám sát/K8s.

**Đọc:** *Designing Data-Intensive Applications* (Ch. 1, Ch. 8); *Understanding Distributed Systems* (phần Resiliency).

**Project 5 — Client-Server có Heartbeat, Load Shedding & State Authority (C++):**
- Server TCP kiểm tra đề xuất trạng thái từ client và từ chối nếu không hợp lệ.
- Theo dõi `last_seen` của client: quá 3 giây không có Ping thì đánh dấu `DISCONNECTED` và dọn state.
- Khi hàng đợi đạt ngưỡng (ví dụ 80%), trả về `ERR_OVERLOAD` ngay thay vì nhận thêm.
- Ghi structured log (`timestamp`, `client_id`, `request_id`, `event`, `queue_depth`), đếm số timeout/từ chối và in latency p50/p99 khi kết thúc.
- Thử nghiệm: `kill -9` client để kiểm tra dọn state sau 3s; bắn tải vượt ngưỡng để kiểm tra load shedding; dựng lại timeline sự cố từ log.

**Xong Phase 5 khi:**
- Giải thích được khác biệt giữa phát hiện lỗi và xử lý lỗi, vì sao retry cần backoff + jitter, vì sao server giữ state authority và trade-off CAP/quorum.
- Project 5 dọn state sạch sau timeout, từ chối tải quá ngưỡng không crash và xuất đúng log/p50/p99.
- Đọc được log để dựng lại diễn biến sự cố và chỉ ra nguyên nhân gốc.

---

## 4. Công cụ sử dụng

| Công cụ | Dùng để làm gì |
| :--- | :--- |
| `g++` / `CMake` | Biên dịch C++20 với `-Wall -Wextra`, cấu hình build |
| `gdb` | Kiểm tra stack trace, chẩn đoán crash và deadlock (`thread apply all bt`) |
| `strace` | Theo dõi syscall (`fork`, `execve`, `pipe`, `dup2`, `recv`, `send`) |
| `perf` / `/usr/bin/time -v` | Đo cache miss, cycles, TLB miss và page fault |
| `TSan` (`-fsanitize=thread`) | Bắt data race và `lock-order-inversion` lúc chạy |
