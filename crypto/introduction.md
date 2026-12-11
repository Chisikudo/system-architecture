# KIẾN THỨC NỀN TẢNG (I)

# I / Mục tiêu cơ bản của bảo mậtx
- **Confidentiality** : Giữ dữ liệu bí mật và chỉ ai có quyền mới xem được 
- **Data integrity** : Đảm bảo dữ liệu không bị thay đổi bởi bên không có ủy quyền
- **Origin authenticiation** : Xác nhận nguồn gửi của dữ liệu
- **Non repudiation** : Chứng minh một chủ thể đã thực hiện một hành động
- Ví dụ : TLS là 1 protocol thiết phục người dùng về tính chính danh của website server đồng thời thiết lập 1 kênh giao tiếp an toàn 

# II / TLS 
- Mã hóa bằng key đối xứng (symmetric-key) : Client và Server trước tiên chia sẻ 1 thông tin chung gọi là khóa , từ đó tham gia giao tiếp an toàn hơn . Làm sao chia sẻ khóa bí mật an toàn ? Hai bên chia sẽ các thông tin công khai đã được xác thuật , sau đó chọn ra khóa k và mã hóa bằng khóa RSA công khai của bên nhận . Vì tính chất chỉ có bên nhận mới giải được (dùng khóa bí sờ mật) và xác định duy nhất 1 bên nhận đúng . Làm sao biết khóa RSA công khai của bên nhận ? Khóa công khai nằm trong chứng chỉ được ký bởi CA và bên gửi có thể tìm thấy trong phần nhúng tại trình duyệt bản thân - trình duyệt lưu các CA đáng tin cậy (lưu ý : RSA không phải cơ chế chia sẽ khóa duy nhất)
- Ba bước : (Khóa phiên đơn giản là khóa ngắn hạn cho từng phiên giao tiếp)
+ Lần đầu client truy cập trang web bảo mật , server gửi thông tin bản thân (chứng chỉ + RSA key công khai do CA cung cấp một cách cẩn thận)
+ Client xác nhận chứng chỉ thông qua chữ ký được nhúng trong trình duyệt
+ Client chọn một phiên khóa k ngẫu nhiên rồi mã hóa với khóa RSA server và gửi đi
+ Server giải mã để có phiên khóa k , thứ được dùng trong mã hóa (như AES) hay xác thực (HMAC) tất cả dữ liệu nhạy cảm trong phần còn lại của phiên 
- Vấn đề TLS : 
+ Thuật toán mã hóa yếu (RSA , AES , HMAC , ...) . Có thể bị phá vỡ bởi máy tính lượng tử
+ Việc chọn khóa ngẫu nhiên . Vấn đề lỗi chứng chỉ cũng như bugs 
+ Bị tấn công bởi các kiểu của Phishing attacks 
+ Chỉ bảo vệ trong lúc truyền dữ liệu , nếu máy chủ lưu dữ liệu kém vẫn bị lộ như thường
- *Note* : Phishing attacks là hình thức tấn công mà kẻ tấn công giả mạo một tổ chức hoặc cá nhân đáng tin cậy nhằm đánh lừa nạn nhân (chờ nạn nhân cắn câu như câu cá) . Cyber security = Computer security + network security + software security