# **ARGON 2** && **scrypt**

# I / Hai hàm là gì và tác dụng ?
- Là 1 hàm yêu cầu nhiều bộ nhớ , được dùng trong pass hashing và proof of work
- Hàm thiết kế tinh gọn hướng đến tốc độ lấp đầy bộ nhớ cao nhất và tận dụng hiệu quả nhiều đơn vị tính toán , đồng thời bảo vệ trước các cuộc tấn công . Biến thể chính : argon2id . Là sự kết hợp của 2 phiên bản : Argon2i (truy cập bộ nhớ không phụ thuộc vào dữ liệu) và Argon2d (truy cập bộ nhớ phụ thuộc dữ liệu) -> tương tự i trong nửa đầu và d trong phần còn lại
- Cần 1 hàm nén G và hàm băm H (H đảm bảo output <= 64) (dùng BLAKE2b nhé :3)
- scrypt dùng PBKDF2-HMAC-SHA256

# II / Tại sao phải mã hóa bằng 2 hàm này
- Vậy tại sao không dùng SHA-256 mà dùng Argon2 ? Vì SHA-256 quá nhanh , 1 GPU có thể tính hàng tỷ hash SHA-256 1(s) và với việc bảo mật : nhanh là điểm yếu . Trước tiên ta dùng Salt để chặn việc dùng bảng hash có sẵn (công khai) và 2 mật khẩu bởi 2 người dùng giống nhau nhưng khác hash . 
- Các thuật toán như : PBKDF2 , bcrypt làm chậm đi bằng việc lập lại tính toán . Còn scrypt và argon là memory hard , mỗi lần tính toán cần lượng RAM lớn và truy cập theo kiểu khó rút gọn . 
(User bình thường đăng nhập 1 lần nên chả cảm giác gì nhưng kẻ tấn công với 1 máy tính thì :3 lĩnh đủ)

# III / Tham số 
- Argon2id có 3 tham số chính :  
+ memory_cost (m) : lượng RAM mỗi lần hash (KiB) (quan trọng nhất trong cả 3)
+ time_cost (t) : số lần duyệt qua vùng RAM 
+ parallelism (p) : số lần dùng cho mỗi lần hash 
- scrypt : N (chi phí CPU/RAM , = 2^k) , r (kích thướng block , 8 byte) và p . RAM dùng xấp sỉ 128 * N * r byte 
- Điều chỉnh thông số sao cho mỗi lần truy cập cần ~ 50-500ms 
(Dùng : Password Storage Cheat Sheet của OWASP)

# IV / Cài đặt chi tiết Argon
- Gọi toàn bộ đầu vào là inp(password , salt , m , t , p , taglen , typeargon , ...) được băm bằng BLAKE2b (cùng phong cách thiết kế ARX giống SHA-256 ở : tCộng , XOR và xoay bit) -> H0 (len = 64 byte)
- RAM (m KiB ; chia thành các block 1024 byte , chia thành p hàng) . Ta sẽ điền 2 hàng đầu từ H0
- Các hàng còn lại ta điền : B[j] = G(B[j-1] , B[ref]) với B[ref] là 1 block cũ được pseudo-random , đây là thứ khiến thuật toán memory hard . 
- *Note* :  Cách chọn ref của argon2(d/i/id) :
+ d : Dựa vào nội dung block trước , tốt để chống tấn công nhưng có thể suy diễn thông tin qua quan sát
+ i : Chọn theo bộ đếm , an toàn nhưng chi phí thời gian và bộ nhớ cao 
+ id : Nửa đầu theo i , nửa sau theo d . Khó quan sát mà đảm bảo đủ chậm
- Cả mảng được duyệt tổng cộng t lần , từ lần 2 lấy kết quả XOR với kết quả cũ 
- Sau cuối XOR các block lại và băm bằng BLAKE2b để ra tag T byte