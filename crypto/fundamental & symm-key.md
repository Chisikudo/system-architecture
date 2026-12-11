# KIẾN THỨC NỀN TẢNG (II)

# I / Symmetric Key (SKES) 
- Sơ đồ gồm tối thiểu 5 phần :
+ Không gian văn bản gốc - M
+ Không gian văn bản mã hóa - C
+ Tệp khóa - K
+ Họ các hàm mã hóa E(k) : M(k) -> C(k) (với mọi k thuộc K)
+ Họ các hàm giải mã D(k) : C(k) => M(k) (với mọi k thuộc K)
- Quy trình gửi thông tin từ A -> B :
+ Gửi an toàn 1 khóa K (TLS)
+ A mã hóa đoạn văn bản M -> E(M , K) và gửi đi internet
+ B nhận E(M,K) và giải M = D(E(M , K) , K) , còn nghe lén Eve không có khóa K nên ggwp
- Vấn đề của mã hóa đối xứng : Phải có kênh truyền tin an toàn và hoàn toàn có thể phá giải mà không cần secret key K (Alan Turing cùng các cộng sự phá vỡ Enigma Machine)

# II / Khi nào một lược đồ SKES là đủ tốt (an toàn , hiệu quả) ?
- Hai câu hỏi nền tảng : Khả năng của kẻ ác (sức tính toán ; quyền thao tác ; ...) và Mục đích kẻ ác
-> Mô hình bảo mật : Xác định năng lực tính toán của kẻ ác và mục tiêu của chúng . Giả sử rằng chúng ta sẽ luôn đối mặt với kẻ có khả năng tính toán tối đa (đơn nhiên là có giới hạn chứ không phải vô tận tài nguyên tính toán - ví dụ máy tính có 8'699'904 core) , biết mọi thứ về lược đồ trừ khóa riêng tư với mục tiêu nhỏ nhất (nếu def được thì các trường hợp khác dễ hơn sẽ được thôi)
- Kẻ ác có thể tấn công bị động (bao gồm vài thông tin văn bản mã hóa hoặc gốc) hoặc chủ động như việc gửi và nhận lại mã hóa văn bản hoặc các kiểu tấn công ẩn như hối lộ , blackmail , ... hoặc theo dõi các yếu tố của lược đồ (thời gian mã/giải mã , mức độ điện năng tiêu thụ , ...)
- Mục đích tối thượng đơn nhiên là biết khóa K , còn không thì giải mã đoạn văn gốc với không cần khóa K , hoặc tệ nhất là vài thông tin ví dụ độ dài , ... -> Một lược đồ mà kẻ ác có thể biết K hoặc giải mã ngược thì hoàn toàn vô dụng còn chỉ khi đoạn mã hóa đã ẩn toàn bộ thông tin mới gọi là an toàn chuẩn

- Một thiết kế tốt : An toàn chuẩn khi gặp kiểu tấn công bằng việc chọn văn bảng và giải mã (Eve không thể nhận một đoạn mã hóa bất kỳ rồi chọn và nhận lại một đoạn mã hóa khác mà giải ra quy luật) 
- Yêu cầu : Thuật toán hiệu quả cho Ek và Dk ; k phải có kích thước đủ nhỏ nhưng vét cạn là bất khả thi ; tính an toàn ; AN TOÀN NGAY CẢ KHI ĐỐI MẶT VỚI NGƯỜI THIẾT KẾ RA NÓ
- Một lưu ý nhỏ cho người tấn công : Khi đoạn văn bản ngắn thì các khóa giả có thể cho ra một đoạn văn bản có ý nghĩa . (lý thuyết min = 30 nhưng thực tế là vài trăm , tý giải thích hehe)
- Quy ước chung : 2^40 = quá ít , 2^50 = ít , 2^64 = khả thi , 2^80 = hiếm khi khả thi , 2^128 = vô lý
- Mức độ an toàn của lược độ là l bit nếu như cách tấn công nhanh nhất nhắm vào xấp sỉ 2^l phép toán
- *Note* :
+ Mạng lưới bitcoin thực hiện 2^80 phép băm mỗi giờ
+ Con số 2^128 là bất khả thi vì giới hạn Landauer (năng lượng thay đổi 1 bit thông tin không thuận nghịch ở nhiệt độ T là Emin = 365 * N * kB * T * ln(2)) , thay T = 300K , N = 2^128 ~ 3,34 * 10^38 * m với m là số thao tác bit trung bình (tầm vài trăm - ngàn) => Cần ít nhất 3000 GW >> 2500-3000 GW toàn bộ năng lượng trái đất -> Thực ra vẫn phá được nếu văn minh nhân loại lên đủ cao (hi vọng còn sống đến lúc để thấy con số này trở thành khó thậm chí khả thi thay vì vô lý . Plz AI do smth)
+ Còn 2^256 : Vượt quá tổng năng lượng vũ trụ đang quan sát được  
+ Tại sao trên lý thuyết độ dài chỉ cần 30 ký tự là hiếm khi gặp khóa giả ? Và tại sao khi đi vào thực tế lại lên đến vài trăm ? Vì các ngôn ngữ tự nhiên như tiếng việt , tiếng anh , ... có một số quy luật cho phép ta biết các thông tin , gọi là tính dư thừa thông tin (ở mức rất cao) (ví dụ trong tiếng anh E chiếm đến 12,7% ; ở tiếng việt hiếm (không) có oe , oa , io , ... ; tuân theo ngữ pháp , ...)

