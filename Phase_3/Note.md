# Docs Phase 3 : Concurrency
__(1 trong 3 vấn đề trụ cột trong thiết kế máy tính)__


# Locks 
- Ý tưởng cơ bản : Là 1 cơ chế đồng bộ cho phép dev quyền tối thiểu can thiệp vào lịch do os sắp xếp sẵn cho các đối tượng thực thi vào các critical section (phần quan trọng) và trở thành owner
- Vấn đề xây dựng 1 lock hiệu quả : Đảm bảo tính loại trừ lẫn nhau với chi phí thấp (và 1 số thuộc tính) . Chúng ta sẽ tập trung vào việc khai thác các phần cứng chuyên biệt
- Tiêu chí đánh giá : 
+ Tính loại trừ lẫn nhau (Mutual Exclusion) : Tối đa 1 thread tại 1 thời điểm 
+ Tính công bằng (Fairness) : Đảm bảo tính công bằng khi tranh dành lock
+ Tính hiệu năng (Performance) : Chi phí phát sinh do việc sử dụng lock (có nhiều trường hợp)

## I / Kiểm soát ngắt (Controlling Interrupts)
- Điều đầu tiên để đảm bảo Mutual Exclusion là vô hiệu hóa ngắt trong phần quan trọng . Ví dụ ở đơn nhân ta chỉ cần dis/en-able interrupts trong lock/unlock . Đơn giản nhưng nhiều nhược điểm

## II / Primitive hỗ trợ Lock 
**Test - Set (Atomic Exchange)**
- Một trong những thiết kế hệ thống phần cứng hỗ trợ locking đơn giản nhất là test-and-set , hay còn gọi là atomic exchange . Nó đơn giản chỉ là hỗ trợ kiểm tra giá trị cũ và thiết lập giá trị mới một các atomic
- Đơn giản và để hoạt động chính xác trên hệ thống đơn xử lý ta cần preemptive scheduler để cưỡng chế thu hồi CPU từ 1 thread thông qua time interrupts bởi 1 thread trên spin sẽ không nhường CPU

**Compare - Swap (Exchange)**
- Trả về giá trị thực tế tại vị trí bộ nhớ và cập nhật giá trị nếu đoán đúng giá trị tại vị trí đó
- Ở mức độ đơn giản thì cả Test - Set và Compare - Swap khá giống nhau nhưng thật ra Compare - Swap sẽ mạnh hơn (vì có so sánh điều kiện) và được dùng trong wait-free synchronization

**Load-Linked & Store-Conditional**
- Load-Linked đơn giản là lấy giá trị tại vị trí (ptr) vào thanh ghi . Mấu chốt ở Store-Conditional chỉ thành công khi không có lệnh store nào ghi vào địa chỉ ptr trong thời gian giữa 2 thao tác

**Fetch - Add** 
- Tăng giá trị địa chỉ lên 1 theo 1 cách atomic và trả về giá trị cũ dùng cặp giá trị (ticket ; turn)

## III / Vấn đề tài nguyên
- Vì một cách xử lý đơn giản như dùng các primitve lock hoặc nhường CPU khi kiểm tra lock đã bị chiếm không giải quyết được 2 vấn đề là thời gian xoay tốn tài nguyên hoặc đảm bảo rằng luồng sẽ được thực hiện . Ta sẽ bàn lựa chọn phương pháp : Sleep thay vì Spin
- Ta dùng 2 primitive (đơn giản hóa) : park() -> đưa thread vào sleep mode ; unpark(id) -> đánh thức thread id . Race condition : B cho mình vào hàng chờ và chuẩn bị park (đi ngủ) thì ctx switch sang A (giữ lock) ; A giải phóng và nhìn vào B đầu queue mà đánh thức ; sau đó ctx switch B lại gọi park() . Lúc đó B sẽ bị lost wakeup (bất tỉnh vv) . Khi đó ta cần thêm setpark() giúp ghi nhận lời đánh thức
- Trong linux sử dụng futex (bit mutex (32 bit : 31 bit counter + 1 bit 31 lock bị chiếm không) (bit cuối 31 cho biết mutex >= 0 (nếu bit 31 tắt) và ngược lại))
- Linux đã sử dụng 1 chiến lược thông minh hơn : Thay vì cắt giảm thời gian spin rõ rệt và đưa vào hàng chờ thì biết đâu các thread chiếm lock sẽ nhả ra nhanh , và tư duy ấy gọi là two-phase lock . Thread sẽ spin trong pha đầu để lấy lock , nếu thất bại thì ngủ . Linux áp dụng 2-phase lock nhưng chỉ spin 1 lần 

