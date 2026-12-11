# VẤN ĐỀ I : NHẬN BIẾT KHÓA THẬT VÀ LÀM SAO TRÁNH KHÓA GIẢ (KEY VERFICATION)

# I / Vài câu hỏi 
- Vậy thế nào là khóa giả ? Là khóa không phải khóa thật nhưng vượt qua cách ta kiểm tra inp -> out 
- Vậy tỉ lệ gặp khóa giả là bao nhiêu ? Một câu trả lời rất vô dụng là tùy vào cách ta kiểm tra 
- Oke vậy ta không thể tính được cái xác suất 1 cách cụ thể rồi thì phải có cách để đảm bảo né được khóa giả chứ ? Rất tiếc là hầu như không thể chắc chắn là khóa bạn mới giải là thật hay giả , vì muốn biết bạn cần phải có khóa thật (con gà - quả trứng) . Nhưng may mắn thay ta vẫn có nhiều cách để giảm thiểu rủi ro giải phải mã giả .
- Đơn giản nhất là nới rộng độ dài tối thiểu ciphertext và plaintext để cho các khóa giả giải sai sinh ra những từ vô nghĩa thay vì những từ trông có vẻ có nghĩa nhưng sai . Giả sử độ dài là k bit và gọi p là tỉ lệ khóa giả vượt qua kiểm tra , khi đó số khóa giả kỳ vọng là : 2^k * p
- Ví dụ với ASCII : Phép thử là {0->255} -> {0->94} , tức p = (95 / 256)^N với N là số byte (8*N bits)
Khi đó kỳ vọng số khóa giả : ~< 1 khi 2^k * (95/256)^N < 1 -> k + Nlog2(95/256) < 0
-> N > k / log2(256 / 95) ~ N > k / 1.43 . Giả sử khóa 128 bit -> N > 89.5 -> Nmin = 90 byte
- Vậy có cách nào tìm p cụ thể hơn tý chứ ? ->

# II / Entropy (Lượng thông tin bất định)
- Giống như entropy trong nhiệt động lượng học , entropy trong lý thuyết thông tin là đại lượng đo đạc sự bất định của một phân phối xác suất . Ví dụ : tung 1 đồng xu : nguyên chất -> 50|50 -> bất định -> entropy cao ; đồng xu không nguyên chất 1 bên tới 99% -> dễ đoán -> entropy thấp .
- Ta xét biến ngẫu nhiên X với n kết quả có thể xảy ra là x1,x2,... với xác suất tương ứng là p1,p2,...
-> Độ entropy : H(X) = -\sum_{i=1}^{n}p(x_i)\log_2 p(x_i) (bit)
- Ta xây dựng lại công thức từ đầu đỡ bở ngỡ (Nếu đã từng đọc qua lý thuyết trò chơi grundy thì tư duy tìm công thức cũng hơi tương tự thôi) ; Goị H(X) là mức entropy với biến ngẫu nhiên X . Ta xét các thao tác giữa 2 biến ngẫu nhiên x1,x2 để tìm ra các thao tác cần thiết cho H(x1) , H(x2) dựa vào p(x1) , p(x2) :
+ Với hai biến độc lập : H(x1,x2) = H(x1) + H(x2) (p(x1,x2) = p(x1) * p(x2) , ta không hề biết được x(3-i) từ x(i) nên độ bất định là tổng vì ta chưa biết gì về cả 2 dù có 1)
+ Với hai biến phụ thuộc : Rõ ràng ta có thể biết 1 vài thông tin khi đã biết 1 trong 2 -> H(X1 | X2)
+ Với hai biến chưa biết : Rõ ràng là không thể rút gọn -> H(X1 , X2)
-> H(X1,X2) = H(X1) + H(X2 | X1) (độ hỗn loạn khi ta xét cả 2 là độ hỗn loạn khi ta biết 1 trong 2 và độ hỗn loạn khi ta đã biết 1 trong 2 <=> p(x1 , x2) = p(x2 | x1) * p(x1))
- Phép toán phù hợp nhất để chuyển *,/ sang +,- ở đay chính là logarit , vậy cơ số mấy là phù hợp ?
- Trước khi trả lời cơ số log , chúng ta có 1 bộ công cụ tốt để hoạt động , vấn đề còn lại là H(x) thì sao -> Định nghĩ H(x) là độ bất ngờ khi kết quả x xảy ra , tức p(x) càng thấp thì H(x) càng cao -> 
H(x) = f(p(x)) sao cho p(x) giảm thì H(x) tăng . Oke chỗ này hơi phép thuật tý , như đã biết thì nó nghịch đảo với giá trị p(x) , liên quan tới độ bất ngờ khi xảy ra , và loga (idk chỗ này mình lập luận chưa vững lắm) . Ta sẽ dùng Định luật Weber-Fechner và Lý thuyết Triển vọng ta có : H(x) = -log(p(x)) với cơ số chưa biết
- Quay lại công thức và mở rộng lên n , giờ thì đơn giản rồi , H(X) = Sum(p(x) * H(x)) tức tổng độ bất ngờ của X là p(x)(khả năng xảy ra x) * H(x)(độ bất ngờ của x khi xảy ra) => Xong
- À thực ra còn 1 vấn đề nhỏ là cơ số của phép log , và bạn chọn cơ số nào cũng đúng thôi (uhm , cơ bản lấy log base n thì tý lấy lại ^n là xong) . Hệ số ta chọn không thay đổi mối quan hệ của xác suất và độ bất ngờ (p và H) , mà điều chỉnh mức độ thay đổi theo thang đo (ví dụ cùng kiếm được 20m khi đang có 5m , có người sẽ rất rất vui có người chỉ vui chút) , và để đơn giản thì ôi tình yêu của tôi , chúng ta chọn con số 2 làm base và đơn vị là bit
- Giả sử với tiếng anh nhé , 26 chữ cái và nếu phân bố ngẫu nhiên -> H = log2(26) ~4.7 (bit / chữ cái) trong đó bit là vì ta chọn cơ số 2 và chữ cái là đơn vị của biến ngẫu nhiên (ký tự ngẫu nhiên) . Nhưng đó là mọi ký tự trong từ điển tiếng anh xuất hiện ngẫu nhiên dẫn đến phân bổ đều , nhưng bạn biết rồi , với E xuất hiện nhiều hơn hẳn hay sau th thường là u thay vì z hay t thì entropy giảm chỉ còn ~ 4.1 và thậm chí giáo sư Shannon đo đạc thì chỉ tầm 1 bit / 1 ký tự ; nghe rất 3 chấm đúng không , đơn giản là với lựa chọn tiếp theo là lựa chọn nhị phân 50-50 (ye vẫn là do lựa chọn cơ số 2)