# III / Các cách mã hóa và giải mã
- Chúng ta sẽ giả sử các ký tự đơn vị bao gồm tiếng anh nhé (26 chữ : a -> z = 0 -> 25)
- Cách đơn giản nhất là dùng một bản hoán vị , tổng cộng ta có 26! bảng tương ứng 26! (~ 2^88,4) cách mà ta mã hóa và giải mã . Nhưng nếu để giải thì rất đơn giản , ta đã biết quy tắc đơn giản là : e xuất hiện nhiều nhất (12,7%) , tới t (9,1%) , ... chỉ cần cho chạy thật nhiều từ và thống kê lại -> Ta có được bảng phân phối mẫu rồi từ đó suy ngược ra từ nào tương ứng với e,t,a,... (O(26! * N) -> O(N))
- Quy tắc (do 1m tự đúc kết) : Làm thuần logic thì rất dễ phá (trừ phi bạn nghĩ ra cái gì đó quá thiên tày) , phải thêm tý ngẫu nhiên vào!!!
- Phương pháp đa bảng : Sử dụng nhiều phép hoán vị khác nhau (1 input -> k output)
- Ví dụ : Mã Vigenère :
+ Chọn một từ không lặp ký tự (ví dụ : C = TRIEU) (j = i % 5 = size(TRIEU))
+ Mã hóa : st(n) -> ts(n) : ch[i] -> (ch[i] + C[j]) % 26 
+ Giải mã : ts(n) -> st(n) : ch[i] -> (ch[i] - C[j] + 26) % 26
- Vẫn thử đếm phân phối thì phân phối sẽ đều hơn (kỳ vọng là thế :3)
- Điểm yếu : Phụ thuộc vào C , nếu C ngắn quá thì Eve vét cạn C mà kiếm luôn và C lặp lại
- Giờ mình cùng thử giải bài toàn tổng quát hơn (Khóa là lặp của 1 từ không lặp ký tự ; Phép biến đổi phức tạp hơn : E = F(c1 , c2) và D = G(c1 , c2)) và số lượng ký tự cơ bản là n:
+ Tìm độ dài ước lượng của từ . Dùng dãy AAAA...A (độ dài từ 1 -> n + 1) , sau khi mã hóa nếu đầu giống cuối thì đó chính là độ dài từ -> Gọi là l 
+ Tìm khóa , ờ thì dù lặp theo chu kỳ hay quy luật của Vigenère chuẩn vẫn nghĩ ra cách giải (id) . Nhưng giả sử ta chỉ cần quan tầm từ , khóa chỉ là lặp lại thôi , cái ta cần là giải được từ 
+ Đầu tiên ta sẽ thử mọi xâu toàn ký tự ch[1->n] (len = l) và thu được bảng thống kê . Có n^2 kết quả và chỉ có n * l ô , nhưng làm sao để giải ra thì idk again :> 