## IV / Bài tập
- W01 : Chạy thử mẫu cơ bản đơn luồng  
- W02 : Cập nhật giá trị lock (flag) atomic không qua trung gian như count đồng thời vì nó chỉ chứa 2 giá trị không thay đổi nhiều như count nên ta có thể thao tác như vậy . Code vẫn đúng (count = 2)
- W03 : Kết quả vẫn đúng với việc thread 0 chạy hết bx vòng thì sang thread 1 
- W04 : Với 1 bị ghi đè giá trị bx lớn hơn . Nên chọn i = số lệnh trong 1 vòng lặp , ngắt ở đó thì 2 thread không xảy ra interrupts 
- W05 : Dùng test-and-set primitive , nhả lock bằng việc đặt lock = 0
- W06 : Đúng mong đợi . Có , khi thiết kế interrupts không hợp lý thì thread sẽ spin đợi lock nhả rất lâu . Để đánh giá ta cứ đánh giá thời gian CPU bị thread đang spin chiếm dụng / thời gian tổng 
(Overhead = Total CPU time spent spining / Total CPU time (N CPUs) * 100 %)
- W07 : 
- W08/9-W10 : Thiết kế lock 2 thread với điều kiện : (flag[ot] == 1) & (turn == ot) 
- W11 : Primitive Fetch - Add
- W12/13 : Hoạt động nhưng khi i lớn thì spin nhiều quá , nên giảm i tăng tần số quét tránh spin
- W14 : Đơn giản nhất là 2 thread 1 CPU và interrupts time lớn thì CPU sẽ tốn thời gian lớn cho việc spin còn yield khi thấy lock đã bị chiếm thì mặc kệ còn bao lâu mới tới interrupts mà nhường thẳng . Số instruction tiết kiệm = Số instruction bị lãng phí cho các lần spin sau
- W15 : Giảm tranh chấp atomic operation , tức chỉ thực hiện kiểm tra set atomic khi vượt qua lệnh check đơn giản mutex = 0 


_________________________________________________________________________________

# Condition Variables 

## I / Định nghĩa 
- Lock bảo vệ vùng dữ liệu chung thế vấn đề xử lý chuyển giap giữa các luồng , tiến trình nên xử lý sao
- Ta dùng biến pthread_cond_t với 2 API :
+ wait() : nhả lock đang chiếm và đưa vào trạng thái ngủ
+ signal(c) : đánh thức thread đang chờ trên biến c 
- Ta cần kết hợp với lock và điều kiện . Nhưng nếu như thế thì chỉ hoạt động ổn với th đơn giản

## II / Đa luồng , đa nhiệm vụ 
- Mesa semantics : A gọi B từ sleep -> ready và tiếp tục chạy
- Hoare semantics : A gọi B từ sleep -> running và chuyển sang sleep
- Luôn kiểm tra điều kiện trước khi tiếp tục (while thay vì if)
- Chia rõ nhiệm vụ và chọn giải pháp đơn giản (dùng 2 biến đk cho 2 loại chức năng ; 1 lock để bảo vệ dữ liệu dùng chung)

____________________________________________________________________________________

# System Calls or Bust - BEEJUS 5

- IP wildcard (0.0.0.0) : Yêu cầu sử dụng mọi IPv4 cục bộ phù hợp
- **getaddrinfo(hostname - node , service , hints , res)** : 1 API cung cấp con trỏ (danh sách các cấu trúc địa chỉ) của hostname tùy chỉnh với service tùy chỉnh (nhận cả IPv4,6) với quy định mong muốn hint

- Truyền dữ liệu kiểu Stream (Một luồng byte liên tục) và Datagram (Từng gói độc lập)
- **socket(domain , type , protocol)** : Tạo socket và nhận lại socket descriptor với họ tên miền (địa chỉ) mong muốn truyền theo kiểu *type* tuân theo protocol quy định

- **bind(sockfd , *my_addr , addrlen)** : Gán socket fd vào địa chỉ IP và port cục bộ của máy

- **connect(sockfd , serv_addr , addrlen)** : Yêu cầu kết nối đến các Ip và port server từ xa

- **listen(sockfd , backlog)**: Chờ yêu cầu kết nối và backlog là số lượng yêu cầu tối đa trong hàng 
(getaddrinfo(NULL,...) -> socket -> bind (tạo sockfd cho bản thân , gán vào port & ip) -> listen)

- **accept(sockfd , addrnewsocket , addrlen)** : Chấp nhận yêu cầu qua listen , từ đó có 1 sockfd mới phục vụ cho việc liên lạc với client (có thể dùng close để đóng sockfd nếu không muốn tiếp nhận thêm)

- **send() & recv()** :
+ __send(sockfd , msg , len , flags)__ : gửi dữ liệu msg đi với độ dài là len với tùy chỉnh flags , giá trị trả về là số byte thực tế đã gửi (<= len)
+ __recv(sockfd , buf , len , flags)__ : đọc dữ liệu vào buf với độ dài là len và tùy chỉnh flags , trả về giá trị là số byte đọc được (= 0 là bên kia đóng kết nối)