# VẤN ĐỀ II : VẤN ĐỀ QUAN SÁT ĐỂ GIẢI KHÓA HOẶC TÌM RA CƠ CHẾ KHÓA
- Tức nếu ban đầu Eve có phân phối M (P(M)) và quan sát được ciphertext c nào đó thì có thêm thông tin từ đó phân phối M thành M | C (P(M | C)) (tức là bổ sung thông tin từ ciphertext không khiến cho phân phối ban đầu thay đổi) . Eve nhìn vào quan hệ ciphertext và plaintext (do cô ấy chọn plaintext) từ đó suy diễn . Ví dụ : A -> 101 , B -> 202 . Ban đầu P(A) = P(B) = 0.5 , sau quan sát : P(A | 101) = P(B | 202) = 0.5 còn P(A | 202) = P(B | 101) = 0 -> Gọi là "Perfect Secrecy" (tính bí mật hoàn hảo)
- Joseph Mauborgne đã chứng minh bắt kỳ khóa có tính lặp đều có thể bị tấn công , vì vậy khóa phải đáp ứng 3 điều kiện :
    + Ngẫu nhiên thực sự 
    + Có độ dài bằng thông điệp (plaintext)
    + Không bao giờ được sử dụng lại
- Shannon chứng minh : Ba điều kiện trên và entropy của khóa cao hơn entropy của plaintext là tiên quyết cho tính bảo mật hoàn hảo -> Mã dùng một lần (One-Time Pad) . Có thể mã khóa chữ cái giống mật mã Vigenère nhưng thực sự ngẫu nhiên , độ dài bằng ít nhất thông điệp và không bao giờ được sử dụng lại
- One-Time Pad (OTP) là một chuỗi bit khóa K (= độ dài văn bản gửi và nhận) được sinh ngẫu nhiên (đảm bảo ngẫu nhiên thật sự) chỉ được dùng 1 lần và được dùng mã/giải bằng cách XOR . Eve khi tấn công thường chỉ biết C hoặc P , mà K = C XOR P nên chỉ khi biết 2 trong 3 (thường là biết thêm khóa K) thì OTP mới vô dụng -> Đây chính là OTP :3 