- **sendto() & recvfrom()** : Giao tiếp phong cách DGRAM (socket datagran chưa kết nối xử lý sao ?)
+ __sendto(sockfd , msg , len , flags , to , tolen)__ : Tương tự send nhưng cần thêm thông tin đích
+ __recvfrom(sockfd , buf , len , flags , from , fromlen)__ : Tương tự recv + thông tin nguồn
(lưu ý : ta vẫn có thể dùng khi thiết lập kết nối ; nên sử dụng sockaddr_storage vì tính tổng quát)


- **close() & shutdown()** : Khi muốn kết thúc phiên kết nối , đơn giản ta có thể dùng close(sockfd) hoặc muốn tùy chỉnh với shutdown(sockfd , how) sau đó dọn dẹp và giải phòng bằng close(sockfd)

- Ngoài ra còn nhiều system call khác như freeaddrinfo , setsockopt , inet_ntop , ...

____________________________________________________________________________________

# Client-Server - BEEJUS 6

## I / A simple stream server-client 
- Server : Phân giải bản thân (NULL + AI_PASSIVE) -> Tạo socket lắng nghe -> Bật hàng chờ kết nối (sức chứa có hạn) -> ... -> Close socket (khi không muốn nhận thêm yêu cầu kết nối)
- Client : Phân giải server -> Tạo socket TCP 1-1 với server -> Yêu cầu được kết nối 
- Nếu chấp nhận , hình thành liên kết , cả 2 gửi/nhận qua send/recv . Kết thúc bằng close có thể tùy chỉnh bằng shutdown 

## II / Datagram Socket
- Đơn giản là dùng recvfrom và sendto . Có thể dùng connect để cố định địa chỉ cho UDP và dùng send , recv . Nó không thiết lập kết nối như TCP . Đơn giản là gán 1 socket với 1 địa chỉ và đơn giản hóa


________________________________________________________________________________________

# MỘT VÀI KỸ THUẬT NÂNG CAO (MỨC CƠ BẢN)

# I / Xử lý nhiều kết nối mạng đơn luồng 
- Chúng ta tập trung vào 3 giải pháp để xử lý nhiều kết nối mà không cần tạo luồng xử lý riêng

- *Blocking & Non-blocking* : System call khiến process sleep cho đến khi toàn bộ điều kiện thõa mãn , socket mặc định được tạo theo kiểu blocking (có thể thay đổi bằng cờ fcntl) -> sẽ gây tiêu hao CPU vô ích khi kiểm tra điều kiện
- *poll()* : Thay vì để từng process kiểm tra điều kiện bằng spin thì ta giao việc đó cho OS bằng việc cung cấp các danh sách fd và OS sẽ báo cho fd cần thiết khi sự kiện hay timeout xảy ra (Cài đặt chi tiết khá dài nhưng đơn giản và dễ hiểu , ta thiết kế thêm các hàm quản lý các kết nối ra/vào)
- *select()* : Cơ chế OS theo dõi các fd gồm 2 cốt lõi : master (danh sách fd đầy đủ) ; read_fds (socket nào đọc được hiện tại) (server đăng ký nhiều socket và xử lý với socket rảnh)

# II / Các vấn đề gửi dữ liệu
- Làm sao để gửi các kiểu dữ liệu mà bên nhận có thể khôi phục đúng giá trị :
+ Cách 1 : Chuyển sang text (67 -> "67" ; 18.367 -> "18.367") . Ưu điểm là đơn giản nhưng chuyển đổi khá chậm và chiếm nhiều dung lượng (hơn cả dữ liệu ban đầu)
+ Cách 2 : Gửi raw , lấy con trỏ dữ liệu rồi đọc thẳng dữ liệu gửi đi qua socket và client chép vào bộ nhớ biến d . Rất đơn giản nhưng nguy hiểm vì bất tương đồng , ... 
+ Cách 3 : Đóng gói . Cách 2 gặp vấn đề bất tương đồng và không di động . Ta sẽ phát triển một cách trao đổi trong đó gồm 3 bước : 1. Thống nhất cách biểu diễn dự liệu , server đóng gói dữ liệu theo dạng quy ước , và client giải theo định dạng ấy . Quan trọng : Độc lập với cách biểu diễn của 2 máy
- Vấn đề send : Không đảm bảo toàn bộ dữ liệu được gửi đi . Nếu ta chỉ đơn giản là gửi đi lần lượt cho tới khi hết dữ liệu , tạm gọi là hàm sendall . Thì làm sao phân biệt các gói dữ liệu tới là một dữ liệu chung hay khác nhau ?
- *Note* : Network Byte Order là quy ước chuẩn sắp xếp byte khi truyền dữ liệu qua mạng 
- Chúng ta đi đến 1 giải pháp quan trọng cho cả cách gửi dữ liệu đúng và nhiều : Đóng gói . Cách đơn giản nhất là thêm Header = Độ dài + Người gửi . Đây chính là sơ bộ của protocol
- Và lúc này ta có cách giải quyết vấn đề sendall tách 1 msg thành nhiều packet -> Ta dựa vào độ dài của packet đầu tiên và giảm dần đến khi ta nhận đủ packet
- Có 2 cách tái tạo msg từ TCP stream :
+ Cách 1 : Dùng độ dài packet đầu tiên của tin nhắn để nhận biết rồi gọi recv đến khi nhận đủ
+ Cách 2 : Gọi recv đẩy vào buffer liên tục . Kiểm tra header xong packet hoàn chỉnh chưa , nếu có thì loại khỏi buffer . Điều kiện : size(buffer) > size_max(packet) . Khá phức tạp với 4 trường hợp recv : chỉ 1 phần packet ; toàn bộ packet ; packet hoàn chỉnh và 1 phần packet tiếp theo ; n packet hoàn chỉnh


____________________________________________________________________________________________________

# DEADLOCKS BUGs

# I / Thông tin sơ bộ về Deadlock
- Tình trạng các thread tranh dành tài nguyên vô thời hạn . Vậy làm sao để ngăn chặn deadlock và làm sao xử lý khi gặp deadlock
- Taị sao deadlock xảy ra ? Có 2 nguyên nhấn lớn : Tính phụ thuộc chéo , đặc biệt trong cách hệ thống lớn và khi xét đến Encapsulation , tức ta chỉ cho người dùng interface còn implem là blackbox thì nếu thiết kế tính phụ thuộc tệ có thể gây ra xung đột 
- Vậy những yếu tố tối thiểu nào để nhận ra deadlock : Mutex (hiển nhiên) ; thread giữ và chờ tài nguyên ; không có cơ chế thu hồi tài nguyên cưỡng chế ; tất cả kết hợp trong 1 vòng khép kín 
- Có 4 hướng xử lý deadlock phổ thông sau : 

- **Prevention** : Thiết kế thứ tự đạt lock không tạo thành vòng lặp
+ Total Order : Quy định thứ tự cố định khi đoạt lock
+ Partial Order : Thiết kế 1 quy định tổng quát với hệ thống lớn khá là dở , nên bạn chỉ xác định thứ tự của các lock có quan hệ phụ thuộc (giống TOPO nhiều tplt)
+ Vấn đề : Thiết kế quy định tốt khó đòi hỏi kiến thức , kinh nghiệm  ; Dev có thể vi phạm quy định 
+ hold-and-wait : Dùng 1 biến lock prevention cho việc đoạt lock (lock cho lock :) Hạn chế rất rõ ràng : đóng gói chỉ nên cung cấp interface chứ chi tiết kỹ thuật cho việc này , và tốn thời gian
+ no-preemption : Trong 1 thao tác nếu đoạt lock không thành , nhả cách lock đã đạt được từ đầu thao tác 
+ mutal loại trừ : Loại bỏ nhu cầu mutal-exclusion ngay từ ban đầu . Có 2 hướng tiếp cận là :
    + lock-free : Không cần khóa cụ thể , chỉ cần đảm bảo ít nhất 1 luồng tiến triển
    + wait-free : lock-free nhưng đảm bảo mọi thao tác hoàn thành trong số bước hữu hạn
    (tạm hiểu khóa cụ thể ở đây là khóa truyền thống kiểu 1 biến lock)
Ví dụ : Dùng CAS hoặc LL/SC

- **Avoding (Thông qua lập lịch)** : Ta có thể né tránh deadlock nếu như có thông tin các lock mà CPU sẽ sử dụng , khi đó 1 lịch thông minh có thể thiết kế thứ tự chạy không gây ra deadlock . Vấn đề là : Hy sinh hiệu năng , để đảm bảo an toàn đôi khi lịch không được lắp kín dù thực tế chạy vẫn an toàn -> Phương pháp rất hạn chế 

- **Detect & Recover** : Thay vì ngăn chặn deadlock , ta tìm 1 phương pháp để phát hiện và xử lý . Ví dụ : 1 hệ thống thương mại mà bạn biết nó chỉ xảy ra deadlock 1 lần vào đầu năm ngày 1/1 . Vậy làm thế nào để phát hiện và xử lý :
+ Phát hiện : Một bộ công cụ phát hiện deadlock chạy định kỳ ; sơ đồ tài nguyên ; kiểm tra chu trình
+ Xác định : Nếu các điều kiện thõa mãn thì OS cần xác định đúng phạm vi đối tượng deadlock
+ Khôi phục : Khởi động lại 

## Lab 3.1 :  Bài tập thực hành OOP 