# POWERFILE — NHẬT KÝ GPT VÀ ĐẶC TẢ DỰ ÁN

> **Quy tắc bắt buộc:** Đọc `SPEC.md` trước tiên khi bắt đầu mọi phiên làm việc PowerFile. Đọc nhật ký này ngay sau đó.

# PHẦN I — SPEC.MD (TÀI LIỆU ĐỌC ĐẦU TIÊN)

Nguồn: `powerfile_standalone_work/SPEC.md` trên nhánh `main`.
SHA lúc đọc: `8cf7efa13de9876208c15b138f388b3fb29f86aa`.

# SPEC.md --- Đặc tả phần mềm xử lý và chuyển đổi định dạng tập tin

> **Trạng thái:** Bản đặc tả đang xây dựng --- chưa hoàn tất, chưa phải
> thiết kế triển khai cuối cùng.\
> **Phạm vi:** Đây là một dự án phần mềm độc lập, hoàn toàn tách biệt
> với Nexus Monitor.\
> **Nguyên tắc làm việc:** Chỉ ghi nhận yêu cầu đã được người dùng nêu
> hoặc xác nhận. Các điểm chưa xác nhận được đánh dấu rõ, không tự ý
> chốt.

------------------------------------------------------------------------

## 1. Mục tiêu dự án

Xây dựng phần mềm xử lý tập tin theo từng khối bit, chuyển mỗi khối
thành số nguyên chính xác, phân rã số nguyên đó thành tổng các lũy thừa,
rồi lưu các cặp cơ số--số mũ trong một định dạng nhị phân mới.

Định dạng mới phải hỗ trợ giải mã ngược để khôi phục chính xác tập tin
nguồn, từng bit một.

Phần mềm phải ưu tiên tốc độ xử lý cao nhất có thể trên phần cứng thực
tế, đồng thời giữ nguyên tính chính xác toán học và khả năng khôi phục
dữ liệu.

## 2. Phạm vi xử lý tập tin nguồn

### 2.1. Đọc dữ liệu

-   Đọc chính xác số bit của tập tin nguồn.
-   Không được giả định rằng kích thước tập tin luôn là bội số của một
    byte hoặc một khối xử lý.
-   Phải bảo toàn thứ tự bit của dữ liệu nguồn.
-   Không được làm mất hoặc tự ý thêm dữ liệu ngoài quy tắc padding được
    mô tả dưới đây.

### 2.2. Chia khối

-   Chia dữ liệu thành các khối có kích thước cố định `2^24` bit.
-   Kích thước mỗi khối đầy đủ là `16,777,216` bit, tương đương
    `2,097,152` byte (2 MiB).
-   Mỗi khối được xử lý độc lập về mặt tính toán.
-   Khối cuối có thể không đủ `2^24` bit.

### 2.3. Khối cuối và padding

Nếu khối cuối thiếu bit để đủ `2^24` bit:

-   Thêm các bit `0` vào phía sau dữ liệu cuối cùng của khối.
-   Ghi nhận số bit `0` đã thêm trong một dãy phụ có độ dài **16 bit**,
    theo yêu cầu hiện tại.
-   Khi giải mã, dùng thông tin padding và số bit gốc để loại bỏ đúng
    phần bit được thêm, không làm thay đổi dữ liệu nguồn.

**Điểm chưa giải quyết:** Trường 16 bit chỉ biểu diễn được các giá trị
từ 0 đến 65,535, trong khi số bit padding của một khối `2^24` bit về lý
thuyết có thể lớn hơn. Không tự ý đổi trường này thành 24 bit. Cần người
dùng quyết định cách xử lý giới hạn biểu diễn và vị trí/định dạng lưu
dãy phụ 16 bit.

## 3. Chuyển đổi khối thành số nguyên

-   Mỗi khối `2^24` bit được chuyển thành một số nguyên thập phân chính
    xác.
-   Phải sử dụng kiểu số nguyên độ chính xác tùy ý (Big Integer hoặc
    tương đương).
-   Không dùng số thực dấu phẩy động để biểu diễn hoặc quyết định giá
    trị số nguyên.
-   Phải bảo đảm không mất bit, không tràn số và không làm tròn.

**Điểm chưa xác nhận:** Quy ước thứ tự bit khi chuyển chuỗi bit thành số
nguyên (ví dụ MSB-first hay quy ước khác) chưa được người dùng chốt.
Không được coi đề xuất trước đó là quyết định cuối cùng.

## 4. Thuật toán phân rã số nguyên thành tổng lũy thừa

Với mỗi khối, gọi số nguyên chính xác thu được là `N`.

### 4.1. Mục tiêu tối ưu số lượng số hạng

Với số nguyên không âm `N` của một khối, tìm các cặp `(x_i, y_i)` sao cho:

\[
N = \sum_{i=1}^{k} x_i^{y_i}
\]

Mục tiêu ưu tiên số một là:

\[
\boxed{k_{\min}=\min\left\{k : N=\sum_{i=1}^{k}x_i^{y_i}\right\}}
\]

Nói cách khác, phải tìm dãy có **ít số hạng nhất**, không phải chỉ chọn lũy thừa lớn nhất tại mỗi bước. Giảm `k` trực tiếp làm giảm số bản ghi 64 bit và dung lượng dữ liệu mã hóa.

Các nguyên tắc bắt buộc:

- Mọi số hạng phải có giá trị dương; số hạng 0 không được đưa vào tổng tối thiểu.
- Tổng phải bằng chính xác `N`, không làm tròn và không dùng số thực dấu phẩy động để quyết định.
- Không giới hạn cơ số ở 2.
- Không được xem greedy/lấy lũy thừa lớn nhất rồi trừ phần dư là thuật toán tối ưu toàn cục.
- Chỉ được công bố `k_min` khi thuật toán đã chứng minh không tồn tại biểu diễn với ít số hạng hơn.
- Nếu hết thời gian hoặc hết ngân sách tìm kiếm mà chưa chứng minh được, phải báo rõ `best-found`/chưa chứng minh tối ưu; không được gắn nhãn `optimal`.

### 4.2. Miền cơ số, số mũ và quy tắc biên

- `x` và `y` là số nguyên không dấu 32 bit, miền inclusive `0..2^32-1`.
- Với `x > 0`, `x^0 = 1`.
- Với `y > 0`, `0^y = 0`; số hạng có giá trị 0 bị loại khỏi tổng.
- Không sử dụng `0^0`; bản ghi `(0,0)` không hợp lệ.
- Số hạng có giá trị 1 dùng cặp chuẩn `(1,1)`. Không dùng `(x,0)` làm cách mã hóa chuẩn cho số hạng 1.
- Cặp `(1,1)` mã hóa thành `0x0000000100000001`, không trùng dấu phân cách 64 bit toàn 0.
- Nếu `N=0`, tổng tối thiểu có `k=0` số hạng; khối được biểu diễn bằng đoạn không có bản ghi số hạng. Quy tắc này cần được phối hợp với định dạng khối/metadata trước khi khóa định dạng.

### 4.3. Các hệ quả toán học và thứ tự tìm kiếm

- Nếu `1 <= N <= 2^32-1`, luôn tồn tại biểu diễn một số hạng `N = N^1`, do đó `k_min=1` đã được chứng minh.
- Với `N > 2^32-1`, lời giải một số hạng chỉ tồn tại nếu `N` là một lũy thừa hợp lệ `x^y` trong miền đã quy định. Phải kiểm tra bằng số học nguyên chính xác.
- Nếu không có lời giải một số hạng, bài toán tiếp theo là tìm lời giải hai số hạng; sau đó tăng `k` theo phương pháp tìm kiếm có chứng minh hoặc dùng thuật toán tối ưu tổ hợp có cận hợp lệ.
- Tập ứng viên có thể rất lớn. Cần nghiên cứu sinh ứng viên, căn nguyên, cận toán học, Branch and Bound, tìm kiếm có giới hạn và song song hóa. Mọi cắt tỉa phải có chứng minh rằng không loại mất lời giải tối ưu.
- Có thể cung cấp hai chế độ riêng: (a) `optimal-proven`, chỉ trả kết quả tối ưu khi có chứng minh; (b) `best-found`, trả lời giải chính xác tốt nhất tìm được trong ngân sách thời gian nhưng đánh dấu chưa chứng minh tối ưu.
- Không được âm thầm chuyển từ chế độ tối ưu sang heuristic.

### 4.4. Trạng thái triển khai hiện tại

Bản nâng cấp MVP hiện tại mới thực hiện được:

- Trường hợp `1 <= N <= 2^32-1`: ghi đúng một số hạng `(N,1)`, là tối ưu đã chứng minh.
- Trường hợp `N=0`: ghi không có số hạng.
- Trường hợp `N > 2^32-1`: dùng khai triển nhị phân chính xác làm phương án dự phòng; phương án này bảo đảm tổng đúng nhưng **không bảo đảm số lượng số hạng nhỏ nhất**.
- Bộ giải mã đã được mở rộng để tính lũy thừa tổng quát trong miền trường 32 bit, thay vì chỉ chấp nhận các bản ghi dạng `2^k` và `1^1`.

Vì vậy, bộ tìm kiếm `k_min` tổng quát vẫn là phần việc cốt lõi chưa hoàn thành. Không được coi MVP hiện tại là bộ nén tối ưu hoặc định dạng sản phẩm cuối cùng.

## 5. Định dạng lưu trữ nhị phân mới

### 5.1. Bản ghi số hạng 64 bit

Mỗi số hạng lũy thừa được lưu bằng đúng 64 bit:

  Vị trí trong bản ghi         Độ dài Nội dung
  ---------------------- ------------ --------------------------
  32 bit đầu                   32 bit Cơ số `x`
  32 bit sau                   32 bit Số mũ `y`
  **Tổng**                 **64 bit** **Một cặp cơ số--số mũ**

Các cặp được ghi tuần tự theo thứ tự thuật toán tìm được.

### 5.2. Dấu phân cách giữa các khối

Người dùng đã xác nhận:

-   Giữa hai khối `2^24` bit liên tiếp, ghi một vùng phân cách dài đúng
    64 bit.
-   Toàn bộ 64 bit của vùng phân cách đều bằng `0`
    (`0x0000000000000000`).
-   Mục đích là phân biệt ranh giới giữa các khối.

Vì vậy, một giá trị bản ghi 64 bit bằng 0 được dành riêng làm dấu phân
cách; không được dùng nó làm bản ghi số hạng hợp lệ.

Để điều kiện này đúng, miền cơ số/số mũ hợp lệ phải được xác định sao
cho không có cặp hợp lệ nào mã hóa thành 64 bit toàn 0.

### 5.3. Sơ đồ cấu trúc tổng quát

``` text
[Khối 1: bản ghi 64 bit][bản ghi 64 bit]...
[64 bit toàn 0 — dấu phân cách]
[Khối 2: bản ghi 64 bit][bản ghi 64 bit]...
[64 bit toàn 0 — dấu phân cách]
[Khối 3: bản ghi 64 bit]...
[EOF]
```

Dấu phân cách được yêu cầu **giữa các khối**. Cách biểu diễn khối cuối
tại EOF và cách biểu diễn một khối không có số hạng cần được quy định
đầy đủ trong phần định dạng cuối cùng.

### 5.4. Các chi tiết định dạng còn mở

-   Thứ tự byte (endianness) khi ghi từng bản ghi 64 bit chưa được xác
    nhận.
-   Cách xác định số lượng khối và số bit gốc cần được chốt.
-   Vị trí, cách đóng gói và cách liên kết dãy phụ padding 16 bit chưa
    được chốt.
-   Cần quy định rõ trường hợp khối có giá trị `N = 0`, vì khối này
    không có số hạng lũy thừa dương để ghi.
-   Cần quy định cách phân biệt khối rỗng/khối 0 với trường hợp EOF và
    dấu phân cách.

## 6. Quy trình giải mã và khôi phục tập tin

Mục tiêu bắt buộc là giải mã ngược và khôi phục chính xác dữ liệu nguồn.

Quy trình logic dự kiến:

1.  Đọc định dạng nhị phân mới theo từng bản ghi 64 bit.
2.  Nhận diện dấu phân cách 64 bit toàn 0 để xác định ranh giới khối.
3.  Với mỗi bản ghi số hạng, tách 32 bit cơ số và 32 bit số mũ.
4.  Tính chính xác từng lũy thừa `x^y`.
5.  Cộng tất cả số hạng trong cùng khối để khôi phục số nguyên `N` của
    khối.
6.  Chuyển `N` về đúng `2^24` bit theo quy ước thứ tự bit đã được xác
    nhận.
7.  Với khối cuối, sử dụng thông tin số bit gốc/padding để loại bỏ chính
    xác các bit 0 đã thêm.
8.  Ghép các khối theo đúng thứ tự để tạo lại tập tin nguồn.

Điều kiện kiểm chứng:

-   Tổng các lũy thừa của mỗi khối phải bằng chính xác số nguyên của
    khối.
-   Số bit sau giải mã phải đúng bằng số bit ban đầu.
-   Nội dung tập tin sau giải mã phải trùng khớp từng bit với tập tin
    nguồn.

## 7. Yêu cầu tối ưu toán học và cấp phần cứng

Đây là yêu cầu xuyên suốt toàn bộ phần mềm: áp dụng toán học, thuật toán
số học và các kỹ thuật tối ưu cấp phần cứng để đạt tốc độ xử lý nhanh
nhất có thể trên phần cứng thực tế, nhưng không được đánh đổi tính chính
xác.

### 7.1. Tối ưu thuật toán toán học

-   Nghiên cứu và lựa chọn thuật toán Big Integer phù hợp cho phép nhân,
    chia, so sánh và trừ số nguyên lớn.
-   Dùng thuật toán lũy thừa nhanh như exponentiation by squaring, với
    kiểm tra giới hạn để tránh tính toán thừa hoặc tràn.
-   Tối ưu tìm kiếm cơ số và số mũ trong miền cho phép.
-   Tránh tính lại các lũy thừa đã có; cân nhắc bảng tra cứu hoặc bộ nhớ
    đệm khi hiệu quả thực tế chứng minh được lợi ích.
-   Tận dụng các cận toán học để loại bỏ sớm những ứng viên chắc chắn
    không thể là lũy thừa phù hợp.
-   Nghiên cứu chiến lược phân rã nhằm giảm thời gian tìm kiếm và số
    lượng bản ghi, nhưng phải giữ đúng quy tắc phân rã đã được người
    dùng xác nhận.
-   Không dùng phép tính gần đúng để quyết định một lũy thừa có vượt quá
    phần dư hay không.

### 7.2. Tối ưu CPU

-   Tận dụng đa lõi CPU bằng cách xử lý các khối độc lập song song khi
    phù hợp.
-   Khảo sát SIMD và các tập lệnh tăng tốc phép toán số nguyên nếu chúng
    thực sự có lợi cho cấu trúc phép toán.
-   Tối ưu cache L1/L2/L3, căn chỉnh dữ liệu và tính cục bộ bộ nhớ.
-   Giảm cấp phát bộ nhớ động lặp lại và giảm sao chép dữ liệu không cần
    thiết.
-   Tối ưu phân chia công việc giữa các luồng, tránh tranh chấp tài
    nguyên và chi phí đồng bộ quá lớn.
-   Có thể dùng các đường mã chuyên biệt theo tập lệnh CPU, nhưng phải
    có phương án dự phòng tương thích.

### 7.3. Tối ưu bộ nhớ và I/O

-   Đọc/ghi theo khối và dùng bộ đệm phù hợp.
-   Nghiên cứu memory mapping khi có lợi.
-   Giảm số lần truy cập RAM và số lần sao chép giữa các vùng nhớ.
-   Tổ chức dữ liệu để thuận lợi cho truy cập tuần tự và cache.
-   Tách hợp lý các giai đoạn đọc, tính toán, mã hóa và ghi để có thể
    triển khai pipeline.

### 7.4. Song song và pipeline

-   Các khối có thể được phân công cho nhiều lõi xử lý độc lập.
-   Có cơ chế cân bằng tải vì độ khó phân rã giữa các khối có thể khác
    nhau.
-   Có thể chồng lấp đọc khối tiếp theo, tính toán khối hiện tại và ghi
    kết quả khối trước đó.
-   Phải kiểm soát mức sử dụng RAM và số luồng; không tạo quá nhiều tác
    vụ khiến hiệu năng giảm.

### 7.5. Nguyên tắc an toàn số học

-   Không dùng floating point để quyết định kết quả số nguyên.
-   Không chấp nhận tràn số, mất bit hoặc làm tròn.
-   Mọi tối ưu phải cho kết quả chính xác tương đương thuật toán tham
    chiếu.
-   Các phép tính phải kiểm tra giới hạn trước khi ghi vào trường 32
    bit.
-   Có kiểm thử đối chiếu giữa đường mã tối ưu và đường mã tham chiếu.

### 7.6. Đo lường và benchmark

-   Đo thời gian xử lý từng khối và toàn bộ tập tin.
-   Đo số phép thử cơ số/số mũ và số lượng số hạng tạo ra.
-   Đo tốc độ đọc/ghi, mức dùng CPU, RAM và băng thông bộ nhớ.
-   So sánh các thuật toán, cấu hình luồng và phương án tối ưu trên phần
    cứng thực.
-   Chỉ giữ tối ưu có lợi ích được benchmark xác nhận; tránh tối ưu giả
    định làm tăng độ phức tạp mà không tăng tốc.

## 8. Kiểm thử và xác minh

Các nhóm kiểm thử cần có:

-   Tập tin rỗng.
-   Tập tin có kích thước nhỏ hơn một khối.
-   Tập tin đúng bằng một khối.
-   Tập tin có nhiều khối đầy đủ.
-   Tập tin có khối cuối thiếu bit ở nhiều mức khác nhau.
-   Dữ liệu toàn bit 0, toàn bit 1 và dữ liệu mẫu ngẫu nhiên.
-   Các trường hợp số nguyên khối bằng 0 và các giá trị biên của miền cơ
    số/số mũ.
-   Kiểm tra dấu phân cách không bị nhầm với bản ghi số hạng.
-   Kiểm tra khôi phục round-trip: nguồn → định dạng mới → nguồn phải
    trùng khớp từng bit.
-   Kiểm tra kết quả khi xử lý song song phải giống hệt xử lý tuần tự.

## 9. Các quyết định chưa được chốt

1. Quy ước thứ tự bit khi chuyển khối thành số nguyên (MVP hiện tạm dùng MSB-first).
2. Cách lưu số bit gốc và dãy phụ padding 16 bit; trường 16 bit không đủ biểu diễn mọi mức padding có thể có.
3. Cách biểu diễn khối 0, khối cuối và metadata trong định dạng ổn định (MVP hiện dùng header 32 byte và đoạn khối rỗng cho `N=0`).
4. Thứ tự byte (endianness) của bản ghi 64 bit (MVP hiện tạm dùng big-endian).
5. Hệ điều hành mục tiêu, ngôn ngữ lập trình cuối cùng, kiến trúc phần mềm và giao diện người dùng.
6. Thuật toán tổng quát có thể chứng minh `k_min` với hiệu năng chấp nhận được; đây là hạng mục nghiên cứu/phát triển trọng yếu, chưa được giải quyết bởi MVP.

Các quy tắc miền cơ số/số mũ, cặp chuẩn `(1,1)`, loại `0^0`, mục tiêu tối thiểu hóa `k` và dấu phân cách 64 bit toàn 0 đã được xác nhận; không còn là câu hỏi mở.

## 10. Quy tắc quản lý đặc tả

-   Đây là SPEC.md của dự án xử lý và chuyển đổi định dạng tập tin,
    không phải Nexus Monitor.
-   Tiếp tục bổ sung yêu cầu theo mô tả và xác nhận của người dùng.
-   Không tự ý thay thế yêu cầu 16 bit padding, kích thước bản ghi 64
    bit, cấu trúc cơ số/số mũ hoặc dấu phân cách 64 bit toàn 0.
-   Phân biệt rõ nội dung đã xác nhận với nội dung đang chờ quyết định.
-   Chỉ bắt đầu thiết kế triển khai/lập trình sau khi người dùng xác
    nhận đặc tả đã hoàn chỉnh.


## Bổ sung đã xác nhận — miền cơ số/số mũ và số hạng bằng 1

- Cơ số và số mũ đều là số nguyên không dấu từ `0` đến `2^32 - 1`, bao gồm cả hai đầu mút.
- `x^0 = 1` khi `x > 0`; `0^y = 0` khi `y > 0`; không sử dụng `0^0`.
- Số hạng có giá trị 1 dùng cặp chuẩn `(1,1)`, tạo bản ghi 64 bit khác 0 nên không xung đột dấu phân cách 64 bit toàn 0.
- Số hạng bằng 0 không có ích trong tổng tối thiểu và nên được loại khỏi lời giải.
- Mục tiêu là tối thiểu hóa toàn cục số lượng số hạng; chọn tham lam lũy thừa lớn nhất không bảo đảm tối ưu toàn cục.
- Cần quy định riêng cách biểu diễn khối có giá trị 0.


## Nhật ký cập nhật 2026-12-15

- Thay yêu cầu phân rã tham lam bằng mục tiêu chính thức `min k` trên tổng các lũy thừa.
- Bổ sung điều kiện chứng minh tối ưu và phân biệt `optimal-proven` với `best-found`.
- Ghi nhận hệ quả `N <= 2^32-1` (với `N>0`) luôn có lời giải tối ưu một số hạng `N^1`.
- Ghi nhận giới hạn hiện tại của MVP: các khối lớn hơn miền 32 bit vẫn dùng khai triển nhị phân chính xác, chưa tối thiểu hóa số hạng.
- Mở rộng bộ giải mã để cộng lũy thừa tổng quát, xử lý `x^0` khi `x>0`, từ chối `0^0` và không chấp nhận số hạng bằng 0.


---

# PHẦN II — NHẬT KÝ PHÁT TRIỂN TỔNG HỢP (GIỮ NGUYÊN NỘI DUNG LỊCH SỬ)

# POWERFILE — NHẬT KÝ PHÁT TRIỂN TỔNG HỢP

**Ngày cập nhật:** 15-12-2026  
**Phạm vi:** Dự án PowerFile בלבד. Không trộn với Nexus Monitor hoặc các dự án khác.  
**Mục đích:** Lưu lịch sử quyết định, định nghĩa toán học, thiết kế thuật toán, trạng thái mã nguồn, thử nghiệm, vấn đề chưa giải quyết và thứ tự công việc tiếp theo.  
**Nguyên tắc ghi nhật ký:** Phân biệt rõ điều đã được chứng minh, điều mới là ý tưởng, điều đã chạy thử và điều chưa được xác minh. Không nâng một kết quả thử nghiệm nhỏ thành bảo đảm cho mọi khối dữ liệu.

---

## 1. Mục tiêu tổng thể của PowerFile

PowerFile là phần mềm xử lý tập tin theo khối bit. Với mỗi khối đúng:

\[
B=2^{24}=16,777,216\text{ bit}=2\text{ MiB},
\]

phần mềm đọc chính xác các bit, chuyển toàn bộ khối thành số nguyên không dấu chính xác \(N\), rồi tìm biểu diễn:

\[
N=\sum_{i=1}^{k}x_i^{y_i}.
\]

Miền của mỗi cơ số và số mũ:

\[
0\le x_i\le U,\quad 0\le y_i\le U,\quad U=2^{32}-1.
\]

Mục tiêu toán học chính:

\[
\boxed{k_{\min}(N)=\min\{k:N=\sum_{i=1}^{k}x_i^{y_i}\}}.
\]

**Yêu cầu cốt lõi:** tối thiểu hóa số số hạng trên từng khối, đồng thời giữ khả năng tái tạo dữ liệu gốc chính xác. Không được cố định cơ số 2; phải tìm kiếm trên toàn miền cơ số/số mũ hợp lệ.

## 2. Quy ước toán học bắt buộc

- \(x>0,y=0\Rightarrow x^0=1\).
- \(x=0,y>0\Rightarrow 0^y=0\); số hạng 0 không cần trong tổng tối thiểu.
- \(0^0\) bị cấm.
- Giá trị 1 dùng biểu diễn chuẩn `(1,1)`, không dùng `(0,0)`.
- Bản ghi 64 bit của `(1,1)` là `0x0000000100000001`; separator all-zero 64 bit là giá trị khác.
- \(N=0\) có biểu diễn rỗng, \(k=0\).
- Số hạng được phép lặp lại; không có ràng buộc các cặp phải khác nhau.
- Nhiều cặp có thể tạo cùng một giá trị, ví dụ \(2^6=4^3=8^2=64^1\). Tìm kiếm nên khử trùng lặp theo giá trị, nhưng vẫn giữ một witness `(x,y)` hợp lệ để mã hóa.
- Với \(1\le N\le U\), luôn có biểu diễn một số hạng `(N,1)`, nên \(k_{\min}=1\).
- Với \(N>U\), nghiệm một số hạng chỉ có thể là lũy thừa không tầm thường \(x^y\), \(x,y\ge2\); phải xác nhận bằng số nguyên chính xác.
- Lũy thừa trung gian có thể lớn hơn 32 bit, miễn giá trị số hạng không vượt phần dư cần phân tích.
- Không dùng floating-point để xác nhận lũy thừa, tổng hoặc nghiệm.
- Không dùng greedy “lấy lũy thừa lớn nhất” làm bằng chứng tối ưu.
- Khai triển nhị phân là biểu diễn khởi tạo/cận trên hợp lệ, không phải lời giải tối ưu.

## 3. Trạng thái chứng minh và nhãn kết quả

Ba trạng thái cần phân biệt:

### `OPTIMAL_PROVEN`
Có nghiệm chính xác với \(k\) số hạng và đã chứng minh mọi số \(j<k\) đều vô nghiệm.

### `BEST_FOUND`
Có biểu diễn chính xác với \(k\) số hạng, nhưng chưa chứng minh không tồn tại biểu diễn với ít số hạng hơn. Đây là nghiệm tốt nhất đã tìm thấy trong ngân sách tìm kiếm hiện tại.

### `INCOMPLETE`
Chưa có nghiệm, hoặc chưa duyệt hết miền cần thiết, hoặc dừng vì timeout/giới hạn node/RAM/SSD. Không được diễn giải thành vô nghiệm.

Tìm được nghiệm đúng không đồng nghĩa đã chứng minh tối ưu. Timeout không đồng nghĩa `NO_SOLUTION`.

## 4. Các trường hợp đã giải được về mặt toán học

### 4.1. \(N=0\)
Biểu diễn rỗng, \(k_{\min}=0\).

### 4.2. \(1\le N\le U\)
Chọn `(N,1)` vì \(N^1=N\). Do \(N>0\), không thể có \(k=0\). Vì vậy \(k_{\min}=1\).

### 4.3. Kiểm tra nghiệm một số hạng khi \(N>U\)
Cần tìm \(x,y\) trong \(2\le x,y\le U\) sao cho \(x^y=N\). Có thể duyệt số mũ khả dĩ và dùng căn nguyên; mọi xác nhận cuối cùng bằng phép lũy thừa Big Integer có giới hạn. Nếu tìm được thì \(k_{\min}=1\). Nếu muốn kết luận không có nghiệm một số hạng, miền số mũ/cơ số phải được bao phủ đầy đủ.

## 5. Cấp \(k=2\): phân lớp đầy đủ

Với \(N>U\), mỗi số hạng được phân thành tuyến tính (giá trị \(1\ldots U\), bao gồm quy ước \(x^0=1\) và \(x^1=x\)) hoặc lũy thừa không tầm thường \(x^y\) với \(x,y\ge2\). Mọi nghiệm hai số hạng thuộc đúng một trong ba lớp:

### L-L: hai số hạng tuyến tính
\[
N=a+b,\quad 1\le a,b\le U.
\]
Có nghiệm khi và chỉ khi \(2\le N\le2U\).

### L-P: một tuyến tính, một lũy thừa không tầm thường
\[
N=a+x^y,\quad 1\le a\le U,\quad x,y\ge2.
\]
Tương đương tìm lũy thừa trong:
\[
N-U\le x^y\le N-1.
\]

### P-P: hai lũy thừa không tầm thường
\[
N=x_1^{y_1}+x_2^{y_2},\quad x_1,x_2,y_1,y_2\ge2.
\]
Đặt tập giá trị lũy thừa:
\[
\mathcal P_N=\{x^y:2\le x,y\le U,\ x^y\le N\}.
\]
P-P có nghiệm khi và chỉ khi tồn tại \(P\in\mathcal P_N\), \(P\le N/2\), sao cho \(N-P\in\mathcal P_N\).

**Đã chứng minh về mặt toán học:** L-L, L-P, P-P bao phủ đầy đủ mọi khả năng của nghiệm hai số hạng.  
**Chưa hoàn thiện:** thuật toán P-P đủ hiệu năng trên các số nguyên có tới \(2^{24}\) bit và chứng nhận vô nghiệm hiệu quả. Không được gọi P-P đã “giải xong” chỉ vì điều kiện cần-và-đủ đã viết được.

## 6. Thu hẹp miền P-P bằng cách chọn số hạng lớn

Nếu:
\[
N=P+Q,\quad P\le Q,
\]
thì:
\[
N/2\le Q<N.
\]

Vì vậy có thể sinh số hạng lớn \(Q=x^y\) trong khoảng \([N/2,N)\), rồi kiểm tra phần dư \(P=N-Q\) có phải lũy thừa hợp lệ không.

Với \(B=\operatorname{bitlength}(N)\), do \(x\ge2\):
\[
y\le B-1.
\]
Vì \(x\le U<2^{32}\) và \(x^y\ge N/2\), ta có cận:
\[
32y>B-2,
\]
nên:
\[
y\ge\left\lfloor\frac{B-2}{32}\right\rfloor+1.
\]
Giao với \(2\le y\le U\).

Với từng y, ước lượng miền cơ số:
\[
(N/2)^{1/y}\le x<N^{1/y}.
\]
Dùng log để ước lượng, sau đó căn nguyên và Big Integer để hiệu chỉnh biên và xác nhận. Nếu duyệt đủ toàn bộ miền nguyên chính xác mà không tìm thấy P, mới kết luận P-P vô nghiệm.

## 7. Logarit — chiến lược tìm kiếm quan trọng

Người dùng yêu cầu ứng dụng toán học logarit rộng rãi trong bộ giải.

Các mục tiêu dùng logarit:
1. Ước lượng/thu hẹp miền cơ số và số mũ.
2. Tìm lũy thừa nằm trong khoảng \([L,H]\).
3. Phân lớp ứng viên theo log-value hoặc bit-length.
4. Ưu tiên ứng viên gần phần dư.
5. Định hướng phân chia tổng và tìm kiếm tổ hợp.
6. Hỗ trợ cận trong Branch and Bound.

### 7.1. Tránh chuyển BigUInt trực tiếp sang double
Biểu diễn:
\[
N=m2^e,\quad 1\le m<2,\quad e=\operatorname{bitlength}(N)-1.
\]
Khi đó:
\[
\ln N=\ln m+e\ln2.
\]
Mantissa được lấy từ các bit cao; nếu cần dùng log để loại trừ thì phải dùng interval logarithms có làm tròn hướng ra ngoài.

### 7.2. Ước lượng số mũ khi biết cơ số
\[
y\approx\frac{\ln N}{\ln x}.
\]
Sau đó hiệu chỉnh bằng `pow_limited` đến khi:
\[
x^{y_{\max}}\le N<x^{y_{\max}+1}.
\]

### 7.3. Ước lượng cơ số khi biết số mũ
\[
x\approx\exp(\ln N/y).
\]
Sau đó hiệu chỉnh bằng integer nth root và phép lũy thừa chính xác.

### 7.4. Lũy thừa trong khoảng
Với \(L\le x^y\le H\):
\[
\exp(\ln L/y)\le x\le\exp(\ln H/y).
\]
Dùng log để thu hẹp, căn nguyên để hiệu chỉnh biên.

### 7.5. Log-normalized size
Có thể dùng:
\[
w(P)=\frac{\ln P}{\ln N}
\]
và `logsumexp` để bucket/ưu tiên candidate. Đây là heuristic; không suy luận \(w(P)+w(Q)=1\) từ \(P+Q=N\).

### 7.6. Pipeline chuẩn
`bit_length → logarithmic estimate → certified log interval (nếu có) → integer nth root / pow_limited → exact Big Integer → proof ledger`.

Nếu log interval không đủ chắc chắn, fallback exact integer; không loại ứng viên bằng epsilon tùy ý.

## 8. Ý tưởng người dùng: dò tìm thông minh cơ số lớn và số mũ lớn

Người dùng đề xuất:
- Tìm cơ số lớn nhất và số mũ lớn nhất theo điều kiện để lũy thừa gần số nguyên của khối.
- Sau đó tiếp tục tìm và cộng các lũy thừa để đạt tổng N.

Ý tưởng được phát triển thành tìm:
\[
P_{\max}(R)=\max\{x^y\le R:2\le x,y\le U\}
\]
với R là phần dư hiện tại.

Greedy lặp:
\[
R_{j+1}=R_j-P_{\max}(R_j).
\]

Đây là cách tạo nghiệm/cận trên nhanh, nhưng **không bảo đảm k tối thiểu**. Không được xem việc chọn lũy thừa lớn nhất là định lý tối ưu.

Người dùng sau đó đồng ý kết hợp ý tưởng này với thuật toán tham lam thành chiến lược tìm kiếm nhiều ứng viên.

## 9. LAG — Logarithmic Adaptive Greedy

Tên làm việc: **LAG (Logarithmic Adaptive Greedy)**.

Thiết kế đề xuất:
1. Logarithmic Search: ước lượng các cặp cơ số/số mũ và lũy thừa gần phần dư.
2. Multi-candidate Greedy: giữ nhiều ứng viên, ưu tiên lũy thừa lớn nhưng không chỉ giữ một lựa chọn.
3. Backtracking: thử nhiều cách chọn số hạng và phân tích phần dư.
4. Branch and Bound: loại nhánh chỉ khi có cận đã chứng minh.
5. Exact Verification: xác nhận mọi lũy thừa và tổng bằng Big Integer.
6. Proof Ledger: ghi miền đã duyệt, nhánh đã loại, cận và căn cứ.

Có thể giữ các ứng viên theo lớp số mũ/cơ số (nhỏ, vừa, lớn) để tránh một lớp thống trị thứ tự tìm kiếm. Heuristic chỉ xếp hạng; không được loại ứng viên trừ khi có chứng minh.

### 9.1. Backtracking và tránh hoán vị trùng
Sắp xếp các giá trị số hạng theo thứ tự không tăng trong mỗi nhánh để không duyệt nhiều hoán vị của cùng một tổng. Khử trùng lặp theo giá trị lũy thừa nhưng giữ witness `(x,y)`.

### 9.2. Cận trên và cận dưới
- Greedy/Multi-Greedy tạo nghiệm hợp lệ để có `BEST_K` (cận trên).
- Cần xây dựng cận dưới được chứng minh để loại nhánh.
- Chỉ khi cận dưới đạt `BEST_K` và toàn bộ frontier đã được xử lý mới có thể công bố `OPTIMAL_PROVEN`.
- Cận thô như \(\lceil N/P_{\max}\rceil\) có thể yếu và không được thổi phồng hiệu quả.

## 10. Phản ví dụ cho Greedy đơn thuần

Trong một mô hình thử nghiệm thu nhỏ giới hạn cơ số/số mũ U=3, xét N=16:
- Greedy lấy lũy thừa lớn nhất trước có thể chọn \(9=3^2\), sau đó phần dư 7 được biểu diễn thành \(4+3\), tổng cộng 3 số hạng.
- Nghiệm tốt hơn:
\[
16=8+8=2^3+2^3,
\]
chỉ 2 số hạng.
- Trong mô hình đó không có một số hạng bằng 16, do vậy \(k_{\min}=2\).

Đây là phản ví dụ có ích chứng minh Greedy đơn thuần không đủ. Phản ví dụ phụ thuộc mô hình giới hạn U=3; không được nhầm với miền đầy đủ U=2^32−1, nơi N=16 có biểu diễn một số hạng tuyến tính `(16,1)`.

**Cảnh báo quan trọng:** bảng thống kê trước đó trong hội thoại từng ghi các số liệu thử nghiệm (số giá trị N, số trường hợp greedy sai, số lần căn nguyên/log kiểm tra) nhưng một số kết quả không có script/output được lưu để tái lập. Không coi các thống kê đó là bằng chứng cho đến khi chạy lại từ mã nguồn có thể tái lập.

## 11. Giới hạn số mũ và trao đổi về khối bit

Người dùng tính rằng với cơ số lớn nhất \(U=2^{32}-1\), số mũ tối đa gần 1.741.646 cho số nguyên khối toàn bit 1. Đã hiệu chỉnh:

Với khối \(2^{24}\) bit toàn bit 1:
\[
N_{\max}=2^{16,777,216}-1.
\]
Ta có:
\[
(2^{32}-1)^{524,288}<2^{16,777,216},
\]
nên số mũ 524.288 còn hợp lệ. Số mũ 524.289 vượt quá \(N_{\max}\). Do đó:
\[
\boxed{y_{\max}=524,288}
\]
ứng với cơ số lớn nhất \(2^{32}-1\) trên khối \(2^{24}\) bit toàn bit 1.

Số mũ tối đa nói chung đạt tại cơ số 2 và là 16.777.215.

Trong hội thoại có một lần người dùng viết “khối \(2^{64}\) bit”; đã nhắc lại rằng đặc tả PowerFile hiện tại là \(2^{24}\) bit. Không tự ý đổi kích thước khối thành \(2^{64}\).

## 12. BEST_K — phương án tối ưu tốt nhất khi chưa chứng minh được tối thiểu

Người dùng xác nhận: nếu chưa chứng minh được \(k\) nhỏ nhất thì vẫn phải tìm phương pháp có k tốt nhất có thể.

Do đó phần mềm phải duy trì song song:
- `OPTIMAL`: tìm và chứng minh \(k_{\min}\).
- `BEST_FOUND` / `BEST_K`: giữ nghiệm hợp lệ có số hạng ít nhất đã tìm thấy trong ngân sách hiện tại.

Chiến lược cải thiện:
- Greedy lớn nhất: nghiệm khởi tạo.
- Multi-Greedy: nhiều ứng viên.
- Backtracking.
- Branch and Bound.
- Logarithmic Search.
- Local Improvement: thử thay một nhóm số hạng bằng nhóm ít số hạng hơn, ví dụ thay \(A+B+C\) bằng \(P+Q\) nếu tổng vẫn bằng nhau.
- Meet-in-the-Middle khi khả thi.

Ưu tiên tối ưu theo thứ tự:
1. Tổng chính xác tuyệt đối.
2. Giảm số số hạng k.
3. Giảm thời gian.
4. Giảm bộ nhớ.

## 13. Định dạng file và I/O — yêu cầu đã biết, vấn đề còn mở

- Đọc chính xác bit-length của file.
- Chia dữ liệu thành khối đúng \(2^{24}\) bit.
- Mỗi khối chuyển thành Big Integer chính xác N.
- Khối cuối thiếu bit: thêm bit 0 ở cuối để đủ \(2^{24}\) bit.
- Lưu số bit padding trong dãy phụ 16 bit theo yêu cầu ban đầu. Đây là mâu thuẫn chưa giải quyết: 16 bit chỉ biểu diễn 0..65.535, trong khi padding có thể tới 16.777.215. Không tự ý đổi sang 24 bit; cần thiết kế cách lưu/định nghĩa rõ.
- Thứ tự bit MSB-first/LSB-first chưa chốt.
- Đầu ra mỗi term là 64 bit (32-bit base + 32-bit exponent).
- Separator giữa các khối là 64 bit all-zero.
- Bản ghi hợp lệ không được bằng all-zero vì `(0,0)` bị cấm.
- Endianness chưa chốt.
- Cần header/metadata: tổng số bit gốc, số khối, padding, quy ước bit order, endian, N=0, phân biệt separator và EOF.
- Decoder phải tính chính xác từng \(x_i^{y_i}\), cộng theo khối, tái tạo đúng \(2^{24}\) bit, bỏ padding theo metadata, ghép file và kiểm tra round-trip bit-for-bit.

Các mục trên phải được giải quyết trong SPEC trước khi tuyên bố định dạng file ổn định.

## 14. Tài liệu và hiện vật phần mềm đã biết

### 14.1. `SPEC.md`
- Đã có bản SPEC cho PowerFile MVP.
- Library từng có `/SPEC.md`; bản cập nhật v2 được ghi nhận tại Library với đường dẫn `/SPEC.md`, file ref `libfile_d65e2dc0b6608191bee560b832a9e100`.
- Trong lượt làm nhật ký hiện tại, đã materialize một bản SPEC text từ Library: `SPEC.txt`, version 4, 19.849 bytes.
- Nội dung SPEC hiện có cần được đối chiếu với nhật ký này trước khi sửa.

### 14.2. `PowerFile_MVP.zip`
- Bản MVP cũ từng có trong Library.
- File ref cũ: `file_0000000089fc82118c1e5ee552106ce8`.

### 14.3. `PowerFile_MVP_v2.zip`
- Bản v2 từng được cập nhật vào Library, ref `libfile_60b1bcd448c48191b851cb7a1c13e2c0`.
- Trong lượt hiện tại đã materialize bản zip từ Library thành `/mnt/data/powerfile_existing/PowerFile_MVP_v2.zip`, 12.434 bytes.
- Bản v2 có lõi I/O/MVP nhưng với N lớn hơn U vẫn dùng binary fallback; chưa giải bài toán k-min tổng quát.
- Các kiểm thử được báo cáo ở giai đoạn trước gồm empty, one-term, zero block, sparse multi-block và round-trip. Cần tái chạy để xác nhận trên source hiện tại.

### 14.4. Tài liệu toán học
- `/mnt/data/MINIMUM_K_SOLVER.md` từng được tạo và mở rộng, khoảng 27.472 bytes.
- Bản Library được nhắc tới là `/MINIMUM_K_SOLVER_LOGARITHMS.md`; tuy nhiên việc upload Library khi đó chưa được xác minh rõ. Không khẳng định nếu chưa kiểm tra.
- Trong lượt hiện tại đã materialize từ Library bản `MINIMUM_K_SOLVER_LOGARITHMS.txt`, 27.471 bytes.

### 14.5. Gói LAG Research v1
- Đã tạo trong phiên làm việc ngày 15-12-2026: `PowerFile_LAG_Research_v1.zip`.
- Tool đã xác nhận file được tạo tại `/mnt/data/PowerFile_LAG_Research_v1.zip`, file ID `file_0000000007688211a2e4ceed59473df3`.
- Assistant báo gói gồm mã MVP v2, LAG research harness, so sánh DP tham chiếu, README, kiểm tra round-trip. Cần kiểm tra nội dung ZIP/source trước khi coi mọi thành phần đã xác minh.
- Lượt trước báo kích thước 97 KB; cần kiểm tra lại kích thước thực tế nếu cần.

## 15. Thử nghiệm và độ tin cậy

- Đã nêu ý tưởng đối chiếu LAG với quy hoạch động vét cạn trên miền nhỏ.
- Phản ví dụ U=3, N=16 cho thấy greedy lớn nhất không tối ưu trong mô hình giới hạn.
- Một số bảng số liệu thử nghiệm đã xuất hiện trong hội thoại, nhưng chưa có đủ script/log tái lập được. Nhật ký đánh dấu các số liệu đó là **chưa xác minh độc lập**.
- Trước khi kết luận, cần tạo test deterministic, lưu seed, input, expected output, phiên bản source, lệnh chạy, exit code và log.
- So sánh ít nhất hai triển khai độc lập: brute-force/DP tham chiếu và thuật toán LAG.
- Test đối kháng:
  - \(x^y-1,x^y,x^y+1\).
  - Số gần lũy thừa 2.
  - Cơ số/số mũ sát giới hạn U.
  - Khoảng chỉ chứa đúng một lũy thừa hoặc không có lũy thừa.
  - Nhiều biểu diễn khác nhau của cùng giá trị.
  - Greedy phản ví dụ.
  - Residual bằng 0, 1, U, hoặc gần lũy thừa.
  - Khối 0, khối toàn bit 1, khối cuối padding và round-trip.

## 16. GitHub/Codex và rủi ro khôi phục dự án

Trong các cuộc trao đổi trước:
- Người dùng cho biết GitHub đã khóa/hạn chế tài khoản sau khi có nhiều truy vấn/test chạy; người dùng đã gửi reinstatement request và chờ phản hồi.
- Người dùng lo ngại dự án và nhật ký chưa được sao lưu đầy đủ.
- Đã thảo luận việc kiểm tra các nhánh, chạy lại từ đầu nhánh 65 đối với nhánh chưa hoàn thiện, không dựa vào phiên cũ; cập nhật nhật ký trước khi tiếp tục.
- Người dùng hỏi GitHub/GitLab và khả năng kết nối công cụ viết mã.
- Các trạng thái GitHub hiện tại không được giả định. Cần kiểm tra thực tế khi người dùng yêu cầu tiếp tục thao tác repository.
- Nhật ký dự án là tài sản quan trọng, phải được cập nhật sau các quyết định lớn và giữ các bản xuất có thể tải về.

## 17. Những sai lầm kỹ thuật cần tránh

1. Không suy luận \(N>kU\) loại được số hạng tuyến tính; một số hạng tuyến tính có thể đi cùng lũy thừa lớn.
2. Không vật hóa toàn bộ \(\mathcal P_N\) trong RAM cho N lớn.
3. Không chỉ giải L-P rồi tuyên bố đã giải k=2; phải bao phủ P-P.
4. Không dùng floating-point, log epsilon hoặc căn gần đúng để loại ứng viên.
5. Không dùng greedy lớn nhất làm kết luận tối ưu.
6. Không tuyên bố `NO_SOLUTION` khi timeout hoặc dừng vì giới hạn tài nguyên.
7. Modular filter phải bao phủ đầy đủ residue có thể, nếu không có thể loại nhầm.
8. Không tuyên bố `OPTIMAL_PROVEN` nếu chưa chứng minh mọi k nhỏ hơn vô nghiệm.
9. Không nhầm khối \(2^{24}\) bit với \(2^{64}\) bit.
10. Không nhầm mô hình thử nghiệm U nhỏ với miền thực tế U=2^32−1.

## 18. Kế hoạch phát triển tiếp theo

### Giai đoạn A — ổn định nền tảng
- Kiểm tra source trong `PowerFile_MVP_v2.zip` và `PowerFile_LAG_Research_v1.zip`.
- Tái chạy test hiện có.
- Chuẩn hóa SPEC: bit order, endian, padding metadata, header, separator, EOF.
- Giữ Big Integer exact ở mọi phép xác nhận.

### Giai đoạn B — Candidate Engine
- Sinh lũy thừa theo cơ số hoặc số mũ với log-assisted bounds.
- Khử trùng lặp theo giá trị.
- Lưu witness `(x,y)`.
- Hỗ trợ streaming/batch và external sorting; không yêu cầu lưu toàn bộ tập trong RAM.
- Implement `pow_limited`, integer nth root, exact boundary correction.
- Test mọi biên và các giá trị sát lũy thừa.

### Giai đoạn C — LAG
- Greedy lớn nhất tạo nghiệm khởi tạo.
- Multi-Greedy giữ nhiều ứng viên theo lớp.
- Backtracking với thứ tự không tăng để tránh hoán vị.
- Local Improvement và Meet-in-the-Middle khi có lợi.
- Branch and Bound chỉ dùng cận đã chứng minh.
- Duy trì BEST_K và proof ledger.

### Giai đoạn D — Chứng minh
- Hoàn thiện k=1.
- Hoàn thiện L-L, L-P, P-P cho k=2.
- Đối chiếu brute force trên miền nhỏ.
- Mở rộng k=3 trở lên theo kiểm tra tăng dần.
- Chỉ công bố tối ưu khi có chứng minh đầy đủ.

### Giai đoạn E — tích hợp file
- Tích hợp solver vào pipeline block I/O.
- Ghi metadata và term records.
- Decoder độc lập.
- Round-trip bit-for-bit.
- Đo hiệu năng CPU/RAM/SSD và ghi rõ timeout/incomplete.

## 19. Tiêu chuẩn báo cáo tiến độ

Mỗi báo cáo cần có:
- Commit/source version hoặc hash.
- Lệnh build/test và môi trường.
- Test cases, số lượng, seed nếu ngẫu nhiên.
- Kết quả thực tế và log.
- Phân biệt `OPTIMAL_PROVEN`, `BEST_FOUND`, `INCOMPLETE`.
- Thời gian, RAM, dung lượng lưu trữ.
- Các lỗi/giới hạn còn tồn tại.
- Không tuyên bố hoàn thành nếu chỉ có thiết kế hoặc test miền nhỏ.

## 20. Quyết định đã thống nhất với người dùng

1. Giữ nguyên mục tiêu chính \(k_{\min}(N)\) trên từng khối \(2^{24}\) bit.
2. Cơ số và số mũ đều là unsigned 32-bit inclusive.
3. Cho phép lặp số hạng.
4. Dùng `(1,1)` để mã hóa giá trị 1; separator là 64-bit zero; cấm `0^0`.
5. Ứng dụng logarit rộng rãi để định hướng tìm kiếm, nhưng exact integer là thẩm quyền xác nhận.
6. Kết hợp ý tưởng tìm lũy thừa lớn gần phần dư với Greedy.
7. Greedy phải mở rộng thành Multi-Greedy/Backtracking/Branch and Bound vì greedy đơn thuần không bảo đảm tối ưu.
8. Nếu chưa chứng minh được k nhỏ nhất, phần mềm vẫn phải tìm và cải thiện `BEST_FOUND`.
9. Người dùng yêu cầu xây dựng phần mềm thực tế, không chỉ tiếp tục mô tả thuật toán.
10. Nhật ký PowerFile phải lưu toàn bộ quyết định, kết quả, vấn đề và hướng tiếp theo.

---

## PHỤ LỤC A — Bản SPEC hiện có (để đối chiếu)


> Nội dung dưới đây là bản snapshot của SPEC được đọc từ Library trong phiên tạo nhật ký; nếu có mâu thuẫn, cần đối chiếu với các quyết định mới hơn ở phần trên.

# SPEC.md --- Đặc tả phần mềm xử lý và chuyển đổi định dạng tập tin

> **Trạng thái:** Bản đặc tả đang xây dựng --- chưa hoàn tất, chưa phải
> thiết kế triển khai cuối cùng.\
> **Phạm vi:** Đây là một dự án phần mềm độc lập, hoàn toàn tách biệt
> với Nexus Monitor.\
> **Nguyên tắc làm việc:** Chỉ ghi nhận yêu cầu đã được người dùng nêu
> hoặc xác nhận. Các điểm chưa xác nhận được đánh dấu rõ, không tự ý
> chốt.

------------------------------------------------------------------------

## 1. Mục tiêu dự án

Xây dựng phần mềm xử lý tập tin theo từng khối bit, chuyển mỗi khối
thành số nguyên chính xác, phân rã số nguyên đó thành tổng các lũy thừa,
rồi lưu các cặp cơ số--số mũ trong một định dạng nhị phân mới.

Định dạng mới phải hỗ trợ giải mã ngược để khôi phục chính xác tập tin
nguồn, từng bit một.

Phần mềm phải ưu tiên tốc độ xử lý cao nhất có thể trên phần cứng thực
tế, đồng thời giữ nguyên tính chính xác toán học và khả năng khôi phục
dữ liệu.

## 2. Phạm vi xử lý tập tin nguồn

### 2.1. Đọc dữ liệu

-   Đọc chính xác số bit của tập tin nguồn.
-   Không được giả định rằng kích thước tập tin luôn là bội số của một
    byte hoặc một khối xử lý.
-   Phải bảo toàn thứ tự bit của dữ liệu nguồn.
-   Không được làm mất hoặc tự ý thêm dữ liệu ngoài quy tắc padding được
    mô tả dưới đây.

### 2.2. Chia khối

-   Chia dữ liệu thành các khối có kích thước cố định `2^24` bit.
-   Kích thước mỗi khối đầy đủ là `16,777,216` bit, tương đương
    `2,097,152` byte (2 MiB).
-   Mỗi khối được xử lý độc lập về mặt tính toán.
-   Khối cuối có thể không đủ `2^24` bit.

### 2.3. Khối cuối và padding

Nếu khối cuối thiếu bit để đủ `2^24` bit:

-   Thêm các bit `0` vào phía sau dữ liệu cuối cùng của khối.
-   Ghi nhận số bit `0` đã thêm trong một dãy phụ có độ dài **16 bit**,
    theo yêu cầu hiện tại.
-   Khi giải mã, dùng thông tin padding và số bit gốc để loại bỏ đúng
    phần bit được thêm, không làm thay đổi dữ liệu nguồn.

**Điểm chưa giải quyết:** Trường 16 bit chỉ biểu diễn được các giá trị
từ 0 đến 65,535, trong khi số bit padding của một khối `2^24` bit về lý
thuyết có thể lớn hơn. Không tự ý đổi trường này thành 24 bit. Cần người
dùng quyết định cách xử lý giới hạn biểu diễn và vị trí/định dạng lưu
dãy phụ 16 bit.

## 3. Chuyển đổi khối thành số nguyên

-   Mỗi khối `2^24` bit được chuyển thành một số nguyên thập phân chính
    xác.
-   Phải sử dụng kiểu số nguyên độ chính xác tùy ý (Big Integer hoặc
    tương đương).
-   Không dùng số thực dấu phẩy động để biểu diễn hoặc quyết định giá
    trị số nguyên.
-   Phải bảo đảm không mất bit, không tràn số và không làm tròn.

**Điểm chưa xác nhận:** Quy ước thứ tự bit khi chuyển chuỗi bit thành số
nguyên (ví dụ MSB-first hay quy ước khác) chưa được người dùng chốt.
Không được coi đề xuất trước đó là quyết định cuối cùng.

## 4. Thuật toán phân rã số nguyên thành tổng lũy thừa

Với mỗi khối, gọi số nguyên chính xác thu được là `N`.

### 4.1. Mục tiêu tối ưu số lượng số hạng

Với số nguyên không âm `N` của một khối, tìm các cặp `(x_i, y_i)` sao cho:

\[
N = \sum_{i=1}^{k} x_i^{y_i}
\]

Mục tiêu ưu tiên số một là:

\[
\boxed{k_{\min}=\min\left\{k : N=\sum_{i=1}^{k}x_i^{y_i}\right\}}
\]

Nói cách khác, phải tìm dãy có **ít số hạng nhất**, không phải chỉ chọn lũy thừa lớn nhất tại mỗi bước. Giảm `k` trực tiếp làm giảm số bản ghi 64 bit và dung lượng dữ liệu mã hóa.

Các nguyên tắc bắt buộc:

- Mọi số hạng phải có giá trị dương; số hạng 0 không được đưa vào tổng tối thiểu.
- Tổng phải bằng chính xác `N`, không làm tròn và không dùng số thực dấu phẩy động để quyết định.
- Không giới hạn cơ số ở 2.
- Không được xem greedy/lấy lũy thừa lớn nhất rồi trừ phần dư là thuật toán tối ưu toàn cục.
- Chỉ được công bố `k_min` khi thuật toán đã chứng minh không tồn tại biểu diễn với ít số hạng hơn.
- Nếu hết thời gian hoặc hết ngân sách tìm kiếm mà chưa chứng minh được, phải báo rõ `best-found`/chưa chứng minh tối ưu; không được gắn nhãn `optimal`.

### 4.2. Miền cơ số, số mũ và quy tắc biên

- `x` và `y` là số nguyên không dấu 32 bit, miền inclusive `0..2^32-1`.
- Với `x > 0`, `x^0 = 1`.
- Với `y > 0`, `0^y = 0`; số hạng có giá trị 0 bị loại khỏi tổng.
- Không sử dụng `0^0`; bản ghi `(0,0)` không hợp lệ.
- Số hạng có giá trị 1 dùng cặp chuẩn `(1,1)`. Không dùng `(x,0)` làm cách mã hóa chuẩn cho số hạng 1.
- Cặp `(1,1)` mã hóa thành `0x0000000100000001`, không trùng dấu phân cách 64 bit toàn 0.
- Nếu `N=0`, tổng tối thiểu có `k=0` số hạng; khối được biểu diễn bằng đoạn không có bản ghi số hạng. Quy tắc này cần được phối hợp với định dạng khối/metadata trước khi khóa định dạng.

### 4.3. Các hệ quả toán học và thứ tự tìm kiếm

- Nếu `1 <= N <= 2^32-1`, luôn tồn tại biểu diễn một số hạng `N = N^1`, do đó `k_min=1` đã được chứng minh.
- Với `N > 2^32-1`, lời giải một số hạng chỉ tồn tại nếu `N` là một lũy thừa hợp lệ `x^y` trong miền đã quy định. Phải kiểm tra bằng số học nguyên chính xác.
- Nếu không có lời giải một số hạng, bài toán tiếp theo là tìm lời giải hai số hạng; sau đó tăng `k` theo phương pháp tìm kiếm có chứng minh hoặc dùng thuật toán tối ưu tổ hợp có cận hợp lệ.
- Tập ứng viên có thể rất lớn. Cần nghiên cứu sinh ứng viên, căn nguyên, cận toán học, Branch and Bound, tìm kiếm có giới hạn và song song hóa. Mọi cắt tỉa phải có chứng minh rằng không loại mất lời giải tối ưu.
- Có thể cung cấp hai chế độ riêng: (a) `optimal-proven`, chỉ trả kết quả tối ưu khi có chứng minh; (b) `best-found`, trả lời giải chính xác tốt nhất tìm được trong ngân sách thời gian nhưng đánh dấu chưa chứng minh tối ưu.
- Không được âm thầm chuyển từ chế độ tối ưu sang heuristic.

### 4.4. Trạng thái triển khai hiện tại

Bản nâng cấp MVP hiện tại mới thực hiện được:

- Trường hợp `1 <= N <= 2^32-1`: ghi đúng một số hạng `(N,1)`, là tối ưu đã chứng minh.
- Trường hợp `N=0`: ghi không có số hạng.
- Trường hợp `N > 2^32-1`: dùng khai triển nhị phân chính xác làm phương án dự phòng; phương án này bảo đảm tổng đúng nhưng **không bảo đảm số lượng số hạng nhỏ nhất**.
- Bộ giải mã đã được mở rộng để tính lũy thừa tổng quát trong miền trường 32 bit, thay vì chỉ chấp nhận các bản ghi dạng `2^k` và `1^1`.

Vì vậy, bộ tìm kiếm `k_min` tổng quát vẫn là phần việc cốt lõi chưa hoàn thành. Không được coi MVP hiện tại là bộ nén tối ưu hoặc định dạng sản phẩm cuối cùng.

## 5. Định dạng lưu trữ nhị phân mới

### 5.1. Bản ghi số hạng 64 bit

Mỗi số hạng lũy thừa được lưu bằng đúng 64 bit:

  Vị trí trong bản ghi         Độ dài Nội dung
  ---------------------- ------------ --------------------------
  32 bit đầu                   32 bit Cơ số `x`
  32 bit sau                   32 bit Số mũ `y`
  **Tổng**                 **64 bit** **Một cặp cơ số--số mũ**

Các cặp được ghi tuần tự theo thứ tự thuật toán tìm được.

### 5.2. Dấu phân cách giữa các khối

Người dùng đã xác nhận:

-   Giữa hai khối `2^24` bit liên tiếp, ghi một vùng phân cách dài đúng
    64 bit.
-   Toàn bộ 64 bit của vùng phân cách đều bằng `0`
    (`0x0000000000000000`).
-   Mục đích là phân biệt ranh giới giữa các khối.

Vì vậy, một giá trị bản ghi 64 bit bằng 0 được dành riêng làm dấu phân
cách; không được dùng nó làm bản ghi số hạng hợp lệ.

Để điều kiện này đúng, miền cơ số/số mũ hợp lệ phải được xác định sao
cho không có cặp hợp lệ nào mã hóa thành 64 bit toàn 0.

### 5.3. Sơ đồ cấu trúc tổng quát

``` text
[Khối 1: bản ghi 64 bit][bản ghi 64 bit]...
[64 bit toàn 0 — dấu phân cách]
[Khối 2: bản ghi 64 bit][bản ghi 64 bit]...
[64 bit toàn 0 — dấu phân cách]
[Khối 3: bản ghi 64 bit]...
[EOF]
```

Dấu phân cách được yêu cầu **giữa các khối**. Cách biểu diễn khối cuối
tại EOF và cách biểu diễn một khối không có số hạng cần được quy định
đầy đủ trong phần định dạng cuối cùng.

### 5.4. Các chi tiết định dạng còn mở

-   Thứ tự byte (endianness) khi ghi từng bản ghi 64 bit chưa được xác
    nhận.
-   Cách xác định số lượng khối và số bit gốc cần được chốt.
-   Vị trí, cách đóng gói và cách liên kết dãy phụ padding 16 bit chưa
    được chốt.
-   Cần quy định rõ trường hợp khối có giá trị `N = 0`, vì khối này
    không có số hạng lũy thừa dương để ghi.
-   Cần quy định cách phân biệt khối rỗng/khối 0 với trường hợp EOF và
    dấu phân cách.

## 6. Quy trình giải mã và khôi phục tập tin

Mục tiêu bắt buộc là giải mã ngược và khôi phục chính xác dữ liệu nguồn.

Quy trình logic dự kiến:

1.  Đọc định dạng nhị phân mới theo từng bản ghi 64 bit.
2.  Nhận diện dấu phân cách 64 bit toàn 0 để xác định ranh giới khối.
3.  Với mỗi bản ghi số hạng, tách 32 bit cơ số và 32 bit số mũ.
4.  Tính chính xác từng lũy thừa `x^y`.
5.  Cộng tất cả số hạng trong cùng khối để khôi phục số nguyên `N` của
    khối.
6.  Chuyển `N` về đúng `2^24` bit theo quy ước thứ tự bit đã được xác
    nhận.
7.  Với khối cuối, sử dụng thông tin số bit gốc/padding để loại bỏ chính
    xác các bit 0 đã thêm.
8.  Ghép các khối theo đúng thứ tự để tạo lại tập tin nguồn.

Điều kiện kiểm chứng:

-   Tổng các lũy thừa của mỗi khối phải bằng chính xác số nguyên của
    khối.
-   Số bit sau giải mã phải đúng bằng số bit ban đầu.
-   Nội dung tập tin sau giải mã phải trùng khớp từng bit với tập tin
    nguồn.

## 7. Yêu cầu tối ưu toán học và cấp phần cứng

Đây là yêu cầu xuyên suốt toàn bộ phần mềm: áp dụng toán học, thuật toán
số học và các kỹ thuật tối ưu cấp phần cứng để đạt tốc độ xử lý nhanh
nhất có thể trên phần cứng thực tế, nhưng không được đánh đổi tính chính
xác.

### 7.1. Tối ưu thuật toán toán học

-   Nghiên cứu và lựa chọn thuật toán Big Integer phù hợp cho phép nhân,
    chia, so sánh và trừ số nguyên lớn.
-   Dùng thuật toán lũy thừa nhanh như exponentiation by squaring, với
    kiểm tra giới hạn để tránh tính toán thừa hoặc tràn.
-   Tối ưu tìm kiếm cơ số và số mũ trong miền cho phép.
-   Tránh tính lại các lũy thừa đã có; cân nhắc bảng tra cứu hoặc bộ nhớ
    đệm khi hiệu quả thực tế chứng minh được lợi ích.
-   Tận dụng các cận toán học để loại bỏ sớm những ứng viên chắc chắn
    không thể là lũy thừa phù hợp.
-   Nghiên cứu chiến lược phân rã nhằm giảm thời gian tìm kiếm và số
    lượng bản ghi, nhưng phải giữ đúng quy tắc phân rã đã được người
    dùng xác nhận.
-   Không dùng phép tính gần đúng để quyết định một lũy thừa có vượt quá
    phần dư hay không.

### 7.2. Tối ưu CPU

-   Tận dụng đa lõi CPU bằng cách xử lý các khối độc lập song song khi
    phù hợp.
-   Khảo sát SIMD và các tập lệnh tăng tốc phép toán số nguyên nếu chúng
    thực sự có lợi cho cấu trúc phép toán.
-   Tối ưu cache L1/L2/L3, căn chỉnh dữ liệu và tính cục bộ bộ nhớ.
-   Giảm cấp phát bộ nhớ động lặp lại và giảm sao chép dữ liệu không cần
    thiết.
-   Tối ưu phân chia công việc giữa các luồng, tránh tranh chấp tài
    nguyên và chi phí đồng bộ quá lớn.
-   Có thể dùng các đường mã chuyên biệt theo tập lệnh CPU, nhưng phải
    có phương án dự phòng tương thích.

### 7.3. Tối ưu bộ nhớ và I/O

-   Đọc/ghi theo khối và dùng bộ đệm phù hợp.
-   Nghiên cứu memory mapping khi có lợi.
-   Giảm số lần truy cập RAM và số lần sao chép giữa các vùng nhớ.
-   Tổ chức dữ liệu để thuận lợi cho truy cập tuần tự và cache.
-   Tách hợp lý các giai đoạn đọc, tính toán, mã hóa và ghi để có thể
    triển khai pipeline.

### 7.4. Song song và pipeline

-   Các khối có thể được phân công cho nhiều lõi xử lý độc lập.
-   Có cơ chế cân bằng tải vì độ khó phân rã giữa các khối có thể khác
    nhau.
-   Có thể chồng lấp đọc khối tiếp theo, tính toán khối hiện tại và ghi
    kết quả khối trước đó.
-   Phải kiểm soát mức sử dụng RAM và số luồng; không tạo quá nhiều tác
    vụ khiến hiệu năng giảm.

### 7.5. Nguyên tắc an toàn số học

-   Không dùng floating point để quyết định kết quả số nguyên.
-   Không chấp nhận tràn số, mất bit hoặc làm tròn.
-   Mọi tối ưu phải cho kết quả chính xác tương đương thuật toán tham
    chiếu.
-   Các phép tính phải kiểm tra giới hạn trước khi ghi vào trường 32
    bit.
-   Có kiểm thử đối chiếu giữa đường mã tối ưu và đường mã tham chiếu.

### 7.6. Đo lường và benchmark

-   Đo thời gian xử lý từng khối và toàn bộ tập tin.
-   Đo số phép thử cơ số/số mũ và số lượng số hạng tạo ra.
-   Đo tốc độ đọc/ghi, mức dùng CPU, RAM và băng thông bộ nhớ.
-   So sánh các thuật toán, cấu hình luồng và phương án tối ưu trên phần
    cứng thực.
-   Chỉ giữ tối ưu có lợi ích được benchmark xác nhận; tránh tối ưu giả
    định làm tăng độ phức tạp mà không tăng tốc.

## 8. Kiểm thử và xác minh

Các nhóm kiểm thử cần có:

-   Tập tin rỗng.
-   Tập tin có kích thước nhỏ hơn một khối.
-   Tập tin đúng bằng một khối.
-   Tập tin có nhiều khối đầy đủ.
-   Tập tin có khối cuối thiếu bit ở nhiều mức khác nhau.
-   Dữ liệu toàn bit 0, toàn bit 1 và dữ liệu mẫu ngẫu nhiên.
-   Các trường hợp số nguyên khối bằng 0 và các giá trị biên của miền cơ
    số/số mũ.
-   Kiểm tra dấu phân cách không bị nhầm với bản ghi số hạng.
-   Kiểm tra khôi phục round-trip: nguồn → định dạng mới → nguồn phải
    trùng khớp từng bit.
-   Kiểm tra kết quả khi xử lý song song phải giống hệt xử lý tuần tự.

## 9. Các quyết định chưa được chốt

1. Quy ước thứ tự bit khi chuyển khối thành số nguyên (MVP hiện tạm dùng MSB-first).
2. Cách lưu số bit gốc và dãy phụ padding 16 bit; trường 16 bit không đủ biểu diễn mọi mức padding có thể có.
3. Cách biểu diễn khối 0, khối cuối và metadata trong định dạng ổn định (MVP hiện dùng header 32 byte và đoạn khối rỗng cho `N=0`).
4. Thứ tự byte (endianness) của bản ghi 64 bit (MVP hiện tạm dùng big-endian).
5. Hệ điều hành mục tiêu, ngôn ngữ lập trình cuối cùng, kiến trúc phần mềm và giao diện người dùng.
6. Thuật toán tổng quát có thể chứng minh `k_min` với hiệu năng chấp nhận được; đây là hạng mục nghiên cứu/phát triển trọng yếu, chưa được giải quyết bởi MVP.

Các quy tắc miền cơ số/số mũ, cặp chuẩn `(1,1)`, loại `0^0`, mục tiêu tối thiểu hóa `k` và dấu phân cách 64 bit toàn 0 đã được xác nhận; không còn là câu hỏi mở.

## 10. Quy tắc quản lý đặc tả

-   Đây là SPEC.md của dự án xử lý và chuyển đổi định dạng tập tin,
    không phải Nexus Monitor.
-   Tiếp tục bổ sung yêu cầu theo mô tả và xác nhận của người dùng.
-   Không tự ý thay thế yêu cầu 16 bit padding, kích thước bản ghi 64
    bit, cấu trúc cơ số/số mũ hoặc dấu phân cách 64 bit toàn 0.
-   Phân biệt rõ nội dung đã xác nhận với nội dung đang chờ quyết định.
-   Chỉ bắt đầu thiết kế triển khai/lập trình sau khi người dùng xác
    nhận đặc tả đã hoàn chỉnh.


## Bổ sung đã xác nhận — miền cơ số/số mũ và số hạng bằng 1

- Cơ số và số mũ đều là số nguyên không dấu từ `0` đến `2^32 - 1`, bao gồm cả hai đầu mút.
- `x^0 = 1` khi `x > 0`; `0^y = 0` khi `y > 0`; không sử dụng `0^0`.
- Số hạng có giá trị 1 dùng cặp chuẩn `(1,1)`, tạo bản ghi 64 bit khác 0 nên không xung đột dấu phân cách 64 bit toàn 0.
- Số hạng bằng 0 không có ích trong tổng tối thiểu và nên được loại khỏi lời giải.
- Mục tiêu là tối thiểu hóa toàn cục số lượng số hạng; chọn tham lam lũy thừa lớn nhất không bảo đảm tối ưu toàn cục.
- Cần quy định riêng cách biểu diễn khối có giá trị 0.


## Nhật ký cập nhật 2026-12-15

- Thay yêu cầu phân rã tham lam bằng mục tiêu chính thức `min k` trên tổng các lũy thừa.
- Bổ sung điều kiện chứng minh tối ưu và phân biệt `optimal-proven` với `best-found`.
- Ghi nhận hệ quả `N <= 2^32-1` (với `N>0`) luôn có lời giải tối ưu một số hạng `N^1`.
- Ghi nhận giới hạn hiện tại của MVP: các khối lớn hơn miền 32 bit vẫn dùng khai triển nhị phân chính xác, chưa tối thiểu hóa số hạng.
- Mở rộng bộ giải mã để cộng lũy thừa tổng quát, xử lý `x^0` khi `x>0`, từ chối `0^0` và không chấp nhận số hạng bằng 0.

## PHỤ LỤC B — Tài liệu MINIMUM_K_SOLVER_LOGARITHMS hiện có

> Snapshot văn bản được đọc từ Library trong phiên tạo nhật ký. Giữ nguyên để truy vết nội dung kỹ thuật trước đó.

# MINIMUM_K_SOLVER.md
## Thiết kế nghiên cứu bộ giải tối thiểu số hạng cho PowerFile

**Trạng thái:** Bản thiết kế nghiên cứu, chưa phải thuật toán đã chứng minh hiệu năng thực tế trên mọi khối 2^24 bit.  
**Phạm vi:** Chỉ giải bài toán toán học cốt lõi `min k`; không thay thế `SPEC.md` và không tự ý thay đổi định dạng tệp.

---

## 1. Định nghĩa bài toán chính xác

Với mỗi khối đầu vào, chuyển đúng 2^24 bit thành một số nguyên không âm chính xác `N`. Đặt:

- `U = 2^32 - 1`.
- `x,y` là số nguyên trong `[0,U]`.
- `0^0` không được định nghĩa và cặp `(0,0)` bị cấm.
- `x^0 = 1` nếu `x > 0`.
- `0^y = 0` nếu `y > 0`; số hạng 0 bị loại.
- Giá trị 1 dùng cặp mã hóa chuẩn `(1,1)`.
- Số hạng được phép lặp lại; không áp đặt tính phân biệt nếu đặc tả chưa yêu cầu.

Với `N > 0`, tìm:

\[
k_{\min}(N)=\min\left\{k\ge 1:
N=\sum_{i=1}^{k}x_i^{y_i},\
1\le x_i\le U,\ 0\le y_i\le U
\right\}.
\]

Với `N=0`, nghiệm rỗng có `k=0`.

Mọi phép so sánh, cộng, trừ, lũy thừa và xác nhận nghiệm phải dùng số nguyên chính xác. Số thực chỉ được dùng để sắp thứ tự/ước lượng, không được quyết định tính đúng sai.

## 2. Phân loại số hạng và các hệ quả đúng

Mỗi số hạng dương thuộc một trong hai lớp:

1. **Số hạng nhỏ/đơn vị:** `y=0` cho giá trị 1; `x=1` cũng cho giá trị 1 với mọi `y`. Chỉ cần một biểu diễn chuẩn `(1,1)`.
2. **Lũy thừa không tầm thường:** `x>=2` và `y>=2`.

Ngoài ra, `y=1` cho mọi số nguyên `x` từ 1 đến U. Đây là một dải ứng viên liên tục `[1,U]`, không thể bỏ qua.

Một số kết luận hữu ích:

- Nếu `1 <= N <= U`, thì `N=N^1`, do đó `k_min=1`.
- Với `N>U`, nghiệm một số hạng chỉ có thể là một lũy thừa không tầm thường `x^y`, `2<=x<=U`, `2<=y<=U`. Phải kiểm tra bằng số học nguyên chính xác.
- Mọi nghiệm có `r` số hạng tuyến tính (`y=1`) có tổng phần tuyến tính nằm trong `[r,rU]`. Phần còn lại có thể rất lớn vì các lũy thừa `y>=2`. Vì vậy **không được** suy luận rằng `N>kU` loại được các số hạng `y=1`; một số hạng tuyến tính vẫn có thể đi cùng một lũy thừa rất lớn.
- Nếu nghiệm có đúng `r` số hạng bằng 1, phần đóng góp của chúng là `r`; các bản sao giá trị 1 không cần xét trong nghiệm tối thiểu trừ trường hợp phần dư phải được bù bằng đơn vị. Có thể chuẩn hóa nghiệm để không chứa hai số hạng 1.
- Giá trị lũy thừa có thể có nhiều cặp biểu diễn, ví dụ `2^6=4^3=8^2=64^1`. Tập tìm kiếm phải khử trùng lặp theo **giá trị**, nhưng lưu ít nhất một cặp `(x,y)` hợp lệ để mã hóa.

## 3. Cận trên ban đầu

Khai triển nhị phân cho:

\[
N=\sum_{j\in S}2^j.
\]

Mỗi `2^j` là lũy thừa hợp lệ `(x,y)=(2,j)` khi `j>=1`; số hạng `1` dùng cặp chuẩn `(1,1)`. Vì độ dài khối là `2^24` bit nên mọi `j` cần dùng đều nhỏ hơn `2^24`, nằm trong miền uint32.

Do đó:

\[
k_{\min}(N)\le \operatorname{popcount}(N)\le 2^{24}.
\]

Đây chỉ là incumbent/cận trên hợp lệ. Không được gọi đây là nghiệm tối ưu, và không được để fallback này thay thế bộ giải `minimum-k`.

Một bộ giải có thể cải thiện cận trên bằng heuristic (greedy, beam search, local search, meet-in-the-middle có giới hạn), nhưng mọi kết quả heuristic phải gắn nhãn `BEST_FOUND` cho đến khi có chứng minh.

## 4. Bộ kiểm tra nghiệm một số hạng

Kiểm tra theo thứ tự:

1. `N=0`: nghiệm rỗng, `k=0`.
2. `1<=N<=U`: nghiệm `(N,1)`, `k=1`, tối ưu đã chứng minh.
3. `N>U`: kiểm tra `N=x^y` với `2<=x<=U`, `2<=y<=U`.

### 4.1 Thu hẹp số mũ

Nếu `x>=2`, thì `2^y <= N`, vì vậy:

\[
2\le y\le \min(U,\lfloor\log_2 N\rfloor).
\]

`floor(log2(N))` được lấy chính xác từ bit-length của Big Integer, không dùng logarit dấu phẩy động.

Với mỗi `y`, cần kiểm tra xem `N` có phải lũy thừa bậc `y` hay không bằng căn nguyên `r=floor(N^(1/y))`, sau đó xác nhận `r^y == N` bằng phép nhân có giới hạn. Không cần duyệt mọi cơ số.

Có thể giảm các số mũ cần kiểm tra bằng cách chỉ xét `y` không vượt bit-length và loại số mũ không thể do các tính chất số học đã chứng minh; không được loại chỉ vì ước lượng floating-point.

### 4.2 Căn nguyên và lũy thừa có giới hạn

`pow_leq(base, exponent, N)` dùng exponentiation by squaring. Sau mỗi phép nhân, nếu tích vượt `N`, trả về `GREATER` ngay. Trước phép nhân có thể kiểm tra bằng phép chia `a > N / b` để tránh tạo số tạm quá lớn.

`integer_nth_root(N,y)` trả về `r` thỏa:

\[
r^y\le N < (r+1)^y.
\]

Có thể dùng binary search/Newton nguyên; kết quả cuối luôn được kiểm chứng bằng `pow_leq`.

## 5. Nghiệm hai số hạng: phân lớp đầy đủ

Cần giải:

\[
N=a+b,\qquad a,b\in P(N).
\]

Không được chỉ xét trường hợp một số hạng tuyến tính và một lũy thừa; cả hai số hạng đều có thể là lũy thừa không tầm thường.

### 5.1 Các lớp trường hợp

- **L-L:** cả hai số hạng tuyến tính `a,b in [1,U]`. Chỉ có thể nếu `2<=N<=2U`; khi đó có nhiều biểu diễn và có thể chọn cặp chuẩn theo quy tắc xác định.
- **L-P:** một số hạng tuyến tính `t in [1,U]`, số còn lại `N-t` là lũy thừa không tầm thường. Đây là kiểm tra xem đoạn `[N-U,N-1]` có chứa một lũy thừa hợp lệ hay không. Dùng căn nguyên/sinh theo số mũ; không quét tuần tự 2^32 giá trị `t`.
- **P-P:** cả hai số hạng là lũy thừa không tầm thường. Đây là bài toán hai tổng/2-sum trên tập các giá trị lũy thừa, có thể dùng tìm kiếm theo cặp, meet-in-the-middle, bảng băm phân đoạn hoặc lưu trữ ngoài RAM.

### 5.2 Tìm kiếm L-P theo khoảng

Với từng số mũ `y>=2`, tìm cơ số `x` sao cho:

\[
N-U\le x^y\le N-1,\quad 2\le x\le U.
\]

Tính khoảng cơ số chính xác bằng căn nguyên của hai đầu mút. Nếu khoảng rỗng thì bỏ qua; nếu không, kiểm tra các cơ số trong khoảng và xác nhận bằng `pow_leq`.

Điều này có thể rất hiệu quả khi khoảng căn nhỏ, nhưng không bảo đảm số lượng ứng viên nhỏ trong mọi trường hợp. Cần đếm kích thước khoảng trước khi duyệt và có thể chia khoảng thành các đoạn để chạy song song.

### 5.3 Tìm kiếm P-P

Duyệt toàn bộ tập lũy thừa `P` là không khả thi: ngay riêng `y=2` đã có thể có số lượng cơ số cực lớn. Thiết kế phải dùng sinh ứng viên có cấu trúc và các bộ lọc có chứng minh.

Các hướng thử nghiệm:

- Phân hoạch theo số mũ và bit-length của giá trị.
- Chia đôi miền cơ số thành các khoảng và sinh các giá trị trong khoảng theo lô.
- Tìm các cặp `a` và `N-a` qua bảng băm/đĩa phân vùng khi tập con đủ nhỏ.
- Dùng bộ lọc modulo như một bước loại trừ trước khi tính Big Integer đầy đủ.
- Dùng phân tích thừa số chỉ như công cụ phụ trợ; không giả định mọi số hạng có thể được nhận diện rẻ bằng factorization.

Nếu không thể duyệt hết không gian cần thiết, kết quả là `BEST_FOUND` hoặc `IN_PROGRESS`, không phải `NO_SOLUTION`.

## 6. Solver tổng quát cho k

Dùng bài toán đệ quy với trạng thái `(R, slots, lower_bound_key)`:

- `R`: phần dư Big Integer cần biểu diễn.
- `slots`: số số hạng còn lại.
- `lower_bound_key`: khóa ứng viên tối thiểu tiếp theo để tránh duyệt hoán vị trùng lặp.

Chọn thứ tự số hạng không giảm theo giá trị (hoặc theo khóa ứng viên ổn định). Cho phép lặp lại cùng giá trị. Một nhánh chỉ bị loại khi có chứng minh rằng nó không thể hoàn tất.

Pseudocode khái niệm:

```text
SEARCH(R, slots, min_candidate):
    if R == 0:
        return SUCCESS only if slots == 0
    if slots == 0:
        return FAIL

    if R < slots * min_positive_candidate:
        return FAIL

    if a proven maximum achievable sum with slots terms < R:
        return FAIL

    for each candidate power p >= min_candidate with p <= R:
        if exact admissible bounds show R-p cannot fit slots-1 terms:
            continue
        result = SEARCH(R-p, slots-1, key(p))
        if result succeeds:
            return result

    return FAIL only if candidate enumeration was exhaustive
```

Pseudocode trên chỉ mô tả cấu trúc. Chưa có một bộ sinh ứng viên tổng quát khả thi cho miền 32-bit; vì vậy chưa thể tuyên bố thuật toán này giải được mọi khối.
### 6.1 Chứng minh tối ưu

Có hai chiến lược hợp lệ:

**Chiến lược tăng k:** Có incumbent `K`. Kiểm tra lần lượt `k=1,2,...,K-1`. Nếu mọi mức nhỏ hơn đều được chứng minh vô nghiệm và tìm được nghiệm ở `K`, thì `K=k_min`.

**Chiến lược branch-and-bound:** Duy trì nghiệm tốt nhất `K`; mọi nhánh có cận dưới số hạng `>=K` có thể bị cắt. Khi toàn bộ không gian có khả năng cho nghiệm `<K` đã được loại bằng chứng minh, nghiệm hiện tại tối ưu.

Không được dùng timeout, giới hạn số node, hoặc ngừng sinh ứng viên làm căn cứ kết luận vô nghiệm.

## 7. Các cận và bộ lọc có thể chứng minh

### 7.1 Cận theo số hạng

- Mỗi số hạng dương ít nhất bằng 1.
- Với một tập ứng viên đã được giới hạn rõ ràng, nếu `R` lớn hơn tổng của `slots` giá trị lớn nhất còn có thể dùng, nhánh vô nghiệm.
- Nếu có cận trên toàn cục `M` cho mọi số hạng hợp lệ, thì `R > slots*M` chứng minh vô nghiệm. Tuy nhiên `M` phải được tính chính xác theo `N` và miền `x,y`, không dùng số thực.
- Cận `popcount(N)` chỉ là cận trên, không phải cận dưới.

### 7.2 Bộ lọc đồng dư

Với modulus `m`, tính tập dư có thể có của các ứng viên `P` modulo `m`. Nếu `N mod m` không thuộc tổng Minkowski `slots` lần của tập dư, thì không tồn tại biểu diễn với số hạng đó; có thể loại nhánh.

Đây là phép lọc một chiều: nếu dư phù hợp thì chưa chứng minh có nghiệm. Muốn bộ lọc hợp lệ, tập dư phải là tập bao **đầy đủ** của các ứng viên còn lại; thiếu dư do tính toán sai sẽ gây loại nhầm nghiệm.

Có thể dùng nhiều modulus nguyên tố nhỏ, bitset và kết hợp kết quả. Tuy nhiên lớp `y=1` tạo ra mọi số dư khi miền cơ số phủ đủ các lớp dư, nên bộ lọc phải được áp dụng theo lớp/miền ứng viên còn lại, không được giả định luôn mạnh.

### 7.3 Đối xứng và khử trùng lặp

- Sắp số hạng theo giá trị không giảm để tránh hoán vị.
- Khử trùng lặp các cặp `(x,y)` cùng tạo một giá trị.
- Với cùng một giá trị, giữ cặp chuẩn có thứ tự từ điển nhỏ nhất hoặc quy tắc cố định khác.
- Không được loại lặp giá trị khỏi nghiệm; chỉ loại hoán vị, không loại tính lặp.

## 8. Tổ chức Candidate Engine

Không xây dựng một mảng chứa toàn bộ `P(N)`.

Mỗi ứng viên cần tối thiểu:

```text
PowerCandidate:
    value: BigUInt
    base: uint32
    exponent: uint32
    bit_length: integer
    canonical_key: stable key
```

Các chế độ sinh:

1. `linear_range`: sinh `x^1=x`, `1<=x<=U`, thường xử lý bằng khoảng thay vì vật hóa toàn bộ.
2. `unit`: chỉ một ứng viên giá trị 1, mã hóa `(1,1)`.
3. `nontrivial_power`: `x>=2`, `y>=2`, với giới hạn `x^y<=N`.
4. `interval_power`: chỉ sinh lũy thừa nằm trong một khoảng `[L,H]`, dùng căn nguyên để thu hẹp cơ số.
5. `modular_view`: sinh tập dư bao đầy đủ cho một miền ứng viên, dùng trong pruning.

Candidate Engine cần hỗ trợ iterator theo lô, phân trang miền cơ số, hủy tác vụ, checkpoint và thống kê số ứng viên đã xét. Không giữ mọi Big Integer trong RAM.

## 9. Tối ưu phần mềm và phần cứng

### 9.1 Big Integer

- Dùng limb 64-bit hoặc 32-bit; chọn theo benchmark và khả năng nhân có kiểm soát tràn.
- Tách phép toán `compare`, `add`, `sub`, `mul_limited`, `pow_limited`, `nth_root`.
- `mul_limited(a,b,N)` phải phát hiện `a*b>N` mà không cần tạo kết quả quá lớn.
- Tối ưu các trường hợp toán hạng nhỏ, lũy thừa 2, và số có nhiều limb 0.
- Chỉ triển khai Karatsuba/Toom-Cook/FFT khi benchmark cho thấy kích thước thực tế có lợi; mọi đường mã phải cho kết quả giống phép toán chuẩn.
- Không dùng floating-point để thay thế phép nhân/căn chính xác.

### 9.2 CPU và song song

- Chia công việc theo các khoảng số mũ/cơ số hoặc các nhánh độc lập.
- Dùng work-stealing vì số nhánh có chi phí không đồng đều.
- Tránh chia sẻ bộ đếm nóng; dùng bộ đếm cục bộ rồi hợp nhất.
- SIMD hữu ích cho lọc residue, bitset, so sánh theo lô và các phép toán limb phù hợp; không mặc định SIMD tăng tốc toàn bộ Big Integer.
- Kiểm tra CPU feature lúc chạy và luôn có đường fallback.
- Xác định giới hạn luồng theo benchmark; không mặc định càng nhiều luồng càng nhanh.

### 9.3 RAM, cache và SSD

- Sinh theo lô, tái sử dụng buffer và arena allocator.
- Lưu metadata nhỏ, tránh lưu bản sao Big Integer.
- Phân vùng hash theo prefix/bit-length; giới hạn RAM có thể cấu hình.
- SSD chỉ dùng cho spill, checkpoint và bảng phân vùng; ưu tiên ghi tuần tự/lô lớn.
- Checkpoint phải có phiên bản định dạng, checksum, phạm vi tìm kiếm đã hoàn tất và trạng thái chứng minh.
- Khi khôi phục, chỉ đánh dấu các miền đã hoàn tất nếu checkpoint xác thực toàn vẹn.

### 9.4 Đo hiệu năng

Mỗi benchmark phải ghi:
- CPU, tập lệnh, RAM, ổ lưu trữ, hệ điều hành, compiler và flags.
- Số phép nhân Big Integer, số phép căn, số candidate, số nhánh, số nhánh bị cắt theo từng lý do.
- Thời gian CPU/wall-clock, peak RAM, bytes đọc/ghi.
- Kết quả verifier độc lập.
- Trạng thái `OPTIMAL_PROVEN` hay `BEST_FOUND`.

Không so sánh tốc độ nếu các bản chạy không thực hiện cùng một lượng công việc/chứng minh.

## 10. Kiến trúc module

```text
BigUInt
  ├── compare / add / sub
  ├── mul_limited / pow_limited
  └── integer_nth_root

PowerCandidateEngine
  ├── linear_range
  ├── unit
  ├── interval_power
  └── modular_view

MinimumKSolver
  ├── solve_k1
  ├── solve_k2_linear_linear
  ├── solve_k2_linear_power
  ├── solve_k2_power_power
  ├── search_k_general
  └── proof_ledger

IndependentVerifier
  ├── verify_each_term
  ├── verify_exact_sum
  └── verify_claimed_optimality

Checkpoint / Scheduler / Benchmark
```

`IndependentVerifier` phải độc lập với đường tìm kiếm càng nhiều càng tốt. Nó tính lại từng `x^y`, tổng chính xác và kiểm tra metadata. Với `OPTIMAL_PROVEN`, cần thêm chứng cứ rằng tất cả `k<K` đã được loại trừ đầy đủ; log tìm kiếm đơn thuần không tự động là chứng minh.

## 11. Trạng thái kết quả

- `OPTIMAL_PROVEN`: có biểu diễn và chứng minh mọi `k` nhỏ hơn đều vô nghiệm.
- `BEST_FOUND`: có biểu diễn chính xác nhưng chưa chứng minh tối ưu.
- `IN_PROGRESS`: đang tìm.
- `NO_RESULT`: chưa tìm được biểu diễn trong ngân sách đã cấp; không đồng nghĩa vô nghiệm.
- `PROVEN_INFEASIBLE_FOR_K`: chỉ một giá trị `k` cụ thể đã được chứng minh không có nghiệm.
- `VERIFICATION_FAILED`: nghiệm hoặc chứng cứ không qua verifier.

Không dùng `NO_SOLUTION` chung chung nếu chưa chứng minh vô nghiệm.

## 12. Kế hoạch nghiên cứu và tiêu chí chấp nhận

### R0 — Nền tảng số học
- Cài/kiểm tra BigUInt, `pow_limited`, `integer_nth_root`.
- Kiểm thử biên uint32, `N=0`, `N=1`, `N=U`, `N=U+1`, số chính phương, lũy thừa bậc cao, số không phải lũy thừa.
- Đối chiếu với thư viện Big Integer độc lập trên các test nhỏ.

### R1 — k=1
- Hoàn tất kiểm tra chính xác.
- Chấp nhận khi mọi trường hợp test được phân loại đúng và verifier độc lập xác nhận.

### R2 — k=2, L-L và L-P
- L-L giải bằng số học khoảng chính xác.
- L-P tìm lũy thừa trong `[N-U,N-1]` bằng khoảng căn nguyên theo từng số mũ.
- Chứng minh đầy đủ khi mọi số mũ và mọi khoảng cơ số có thể có đã được xét.

### R3 — k=2, P-P
- Nghiên cứu phân hoạch theo bit-length, interval enumeration, meet-in-the-middle và lưu trữ ngoài RAM.
- Không công bố hoàn tất cho tới khi có bộ sinh đầy đủ và chứng minh không bỏ sót.
- Đo rõ quy mô miền và giới hạn thực tế; nếu không thể hoàn tất thì trả `IN_PROGRESS/BEST_FOUND`.

### R4 — k tổng quát
- Solver đệ quy, thứ tự chuẩn, pruning có chứng minh, modular filters.
- Kiểm chứng bằng brute force trên miền cơ số/số mũ nhỏ để so sánh kết quả với solver tối ưu.

### R5 — Tối ưu phần cứng
- Chỉ tối ưu sau khi correctness tests và proof accounting ổn định.
- Benchmark từng kernel, sau đó benchmark end-to-end.
- Giữ đường tham chiếu tuần tự và verifier độc lập.

## 13. Các rủi ro chưa được giải quyết

1. Số lượng lũy thừa không tầm thường `x^y<=N` là cực lớn; ngay lớp bình phương có thể không thể duyệt trực tiếp.
2. Meet-in-the-middle cần bộ nhớ khổng lồ nếu không có cách sinh/lọc cấu trúc.
3. Modular filters có thể yếu hoặc không hiệu quả nếu tập dư nhanh chóng phủ kín.
4. Branch-and-bound phụ thuộc mạnh vào cận; cận yếu có thể khiến tìm kiếm bùng nổ.
5. Không có bảo đảm hiện tại rằng mọi khối 2^24 bit đều giải được tối ưu trong thời gian hữu hạn thực tế.
6. Chưa xác định ngôn ngữ, compiler, hệ điều hành và phần cứng đích; chưa nên khóa lựa chọn implementation.

## 14. Quy tắc không thỏa hiệp

- Không giới hạn cơ số ở 2.
- Không dùng greedy làm chứng minh tối ưu.
- Không dùng floating-point để xác nhận lũy thừa/tổng.
- Không duyệt hoặc lưu toàn bộ tập ứng viên một cách ngây thơ.
- Không cắt nhánh nếu thiếu chứng minh hợp lệ.
- Không gọi `BEST_FOUND` là `OPTIMAL_PROVEN`.
- Không thay đổi quy tắc khối, bản ghi, padding hoặc separator trong SPEC bằng tài liệu nghiên cứu này.


---

## 15. Tăng cường sử dụng logarit trong Candidate Engine và Solver

Logarit được dùng rộng rãi để **ước lượng, sắp thứ tự, chia miền và tạo khoảng ứng viên**. Không được dùng một giá trị log dấu phẩy động đơn lẻ làm căn cứ cuối cùng để loại một nghiệm.

### 15.1 Biểu diễn log của BigUInt

Không chuyển toàn bộ `N` sang floating-point. Với BigUInt có bit-length `b`, tách:

\[
N=m\,2^e,\qquad 1\le m<2,\quad e=b-1.
\]

Lấy một số bit cao của `N` để tạo mantissa `m` và lưu `e` riêng. Khi đó:

\[
\ln N=\ln m+e\ln 2.
\]

Phần `e ln 2` được tính từ số nguyên `e`; mantissa chỉ cần độ chính xác đủ cho bước định hướng. Với các phép cần loại trừ chắc chắn, dùng log khoảng có làm tròn hướng ra ngoài hoặc quay về kiểm tra số nguyên chính xác.

Không tính `N` dưới dạng `double`, vì `N` có tới 2^24 bit.

### 15.2 Ước lượng miền số mũ khi biết cơ số

Từ `x^y <= N`, với `x>=2`:

\[
y\le\frac{\ln N}{\ln x}.
\]

Lấy `floor` từ log chỉ cho một ước lượng. Quy trình an toàn:

1. Ước lượng `y0` bằng log độ chính xác cao.
2. Kiểm tra `x^y0 <= N` bằng `pow_limited`.
3. Điều chỉnh `y0` lên/xuống cho đến khi đạt hai bất đẳng thức nguyên liên tiếp:
   \[
   x^{y_{\max}}\le N < x^{y_{\max}+1}.
   \]
4. Tránh phép cộng `y_max+1` nếu có nguy cơ vượt U.

Đây là cách tính chính xác `floor(log_x N)` bằng log để khởi tạo và Big Integer để chứng nhận.

### 15.3 Ước lượng miền cơ số khi biết số mũ

Với `y>=2`, `x^y<=N`:

\[
x\le \exp\left(\frac{\ln N}{y}\right).
\]

Dùng log để có ước lượng ban đầu `x0`, sau đó hiệu chỉnh bằng `pow_limited` để tìm chính xác cơ số lớn nhất `x_max` thỏa `x_max^y<=N`.

Tương tự, với khoảng mục tiêu `[L,H]`:

\[
L\le x^y\le H,
\]

log cho ước lượng hai đầu cơ số. Sau đó phải hiệu chỉnh để xác nhận chính xác:

\[
x_{\min}^y\ge L,\qquad x_{\max}^y\le H,
\]

và xác nhận hai giá trị kế cận nằm ngoài khoảng. Có thể dùng integer nth-root trực tiếp làm bộ chứng nhận; log giúp chọn điểm bắt đầu và thu hẹp binary search.

### 15.4 Tìm số mũ trong một khoảng giá trị

Khi biết cơ số `x>=2` và cần:

\[
L\le x^y\le H,
\]

ta ước lượng:

\[
\frac{\ln L}{\ln x}\le y\le\frac{\ln H}{\ln x}.
\]

Sau đó hiệu chỉnh hai đầu bằng phép lũy thừa giới hạn. Đây là cách xử lý hữu ích cho các khoảng dư trong L-P và các nhánh tổng quát.

### 15.5 Log-normalized size cho tìm kiếm tổng

Định nghĩa:

\[
w(p)=\frac{\ln p}{\ln N},\qquad 1\le p\le N.
\]

Khi đó `w(p)` nằm trong `[0,1]`. Với nghiệm:

\[
N=p_1+\cdots+p_k,
\]

ta có:

\[
\operatorname{logsumexp}
\big(w(p_1)\ln N,\ldots,w(p_k)\ln N\big)=\ln N.
\]

Các trọng số log giúp:
- Phân nhóm ứng viên theo quy mô tương đối so với `N`.
- Ưu tiên nhánh có số hạng lớn hoặc cân bằng tùy chiến lược.
- Ước lượng số hạng còn lại có thể cần.
- Xây dựng heuristic chọn nhánh và cân bằng tải giữa các luồng.

Nhưng tổng log không thay thế tổng số học: điều kiện cần xác nhận vẫn là `p1+...+pk == N` bằng Big Integer. Không được kết luận vô nghiệm chỉ vì tổng log xấp xỉ không khớp.

### 15.6 Cận log cho nhánh tìm kiếm

Với một nhánh đã chọn `p1,...,pr`, phần dư chính xác là:

\[
R=N-\sum_{i=1}^{r}p_i.
\]

Có `s=k-r` số hạng còn lại. Log của `R` và log của các khoảng ứng viên có thể định hướng tìm kiếm, nhưng pruning chỉ được phép khi có một cận số học đã chứng minh, ví dụ:

- Cận trên chính xác `M` cho mọi số hạng còn lại: nếu `R>sM`, nhánh vô nghiệm.
- Cận dưới chính xác `m` cho mỗi số hạng: nếu `R<sm`, nhánh vô nghiệm.
- Khoảng tổng khả đạt `[s*m, s*M]` được chứng minh bao trùm mọi lựa chọn còn lại; nếu `R` nằm ngoài khoảng thì loại nhánh.

Log có thể giúp tính nhanh ứng viên cho `m`, `M`, nhưng hai cận cuối phải được xác nhận chính xác. Nếu chưa có cận toàn cục hợp lệ cho miền ứng viên thì không được áp dụng phép cắt này.

### 15.7 Log khoảng và bảo đảm không loại nhầm

Đối với mọi giá trị log dùng trong quyết định biên, biểu diễn một khoảng:

\[
\ln z\in[\ell_z,u_z].
\]

Các phép cộng, chia và nhân khoảng phải làm tròn hướng ra ngoài. Khi khoảng đủ hẹp để chứng minh một bất đẳng thức, có thể dùng nó làm bộ lọc. Nếu khoảng chạm biên hoặc không đủ hẹp, chuyển sang Big Integer/căn nguyên.

Quy tắc:
- `log estimate`: chỉ sắp thứ tự/định hướng.
- `certified log interval`: có thể loại trừ khi bất đẳng thức được chứng minh từ khoảng.
- `exact integer verification`: xác nhận cuối cùng.
- Không được dùng epsilon tùy ý để biến ước lượng thành chứng minh.

### 15.8 Logarithmic bucketing và phần cứng

Chia candidate theo `bit_length` hoặc các bucket gần tương đương theo `log2(p)`. Dùng bucket để:
- Tránh so sánh Big Integer có kích thước rất khác nhau không cần thiết.
- Chọn bucket gần `R` cho các phép tìm phần bù.
- Phân công bucket cho worker để giảm tranh chấp.
- Quản lý cache và spill-to-disk theo vùng kích thước.
- Tạo chỉ mục ngoài RAM cho Meet-in-the-Middle.

`bit_length` là khóa bucket chính xác và rẻ; log mantissa tinh hơn được dùng bên trong bucket. Không cần tính log đầy đủ cho mọi candidate nếu bit-length đã đủ để loại.

### 15.9 Bộ kiểm thử log và căn nguyên

Phải có test đối kháng ở sát biên:
- `x^y-1`, `x^y`, `x^y+1`.
- `N` ngay dưới/trên lũy thừa của 2.
- Cơ số sát `U`, số mũ sát giới hạn.
- Giá trị có bit-length rất lớn nhưng mantissa gần ranh giới bucket.
- Khoảng `[L,H]` chỉ chứa đúng một lũy thừa hoặc không chứa lũy thừa nào.
- Các trường hợp log estimate lệch một đơn vị ở `floor`/`ceil`.

Tiêu chí chấp nhận: mọi ứng viên bị loại bởi log interval phải được chứng minh nằm ngoài miền; mọi trường hợp không chắc chắn phải chuyển sang phép toán nguyên chính xác. So sánh kết quả với thuật toán vét cạn trên miền nhỏ.

## 16. Nguyên tắc kết hợp logarit và số học nguyên

Thiết kế ưu tiên pipeline sau:

1. `bit_length` loại nhanh miền không thể.
2. Log mantissa/exponent ước lượng vùng cần xét.
3. Log interval thu hẹp vùng với sai số được kiểm soát.
4. Integer nth-root / `pow_limited` hiệu chỉnh biên.
5. Big Integer xác nhận ứng viên và tổng.
6. Proof ledger ghi lại lý do loại nhánh và phạm vi đã xét.

Mục tiêu là dùng logarit để giảm số phép toán Big Integer đắt đỏ, chứ không thay Big Integer bằng số thực. Đây là nguyên tắc xuyên suốt của toàn bộ `MINIMUM_K_SOLVER`.

## PHỤ LỤC C — Danh sách tệp trong PowerFile_MVP_v2.zip

| Tệp | Bytes |
|---|---:|
| `powerfile_mvp/src/` | 0 |
| `powerfile_mvp/src/main.cpp` | 11030 |
| `powerfile_mvp/CMakeLists.txt` | 476 |
| `powerfile_mvp/README.md` | 3107 |
| `powerfile_mvp/SPEC.md` | 19850 |

---

**Kết thúc nhật ký tổng hợp — 15-12-2026.** Cập nhật tiếp theo phải bổ sung sự kiện mới, không xóa các quyết định cũ; nếu quyết định thay đổi, ghi rõ quyết định mới thay thế quyết định nào và ngày thay đổi.

---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Optimization Time và kiểm soát tìm kiếm)

## 21. Quyết định thiết kế: không đặt ngưỡng k tối đa cố định

Người dùng xác nhận định hướng: miền cơ số và số mũ phải giữ nguyên đầy đủ:

\[
0\le x_i,y_i\le 2^{32}-1.
\]

Mục tiêu vận hành là ưu tiên tìm nhanh một biểu diễn chính xác có số hạng ít, không bắt buộc chứng minh k nhỏ nhất trước khi trả kết quả. Mốc \(k\le25\) chỉ là mục tiêu tìm kiếm ban đầu, không phải giới hạn toán học hay giới hạn cứng. Nếu chưa tìm được nghiệm trong mốc này, thuật toán phải tiếp tục mở rộng theo ngân sách tài nguyên.

## 22. LAG dạng Anytime Adaptive Search

Định hướng vận hành được thống nhất:
- Trả về ngay nghiệm chính xác đầu tiên tìm được; lưu nghiệm tốt nhất theo `BEST_K`.
- Tiếp tục tìm kiếm để giảm k nếu còn ngân sách.
- Khi tìm kiếm trì trệ, thay đổi thứ tự/chiến lược ứng viên, beam width hoặc cách phân bổ tài nguyên thay vì lặp lại cùng một vòng tìm kiếm kém hiệu quả.
- Dùng checkpoint để lưu nghiệm tốt nhất, trạng thái cần thiết để tiếp tục và thông tin tránh lặp lại công việc.
- Có thể dừng một phiên và tiếp tục ở phiên sau; không thiết kế vòng lặp vô hạn không kiểm soát.
- Mọi kết quả phải được xác minh bằng Big Integer chính xác. Heuristic/logarit chỉ xếp hạng và định hướng, không tự ý loại nghiệm hợp lệ.

Không được tuyên bố rằng chạy lâu hơn chắc chắn tìm được k nhỏ hơn; thời gian bổ sung chỉ tăng cơ hội cải thiện.

## 23. Phương án dự phòng nhiều tầng

Kiến trúc dự kiến:
1. `LAG`: logarithmic candidate ranking, multi-candidate greedy, beam/backtracking.
2. `Adaptive Search`: thay đổi chiến lược khi tìm kiếm trì trệ.
3. `Meet-in-the-Middle`: sử dụng khi quy mô ứng viên, RAM và chi phí lưu trữ phù hợp.
4. `Exact Residual Solver`: tiếp tục phân tích phần dư và xác minh chính xác.
5. `Binary Fallback`: biểu diễn N bằng tổng các lũy thừa của 2 để có một nghiệm chính xác hữu hạn.

Với biểu diễn nhị phân, mỗi bit 1 tại vị trí j tương ứng số hạng \(2^j\), mã hóa bằng `(2,j)` khi j≥1; riêng giá trị 1 dùng cặp chuẩn `(1,1)`. Vì vậy số hạng fallback bằng popcount(N), không vượt quá số bit của N (tối đa \(2^{24}\) cho khối 2^24 bit). Đây là bảo đảm về tồn tại biểu diễn toán học, không phải bảo đảm máy luôn hoàn thành nếu thiếu RAM/SSD hoặc gặp lỗi phần cứng.

Tất cả tầng dùng chung kho nghiệm tốt nhất; nghiệm fallback dài không được ghi đè bởi nghiệm tệ hơn. Chỉ thay `BEST_SOLUTION` khi nghiệm mới đã xác minh và có số hạng ít hơn (hoặc theo quy tắc tie-break được định nghĩa rõ).

## 24. Quyết định thiết kế: Optimization Time

Người dùng đề xuất cung cấp tùy chọn thời gian để người sử dụng chọn mức thời gian dài hơn khi muốn tối ưu k. Đề xuất được chấp nhận làm yêu cầu thiết kế chính thức, tên chức năng làm việc: **Optimization Time**.

Các preset minh họa đã thảo luận:
- `FAST`: 5 phút.
- `BALANCED`: 30 phút.
- `DEEP`: 2 giờ.
- `CUSTOM`: người dùng tự chọn thời gian.
- `UNLIMITED`: không đặt thời hạn tự động; vẫn phải có nút dừng, checkpoint và giới hạn an toàn tài nguyên.

Các giá trị trên là preset khởi đầu để thử nghiệm, chưa phải benchmark hay cam kết hiệu năng. Cần cho phép thay đổi sau khi đo trên phần cứng thực tế.

### 24.1. Phạm vi áp dụng và hành vi
- Thời gian Optimization Time là ngân sách dành cho việc tìm và cải thiện biểu diễn của **mỗi khối**; cần thể hiện rõ trong giao diện để người dùng không nhầm với tổng thời gian của cả tập tin.
- Trong thời gian được cấp, solver ưu tiên tìm nghiệm chính xác và giảm `BEST_K`.
- Khi hết thời gian, lưu checkpoint và trả nghiệm tốt nhất hiện có cùng trạng thái (`BEST_FOUND`, `OPTIMAL_PROVEN` hoặc `INCOMPLETE`).
- Cho phép người dùng tăng thời gian và tiếp tục từ checkpoint mà không phải bắt đầu lại từ đầu.
- `UNLIMITED` không có nghĩa là chạy vô hạn trong một tiến trình không kiểm soát: vẫn phải hỗ trợ dừng thủ công, phục hồi sau sự cố, giới hạn RAM/SSD/CPU và ghi nhận lý do dừng.
- Thời gian dài hơn không bảo đảm k nhỏ hơn; chỉ tăng cơ hội tìm được nghiệm tốt hơn.

### 24.2. Cơ chế giám sát và an toàn
Các ngưỡng 15 phút đánh giá, 30 phút xem xét đổi chiến lược, checkpoint mỗi 2–5 phút và phiên 60 phút đã được nêu như cấu hình thử nghiệm ban đầu. Không coi đây là giá trị cố định. Cần đo hiệu quả thực tế, theo dõi tốc độ cải thiện `BEST_K`, số ứng viên/nhánh, CPU, RAM, dung lượng checkpoint và tiến độ tìm kiếm. Không dừng chỉ vì k không cải thiện trong một khoảng ngắn nếu vẫn có tiến triển hữu ích khác.

## 25. Trạng thái quyết định

- Đã thống nhất về mặt yêu cầu: toàn miền unsigned 32-bit cho cơ số và số mũ; k≤25 là mục tiêu ban đầu chứ không phải trần; tiếp tục mở rộng nếu chưa có nghiệm; lưu nghiệm tốt nhất; có phương án fallback; cung cấp tùy chọn Optimization Time.
- Chưa triển khai hoặc benchmark các cơ chế mới chỉ vì đã ghi vào nhật ký. Tất cả nội dung ở các mục 21–24 là quyết định/thiết kế cần được hiện thực hóa và kiểm thử.
- Việc chọn preset và ngân sách mặc định cuối cùng phải dựa trên benchmark có script, dữ liệu, phần cứng, log và kết quả tái lập.

---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Điều chỉnh Optimization Time và tăng tốc phần cứng)

## 25. Quyết định mới: thời gian tối ưu theo từng mức k

Người dùng điều chỉnh đề xuất ngân sách tìm kiếm tại mỗi mức số hạng `k`:

- Giá trị mặc định: **5 giây cho mỗi mức k**.
- Cho phép người dùng tùy chỉnh trong khoảng **1 đến 15 giây** cho mỗi mức k (bao gồm cả hai đầu mút).
- 15 giây là giới hạn trên có thể chọn, không còn là giá trị mặc định.
- Đây là ngân sách cho một lượt tìm kiếm tại mức k, không phải thời gian dành cho từng ứng viên/tổ hợp.
- Hết ngân sách mà chưa tìm được nghiệm không đồng nghĩa với không tồn tại nghiệm; trạng thái phải là `INCOMPLETE` cho lượt/mức tìm kiếm đó.
- Khi hết thời gian, lưu `BEST_FOUND`/`BEST_K` và checkpoint phù hợp, sau đó chuyển sang chiến lược hoặc mức tìm kiếm tiếp theo theo bộ điều phối.
- Mọi nghiệm được phát hiện vẫn phải xác minh chính xác bằng Big Integer trước khi chấp nhận.

Quyết định này **thay thế đề xuất trước đó về 2 phút cho mỗi mức k**. Các mốc preset tổng thời gian `FAST`/`BALANCED`/`DEEP` được ghi ở mục 24 là lịch sử đề xuất cũ; chúng không được hiểu là giá trị mặc định hiện hành của ngân sách từng mức k. Ngân sách tổng thể của một khối/phiên vẫn là cấu hình riêng, độc lập với ngân sách 1–15 giây/mức k.

## 26. Tăng tốc thuật toán và tối ưu phần cứng

Định hướng phát triển song song với việc rút ngắn ngân sách mỗi mức k:

1. Tối ưu LAG: sinh và xếp hạng nhiều ứng viên, giảm thử tuần tự các ứng viên kém triển vọng; dùng beam search/backtracking thích nghi.
2. Tính toán song song: chia các công việc độc lập cho nhiều luồng CPU; tránh tranh chấp dữ liệu và bảo đảm kết quả có thể tái lập khi cần.
3. Tái sử dụng kết quả: cache lũy thừa/ứng viên phù hợp, khử trùng lặp và tránh tính toán lại.
4. Tối ưu Big Integer: dùng phép lũy thừa nhanh, `pow_limited`, kiểm tra giới hạn sớm và giảm phép toán số nguyên lớn không cần thiết.
5. Tối ưu bộ nhớ: giảm cấp phát, sao chép và lưu trữ trùng; thiết kế dữ liệu phù hợp với cache và băng thông RAM.
6. Đánh giá SIMD/GPU cho các bước sinh, lọc hoặc xếp hạng ứng viên có tính song song cao. Không giả định GPU luôn nhanh hơn; chỉ sử dụng khi benchmark chứng minh lợi ích và vẫn giữ xác minh Big Integer chính xác.
7. SSD NVMe phục vụ checkpoint và dữ liệu tạm; không thay thế RAM cho các thao tác cần truy cập ngẫu nhiên thường xuyên.
8. Bổ sung đo đạc hiệu năng: ứng viên/giây, phép tính lũy thừa exact/giây, thời gian đến nghiệm đầu tiên, mức cải thiện `BEST_K`, mức sử dụng CPU/RAM/GPU và thời gian I/O.

Các mục tăng tốc phần cứng/thuật toán là yêu cầu kiến trúc và hướng nghiên cứu; chưa được xem là đã triển khai hoặc đã benchmark. Phải đo nút thắt thực tế trước khi chọn tối ưu cụ thể. Không được đánh đổi tính đúng đắn toán học để lấy tốc độ.


# BỔ SUNG NHẬT KÝ — 15-12-2026 (Quy tắc 5 giây và tìm kiếm sâu không giới hạn cứng)

## 27. Quyết định mới nhất của người dùng: 5 giây là mốc đầu, không phải thời hạn dừng

Người dùng xác nhận hành vi mong muốn:

1. Khi bắt đầu xử lý một khối, solver dùng **5 giây đầu tiên** làm cửa sổ tìm kiếm ban đầu.
2. Nếu trong cửa sổ này tìm được một biểu diễn hợp lệ và đã xác minh chính xác, lưu/chốt nghiệm đó cho khối và không tiếp tục tìm kiếm mặc định.
3. Nếu chưa tìm được nghiệm, **tự động tiếp tục tìm kiếm**; không báo vô nghiệm, không dừng cứng ở giây thứ 5 và không khởi động lại từ đầu.
4. Người dùng có thể chọn thời gian tìm kiếm sâu hơn **15 giây**, ví dụ 30 giây, 60 giây, 5 phút hoặc giá trị tùy ý.
5. Thời gian 5 giây chỉ là mốc đánh giá ban đầu. 15 giây không còn là trần bắt buộc. Cần có lựa chọn không giới hạn thời gian tự động, kèm cơ chế dừng thủ công và giới hạn tài nguyên.
6. Mọi nghiệm chỉ được chấp nhận sau xác minh Big Integer exact. Nếu chưa chứng minh tối ưu, nhãn kết quả phải là `BEST_FOUND`, không phải `OPTIMAL_PROVEN`.

### 27.1. Cấu hình thời gian đề xuất

- `initial_search_window = 5 seconds` (mặc định).
- `max_search_time = 0` nghĩa là không đặt giới hạn thời gian tự động; người dùng có thể dừng thủ công. Giá trị dương là tổng thời gian tối đa cho lượt tìm kiếm của khối/phiên tương ứng.
- Người dùng được nhập bất kỳ thời lượng dương nào, không giới hạn ở 15 giây.
- Mốc ban đầu 5 giây và giới hạn tổng của một lượt tìm kiếm là hai cấu hình riêng. Không được hiểu 5 giây là thời gian tối đa.
- Khi tiếp tục sau mốc 5 giây, solver phải giữ incumbent, cache, tiến độ miền tìm kiếm và checkpoint; không restart.
- Khi tìm thấy nghiệm được chấp nhận, ghi bền vững nghiệm trước khi kết thúc lượt tìm kiếm. Nếu hết giới hạn do người dùng đặt hoặc người dùng dừng, lưu trạng thái và trả `BEST_FOUND`/`INCOMPLETE` đúng thực tế.

### 27.2. Điều chỉnh so với các quyết định thời gian trước

Quyết định này thay thế cách hiểu 1–15 giây là ngân sách bắt buộc cho mỗi mức k ở mục 25. 5 giây nay là cửa sổ đầu tiên để đánh giá/tìm nghiệm. Khi chưa tìm thấy, phải tiếp tục tự động. Tùy chọn thời gian sâu hơn 15 giây là mở rộng do người dùng điều khiển. Các preset FAST/BALANCED/DEEP ở mục 24 vẫn chỉ là đề xuất lịch sử về ngân sách tổng, không được trộn với cửa sổ 5 giây.

## 28. Trạng thái triển khai phần mềm sau quyết định mới

Một bản alpha được tạo từ `PowerFile_MVP_v2(1).zip` với các thay đổi thử nghiệm:

- Bổ sung tham số `--initial-window` (mặc định 5 giây) và `--max-search-seconds` (0 = không giới hạn thời gian tự động; số dương có thể lớn hơn 15).
- Sau mốc cửa sổ ban đầu, thông báo tiếp tục tìm kiếm thay vì xem 5 giây là timeout cứng.
- Có xử lý Ctrl+C theo hướng dừng có kiểm soát và chuyển về biểu diễn nhị phân exact.
- Giữ Big Integer cho các phép tính xác minh ứng viên.
- Biên dịch C++17 thành công và kiểm tra encode/decode round-trip trên tệp thử nghiệm; dữ liệu phục hồi khớp byte với đầu vào.

**Giới hạn bắt buộc phải công khai:** Bộ tìm kiếm mới chưa phải LAG hoàn chỉnh. Việc sinh ứng viên mới chỉ là thử nghiệm cho lũy thừa một số hạng và dạng `a + x^y`; chưa có P-P exhaustive, beam/backtracking tổng quát, bộ giải k≥3, proof ledger hoặc checkpoint phục hồi toàn bộ trạng thái tìm kiếm. Để tránh treo máy khi xử lý khối thực tế, alpha hiện chuyển thẳng sang binary fallback exact với khối có bit-length trên 4096 bit. Do khối PowerFile mục tiêu có `2^24` bit, điều này có nghĩa là alpha **chưa chạy bộ tìm kiếm LAG trên khối mục tiêu 2^24 bit**.

Vì vậy:
- Bản alpha hiện xác nhận được luồng mã hóa/giải mã và fallback exact, không xác nhận đã giải bài toán tối ưu k.
- Các tham số thời gian đã có trong giao diện dòng lệnh nhưng phần tìm kiếm sâu trên khối 2^24 bit chưa được nối hoàn chỉnh.
- Không được quảng bá alpha là đã đáp ứng đầy đủ yêu cầu “tìm tiếp đến khi có nghiệm”. Đây là phần phát triển tiếp theo bắt buộc.
- Trước khi bỏ ngưỡng 4096 bit, phải tối ưu `pow_limited`, candidate generation và thời gian ngắt trong phép toán Big Integer; đồng thời benchmark trên các khối 2^24 bit.
- Binary fallback vẫn là đường bảo toàn dữ liệu; nó không được gọi là nghiệm tối ưu.

## 29. Hướng triển khai kế tiếp

1. Thiết kế solver theo trạng thái có thể tiếp tục: incumbent, exponent cursor, candidate frontier, cache và checkpoint bền vững.
2. Thực hiện tìm kiếm theo tầng: exact k=1; k=2 gồm L-L, L-P và P-P; tiếp theo là LAG cho k≥3.
3. Cửa sổ 5 giây chỉ kích hoạt đánh giá/lưu checkpoint; solver tiếp tục nếu chưa tìm thấy nghiệm mục tiêu.
4. Thời gian tùy chỉnh phải là số giây/phút/giờ tùy ý; mặc định có thể không giới hạn tổng thời gian tự động.
5. Chỉ dùng logarit để định hướng. Mọi phép xác nhận nghiệm/tổng đều bằng Big Integer exact. Mọi cắt tỉa phải có cận được chứng minh.
6. Thêm test riêng cho nghiệm một hạng, L-L, L-P, P-P, nghiệm nhiều hạng, timeout, Ctrl+C, resume checkpoint và round-trip dữ liệu.
7. Không xóa hoặc ghi đè các bản nhật ký cũ; phiên bản này là bản nối tiếp.



---

# QUY TẮC VẬN HÀNH — ĐỌC SPEC.MD ĐẦU TIÊN
**Ngày ghi nhận:** 15-12-2026

1. Việc đầu tiên bắt buộc ở đầu mỗi phiên làm việc PowerFile là mở và đọc bản `powerfile_standalone_work/SPEC.md` mới nhất trên GitHub.
2. Sau khi đọc SPEC.md, mới đọc toàn bộ `NHAT_KY_GPT.md` để nắm lịch sử, quyết định, trạng thái mã nguồn, kiểm thử và công việc còn dang dở.
3. Không bắt đầu phân tích, sửa mã, đề xuất thay đổi hoặc thực hiện thao tác dự án trước khi hoàn tất hai bước đọc trên.
4. SPEC.md là tài liệu mô tả yêu cầu và phạm vi chính thức hiện hành; nhật ký GPT là nguồn lưu lịch sử phát triển và bối cảnh phiên làm việc. Khi phát hiện mâu thuẫn, phải chỉ rõ nội dung, ghi nhận vào nhật ký và hỏi người dùng khi cần; không tự ý sửa hoặc bỏ qua yêu cầu.
5. Mỗi phiên phải tiếp tục ghi nhật ký theo trình tự thời gian, phân biệt rõ: ĐÃ THỰC HIỆN, ĐÃ KIỂM THỬ, CHƯA KIỂM THỬ, ĐỀ XUẤT, BỊ CHẶN. Không ghi một việc là hoàn tất nếu chưa xác minh.
6. Cuối mỗi phiên, cập nhật kết quả, tệp đã thay đổi, lệnh và môi trường kiểm thử, lỗi còn tồn tại và bước tiếp theo cụ thể.

Quy tắc này áp dụng cho mọi phiên ChatGPT tiếp tục dự án PowerFile.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Thiết lập sao lưu GitHub Issues + main)

## 30. Quyết định của người dùng: lưu tiến trình song song ở Issues và file main

Người dùng yêu cầu lưu toàn bộ tiến trình PowerFile ở cả hai nơi:
- GitHub Issue dùng làm nhật ký tiến trình/sao lưu theo từng phiên.
- `powerfile_standalone_work/NHAT_KY_GPT.md` trên nhánh `main` tiếp tục được giữ làm bản nhật ký chính đầy đủ.
- Mọi thay đổi hoặc bổ sung nội dung nhật ký trong Issue phải được phản chiếu vào file trên `main`; không để hai nơi mất đồng bộ.

## 30.1. ĐÃ THỰC HIỆN — tạo Issue và sao lưu lịch sử hiện có

- Repository: `levanbongame01-hub/powerfile_beta`.
- Đã tìm kiếm Issue đang mở có cùng mục đích; không tìm thấy Issue trùng.
- Đã tạo Issue **#1 — POWERFILE — NHẬT KÝ PHÁT TRIỂN GPT**.
- URL: https://github.com/levanbongame01-hub/powerfile_beta/issues/1
- Đã sao chép nguyên văn toàn bộ nội dung file `NHAT_KY_GPT.md` lúc khởi tạo (87.566 ký tự) lên Issue thành 4 comment liên tiếp, theo thứ tự phần 1/4 đến 4/4.
- ID comment: `7730630561`, `7730631481`, `7730632407`, `7730633259`.
- Nội dung Issue nêu rõ vai trò của SPEC, file nhật ký trên main và quy tắc đồng bộ.

## 30.2. Quy trình đồng bộ áp dụng từ nay

1. Đầu mỗi phiên PowerFile: đọc SPEC.md trước, sau đó đọc toàn bộ NHAT_KY_GPT.md trên main.
2. Khi kết thúc một phiên hoặc có thay đổi quan trọng: ghi mục nhật ký mới vào file main, commit lên main, sau đó đăng cùng nội dung lên Issue #1.
3. Nếu trong Issue có chỉnh sửa hoặc bổ sung nội dung nhật ký, khi xử lý cập nhật đó phải phản chiếu vào file main; giữ nguyên lịch sử và ghi rõ nguồn/ngày thay đổi.
4. Nếu phát hiện hai nơi lệch nhau, đối chiếu theo nội dung và commit, không tự ý bỏ mất lịch sử; ghi nhận việc hòa giải trong cả hai nơi.
5. Sau mỗi lần đồng bộ, xác minh lại file main và Issue comment đã được ghi thành công.

**Giới hạn kỹ thuật cần nói rõ:** Hiện tại chưa thiết lập webhook hay tiến trình nền tự động theo dõi mọi chỉnh sửa Issue theo thời gian thực. Vì vậy, đồng bộ được thực hiện như một bước bắt buộc trong mỗi lần làm việc/cập nhật dự án qua ChatGPT; không được tuyên bố rằng thay đổi trực tiếp trên GitHub Issue sẽ tự động đẩy sang main ngay lập tức khi chưa có automation riêng.

## 30.3. Trạng thái

- Issue #1: **ĐÃ TẠO**.
- Bản sao lưu lịch sử khởi tạo trên Issue: **ĐÃ ĐĂNG — 4 PHẦN**.
- File nhật ký main: **GIỮ NGUYÊN VÀ TIẾP TỤC LÀ BẢN CHÍNH**.
- Đồng bộ tự động thời gian thực: **CHƯA THIẾT LẬP**.
- Bước tiếp theo: tiếp tục mọi thay đổi PowerFile theo quy trình đọc SPEC → đọc nhật ký → thực hiện → cập nhật cả main và Issue #1.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Đánh giá khả năng hoàn thiện PowerFile)

## 31. Yêu cầu người dùng

Người dùng hỏi liệu hiện tại có thể tiếp tục hoàn thiện phần mềm PowerFile theo mục tiêu đã nêu từ phiên đầu tiên hay không.

## 31.1. ĐÃ THỰC HIỆN — đọc tài liệu bắt buộc trước khi đánh giá

- Đã đọc `powerfile_standalone_work/SPEC.md` trên nhánh `main` trước tiên; SHA: `8cf7efa13de9876208c15b138f388b3fb29f86aa`.
- Sau đó đã đọc `powerfile_standalone_work/NHAT_KY_GPT.md`; SHA lúc đọc: `fd919e261c4aa8f35c43952313ea76340238bdd9`.
- Không sửa mã nguồn và không chạy build/test trong lượt đánh giá này.

## 31.2. Đánh giá trung thực về khả năng và giới hạn

Có thể tiếp tục phát triển phần mềm từ repository hiện tại, hoàn thiện kiến trúc, mã hóa/giải mã, kiểm thử, giao diện và đóng gói Windows Standalone theo yêu cầu cài đặt xong chạy ngay, không bắt người dùng cài riêng C++, CMake, Boost, Python hoặc thư viện/công cụ phát triển.

Tuy nhiên, không được cam kết trước khi triển khai và kiểm thử rằng mọi khối 2^24 bit sẽ tìm được lời giải `k_min` toàn cục trong thời gian ngắn. Đây là bài toán tối ưu tổ hợp lớn; heuristic chỉ tạo `BEST_FOUND`, còn `OPTIMAL_PROVEN` cần chứng minh không có nghiệm với ít số hạng hơn. Cần đánh giá khả năng tính toán thực tế, có thể cần giới hạn thời gian/tài nguyên và hiển thị trạng thái rõ ràng.

Theo trạng thái đã ghi trong SPEC và nhật ký, alpha trước đây mới có encode/decode round-trip và binary fallback exact; chưa có LAG hoàn chỉnh trên khối 2^24 bit, P-P exhaustive, solver tổng quát k>=3, proof ledger, checkpoint phục hồi đầy đủ, và chưa xác minh bộ cài Windows độc lập. Ngưỡng 4096 bit của alpha đồng nghĩa nó chưa chạy tìm kiếm tối ưu trên khối mục tiêu.

SPEC hiện còn các điểm định dạng chưa chốt: quy ước bit order, metadata/độ dài dữ liệu gốc và padding (trường 16 bit không đủ cho mọi trường hợp), biểu diễn khối 0/khối cuối, endianness, cùng hệ điều hành/ngôn ngữ/kiến trúc và giao diện cuối. Các điểm này cần được xử lý minh bạch, không tự ý thay yêu cầu đã xác nhận.

## 31.3. Trạng thái

- Đánh giá khả năng tiếp tục phát triển: **ĐÃ THỰC HIỆN**.
- Sửa mã nguồn: **CHƯA THỰC HIỆN**.
- Build/test ở phiên đánh giá này: **CHƯA THỰC HIỆN**.
- Cam kết tìm được `k_min` toàn cục cho mọi khối 2^24 bit với thời gian cố định: **KHÔNG CAM KẾT** nếu chưa có chứng minh/benchmark.
- Mục tiêu sản phẩm Windows standalone không yêu cầu người dùng cài công cụ phát triển: **GIỮ NGUYÊN LÀ YÊU CẦU BẮT BUỘC**.

Bước tiếp theo khi bắt đầu triển khai: kiểm kê repository và mã nguồn hiện có, xác định trạng thái build/test thực tế, lập danh sách điểm SPEC cần người dùng chốt, sau đó triển khai theo từng giai đoạn có kiểm thử và cập nhật Issue #1 cùng file main.


---

## 2026-12-15 — Cấu hình cửa sổ tìm kiếm và bỏ bypass block lớn

### Yêu cầu đã ghi nhận
- Người dùng muốn tự chọn số giây cho cửa sổ tìm kiếm ban đầu.
- Giá trị mặc định phải là 5 giây.
- Nếu hết cửa sổ ban đầu mà chưa có nghiệm, quy trình tìm kiếm được tiếp tục; cửa sổ ban đầu không phải giới hạn cứng.
- Giới hạn tổng thời gian tìm kiếm là tùy chọn riêng, không được nhầm với cửa sổ ban đầu.

### ĐÃ THỰC HIỆN
- `src/main.cpp`: giữ mặc định `initial_window_seconds = 5`.
- Thêm tên tham số `--search-window-seconds N`, đồng nghĩa với `--initial-window N`, để người dùng nhập số giây tùy chọn.
- Cập nhật dòng hướng dẫn sử dụng CLI để nêu hai tên tham số và mặc định 5 giây.
- Bỏ nhánh bypass `bitlen > 4096` vốn chuyển block lớn thẳng sang binary fallback. Block lớn hiện đi vào các giai đoạn tìm kiếm đang có trước khi fallback.
- `README_USER.md`: mô tả mặc định 5 giây, cách đổi thời gian, ví dụ 30 giây và phân biệt với `--max-search-seconds`.

### GIỚI HẠN / CHƯA HOÀN THÀNH
- Bộ tìm kiếm hiện tại vẫn chỉ thử dạng một lũy thừa và dạng số hạng tuyến tính cộng một lũy thừa; chưa phải bộ giải tổng quát cho mọi biểu diễn k.
- Khi các giai đoạn tìm kiếm hữu hạn hiện có kết thúc mà không có nghiệm, chương trình vẫn dùng binary fallback để bảo toàn dữ liệu. Vì vậy chưa thể cam kết luôn tìm đến khi gặp biểu diễn k đầu tiên trong toàn bộ không gian nghiệm.
- Chưa triển khai chính sách chụp và chọn incumbent tốt nhất đúng tại thời điểm cửa sổ ban đầu kết thúc; tùy chọn hiện tại là mốc đánh giá/thông báo, không phải bộ chọn nghiệm theo thời điểm.
- Chưa có giao diện đồ họa; người dùng cấu hình qua tham số dòng lệnh.
- Chưa build hoặc chạy kiểm thử sau các thay đổi trong phiên này. Không đánh dấu là đã kiểm thử.

### CÁCH DÙNG
```text
powerfile encode input.bin output.pwf
powerfile encode input.bin output.pwf --search-window-seconds 30
powerfile encode input.bin output.pwf --initial-window 60
```
Mặc định là 5 giây. `--max-search-seconds 0` vẫn là không đặt giới hạn tổng; đặt số dương sẽ tạo giới hạn tổng riêng.

### Thay đổi GitHub
- `src/main.cpp`: commit `cb6ef0b86440e8e3417276b155588cbef56fc4e9`.
- `README_USER.md`: commit `7fbe24ebe9990ce9f1dcb9fd89da3d50169cd277`.

### Trạng thái
- ĐÃ THỰC HIỆN: tham số tùy chọn, mặc định 5 giây; bỏ bypass block lớn; cập nhật tài liệu.
- CHƯA KIỂM THỬ: build và kiểm thử runtime sau chỉnh sửa.
- CHƯA HOÀN THÀNH: bộ tìm kiếm tổng quát và chính sách chọn nghiệm tại đúng mốc thời gian.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Người dùng xác nhận các quy ước định dạng nhị phân)

## 32. Quyết định đã được người dùng đồng ý

Trong phiên làm việc ngày 15-12-2026, người dùng đã xác nhận đồng ý toàn bộ nhóm quy ước định dạng được đề xuất. Ghi nhận đây là quyết định chính thức ở cấp nguyên tắc, thay thế các ghi chú chưa xác nhận tương ứng trước đó trong SPEC.

1. **Thứ tự bit — MSB-first:** Khi chuyển chuỗi bit của mỗi khối thành số nguyên, bit có trọng số cao được đọc trước theo quy ước MSB-first.
2. **Endianness — Big-endian:** Bản ghi số hạng 64 bit được ghi Big-endian; trường cơ số 32 bit đứng trước, trường số mũ 32 bit đứng sau.
3. **Header — 32 byte:** File có header cố định dài 32 byte, chứa tối thiểu magic, phiên bản định dạng, tổng số bit gốc và số lượng block.
4. **Padding — hai đơn vị 16 bit:** Giữ yêu cầu biểu diễn theo đơn vị 16 bit; ghép hai đơn vị 16 bit thành giá trị đếm padding 32 bit để biểu diễn đầy đủ số bit padding có thể có trong block 2^24 bit. Không thay bằng một trường 24 bit đơn.
5. **Separator — 64 bit zero:** Chỉ ghi separator 64 bit toàn 0 ở giữa hai block liên tiếp; không ghi separator sau block cuối.
6. **EOF:** EOF vật lý kết thúc block cuối.
7. **Block N=0:** Block có N=0 được biểu diễn bằng đoạn không có bản ghi số hạng. Nhận diện block theo số lượng block trong header và vị trí separator; không nhầm đoạn rỗng với EOF.

## 32.1. Chi tiết còn phải đặc tả trước khi khóa định dạng

Người dùng đã chốt các quy ước trên, nhưng chưa chốt mọi offset/kiểu dữ liệu con. Không được tự suy đoán các chi tiết sau:
- Giá trị magic cụ thể, cách mã hóa phiên bản và offset/độ rộng từng trường trong header 32 byte.
- Thứ tự của hai đơn vị 16 bit trong giá trị padding 32 bit, vị trí lưu dãy padding và cách liên kết padding với block cuối.
- Cách mã hóa số nguyên trong từng trường header và cấu trúc tổng thể của vùng metadata.
- Quy tắc chính xác cho file rỗng (0 bit), cách tính số block cho độ dài bit bất kỳ và tính nhất quán giữa block count, separator và EOF.

Các điểm này phải được mô tả đầy đủ trong SPEC trước khi triển khai parser/writer định dạng ổn định. Việc người dùng đồng ý các quy ước ở mục 32 không có nghĩa là đã duyệt chi tiết byte layout chưa được trình bày.

## 32.2. Đồng bộ tài liệu và trạng thái công việc

- **ĐÃ ĐỌC:** Đọc SPEC.md trước, sau đó đọc toàn bộ NHAT_KY_GPT.md trên nhánh main.
- **ĐÃ GHI NHẬN:** Các quyết định tại mục 32 đã có trong phần bổ sung cuối của SPEC.md; mục nhật ký này ghi lại cùng nội dung để duy trì lịch sử phiên.
- **ĐÃ THỰC HIỆN:** Nối mục 32 vào cuối NHAT_KY_GPT.md trên main và đăng nội dung mục 32 lên GitHub Issue #1.
- **CHƯA THỰC HIỆN:** Chưa sửa mã nguồn, chưa thiết kế byte layout chi tiết, chưa build và chưa chạy kiểm thử.
- **CHƯA KIỂM THỬ:** Chưa có kiểm thử parser/writer theo các quy ước mới.
- **BƯỚC TIẾP THEO:** Hoàn thiện các chi tiết còn mở tại mục 32.1 trong SPEC; tiếp tục hỏi người dùng xác nhận từng quyết định mới và ghi vào cả nhật ký GPT lẫn Issue #1.

---


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Chốt byte layout Header và quy tắc Padding/EOF)

## 33. Người dùng ủy quyền chốt các chi tiết định dạng còn mở

Người dùng yêu cầu hoàn thiện ba phần: (1) bố trí chính xác 32 byte Header, (2) cách lưu hai đơn vị 16 bit Padding, (3) xử lý tệp rỗng và xác định số block; đồng thời ủy quyền cho ChatGPT tự chọn cách triển khai miễn parser không đọc nhầm.

### 33.1. Quyết định thiết kế được chốt

**Header 32 byte, tất cả số nguyên Big-endian:**

| Offset | Độ dài | Trường | Giá trị/quy tắc |
|---:|---:|---|---|
| 0 | 4 | Magic | ASCII PWFL |
| 4 | 2 | Version | uint16 = 1 |
| 6 | 2 | Flags | uint16 = 0 |
| 8 | 8 | OriginalBitLength | uint64 |
| 16 | 8 | BlockCount | uint64 |
| 24 | 2 | PaddingWordHigh | uint16 |
| 26 | 2 | PaddingWordLow | uint16 |
| 28 | 4 | Reserved | uint32 = 0 |

**Padding:** Hai word 16 bit được lưu liền nhau tại byte 24–27 theo Big-endian; giá trị 32 bit là (PaddingWordHigh << 16) | PaddingWordLow. Padding chỉ áp dụng cho block cuối. Với B = 2^24 và r = OriginalBitLength mod B: padding bằng 0 nếu tệp rỗng hoặc r=0; ngược lại bằng B-r. Parser phải tự tính lại và kiểm tra khớp.

**Số block:** Tính bằng phép chia nguyên an toàn tràn: q=L/B, r=L%B, BlockCount=q+(r!=0). L được giới hạn uint64; đầu vào vượt giới hạn phải từ chối.

**Tệp rỗng:** L=0, BlockCount=0, Padding=0; file chỉ gồm Header 32 byte, không có payload. Payload xuất hiện khi BlockCount=0 là lỗi.

**Block rỗng / N=0:** Đoạn block có 0 bản ghi. Với block không cuối, separator zero 64 bit xuất hiện ngay tại đầu đoạn; với block cuối, EOF xuất hiện ngay tại đầu đoạn. Parser đọc theo đúng BlockCount, yêu cầu đúng BlockCount-1 separator, không có separator sau block cuối và không chấp nhận record bị cắt hoặc dữ liệu thừa. Cách này xử lý được block rỗng ở đầu, giữa, cuối và nhiều block rỗng liên tiếp.

### 33.2. Quy tắc kiểm tra parser

- Từ chối magic/version sai, flags/reserved khác 0, Header thiếu hoặc trường block count/padding không khớp.
- Với mỗi block không cuối, đọc record 8 byte đến separator; EOF sớm hoặc record thiếu byte là lỗi.
- Block cuối đọc record đến EOF; separator trong block cuối là lỗi.
- Tệp rỗng phải kết thúc ngay sau Header.
- Tổng số bit sau giải mã phải khớp OriginalBitLength; chỉ bỏ đúng padding của block cuối.

### 33.3. Trạng thái công việc

- **ĐÃ THỰC HIỆN:** Chốt thiết kế ở cấp đặc tả; cập nhật SPEC.md bằng mục 11; nối mục 33 vào NHAT_KY_GPT.md.
- **CHƯA THỰC HIỆN:** Chưa sửa parser/writer hoặc mã nguồn ứng dụng.
- **CHƯA KIỂM THỬ:** Chưa build, chưa chạy parser test, chưa chạy round-trip. Các quy tắc kiểm tra ở trên là yêu cầu kiểm thử tiếp theo, không phải kết quả test đã chạy.
- **BƯỚC TIẾP THEO:** Kiểm tra lại SPEC, journal và Issue #1 sau khi đồng bộ; sau đó mới chuyển sang thiết kế/triển khai parser-writer khi quy trình dự án cho phép.



---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Xác nhận giới hạn dung lượng và xử lý tệp lớn)

## 34. Yêu cầu người dùng: tệp lớn phải khôi phục đúng độ dài, không tràn Header

Người dùng hỏi cách bảo đảm khi phân giải một tệp lớn (ví dụ 10 GB), sau đó hợp nhất/giải mã, kích thước khôi phục không vượt hoặc sai so với nội dung mô tả trong Header.

### 34.1. Giải thích và tính toán

Header phiên bản 1 lưu OriginalBitLength bằng uint64 theo đơn vị bit, không lưu độ dài tệp mã hóa. Do đó:
- Tệp 10 GB thập phân = 10,000,000,000 byte = 80,000,000,000 bit.
- Mỗi block = 2^24 bit = 2 MiB.
- 80,000,000,000 / 16,777,216 = 4,768 block đầy đủ, dư 6,234,112 bit.
- BlockCount = 4,769.
- Padding cuối = 16,777,216 - 6,234,112 = 10,543,104 bit.
- Tệp 10 GiB = 10,737,418,240 byte = 85,899,345,920 bit, chia hết cho block size, nên có đúng 5,120 block và padding 0.

### 34.2. Quy tắc an toàn kích thước được bổ sung vào SPEC

- OriginalBitLength là uint64 theo bit; chuyển từ byte sang bit phải kiểm tra FileSizeBytes <= UINT64_MAX/8 trước phép nhân 8.
- Giới hạn byte tối đa cho nguồn byte-aligned là floor((2^64-1)/8) = 2^61-1 byte. Vượt giới hạn phải từ chối an toàn trước khi encode, không wrap/truncate.
- BlockCount tiếp tục tính bằng thương + chỉ báo số dư, không dùng công thức cộng có thể tràn.
- Mọi bộ đếm byte/bit, offset, phép cộng dồn, buffer size và chuyển kiểu đều phải kiểm tra tràn; không dùng kiểu 32 bit cho kích thước/offset tệp.
- Encode/decode phải streaming theo block/buffer, không nạp toàn bộ tệp 10 GB vào RAM.
- Header mô tả kích thước nguồn; kích thước file mã hóa được xác định bằng dữ liệu record và EOF, không lấy kích thước file mã hóa làm độ dài nguồn.
- Decode ghi tuần tự ra tệp đích tạm; chỉ báo thành công khi số bit/byte đầu ra khớp chính xác Header và các kiểm tra round-trip/format đều đạt.
- Nếu chỉ hỗ trợ tệp byte, OriginalBitLength phải chia hết cho 8. Nếu hỗ trợ bitstream không nguyên byte, phải có quy ước byte cuối rõ ràng, không tự làm tròn.

### 34.3. Trạng thái

- **ĐÃ THỰC HIỆN:** Tính toán ví dụ 10 GB và 10 GiB; bổ sung mục 11.7 vào SPEC.md; ghi mục 34 vào nhật ký GPT.
- **CHƯA THỰC HIỆN:** Chưa sửa mã nguồn I/O, bộ đếm, parser hoặc writer.
- **CHƯA KIỂM THỬ:** Chưa chạy tệp 10 GB thực tế, chưa benchmark RAM/I/O, chưa kiểm tra round-trip file lớn.
- **BƯỚC TIẾP THEO:** Đồng bộ nội dung này lên Issue #1 và xác minh ba nơi; sau đó kiểm tra triển khai thực tế có dùng bộ đếm/offset 64 bit và streaming hay chưa.



---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Bắt đầu giai đoạn hoàn thiện phần mềm)

## 35. Người dùng đồng ý chuyển sang hoàn thiện PowerFile

Người dùng xác nhận: sau khi chốt định dạng Header/Padding và quy tắc tệp lớn, bắt đầu hoàn thiện phần mềm PowerFile.

### 35.1. ĐÃ THỰC HIỆN — đọc tài liệu và kiểm kê repository

- Đã đọc SPEC.md trước tiên: `powerfile_standalone_work/SPEC.md`, SHA `0feed6f8806ee0c03525441832d0dd54690b2061`.
- Đã đọc toàn bộ NHAT_KY_GPT.md sau đó: SHA `df99a1153a51268c72f60e8b0c07281b1867352c`.
- Đã kiểm tra cây repository trên nhánh main. Mã nguồn hiện nằm ở `powerfile_standalone_work/src/main.cpp`, không phải `src/main.cpp` tại thư mục gốc.
- Các thành phần hiện có: CMakeLists.txt, mã C++17 CLI, README người dùng, script build Windows, script smoke test round-trip, recipe Inno Setup, RELEASE_STATUS.md và TEST_REPORT.md.
- Chưa tìm thấy giao diện đồ họa, bộ kiểm thử parser tự động đầy đủ hoặc workflow Windows CI trong cây repository hiện tại.

### 35.2. Các vấn đề kỹ thuật quan trọng phát hiện khi đọc mã

1. **Header hiện tại không tương thích SPEC mới:** mã đang ghi magic 8 byte `PWRFILE1`, version và block size dưới dạng hai trường uint32; SPEC mục 11 yêu cầu magic 4 byte `PWFL`, version uint16, flags uint16, OriginalBitLength uint64, BlockCount uint64, hai padding word uint16 và Reserved uint32. Cùng có độ dài 32 byte nhưng layout khác nhau; không được phát hành file mới theo layout cũ.
2. **Tính BlockCount có nguy cơ tràn:** mã đang dùng `(original_bits + BLOCK_BITS - 1) / BLOCK_BITS`; phải thay bằng thương + số dư theo SPEC.
3. **Thiếu kiểm tra padding khi decode:** bộ giải mã chưa đọc trường padding theo Header mới và chưa xác minh các bit padding cuối bằng 0 trước khi bỏ chúng.
4. **Tính an toàn đầu ra:** encode/decode hiện mở trực tiếp tệp đích với truncate; cần chuyển sang tệp tạm, xác minh xong mới thay thế đích để tránh để lại tệp đầu ra có vẻ hoàn chỉnh khi thao tác thất bại.
5. **I/O và giới hạn kích thước:** cần rà soát mọi chuyển kiểu, offset, phép cộng dồn và số đếm; xác nhận không có đường nào thu hẹp xuống 32 bit.
6. **Solver chưa hoàn chỉnh:** hiện chỉ có tìm kiếm ứng viên một lũy thừa và dạng một số hạng tuyến tính cộng một lũy thừa; phần còn lại dùng binary fallback exact. Fallback bảo toàn dữ liệu nhưng không chứng minh hoặc bảo đảm k tối thiểu.
7. **Cửa sổ tìm kiếm chưa đúng hành vi đã thống nhất:** mã chưa chụp/chọn incumbent tốt nhất đúng tại mốc cửa sổ ban đầu; điều kiện log hiện tại không phản ánh chính xác mốc đó với block lớn.
8. **Tài liệu chưa đồng bộ:** README còn mô tả giới hạn search 4096 bit và full-block binary fallback theo trạng thái cũ, trong khi mã hiện cho block lớn đi qua các stage ứng viên rồi fallback. Cần cập nhật sau khi hành vi được sửa và test.
9. **Đóng gói Windows chưa hoàn tất:** installer .iss chỉ là recipe; RELEASE_STATUS xác nhận chưa có Windows executable, chưa chạy Windows test và chưa tạo Setup.exe. Script build hiện chỉ tạo payload; chưa tự compile installer.
10. **Kiểm thử hiện có quá ít:** TEST_REPORT ghi nhận Linux build và ba round-trip mẫu; chưa có Windows/MSVC, malformed input, partial-block matrix, multi-block random data, file lớn, interruption/recovery hoặc installer tests.

### 35.3. Trình tự hoàn thiện đề xuất

- Giai đoạn A — khóa kiến trúc sản phẩm và UX Windows; xác nhận rõ GUI hay CLI.
- Giai đoạn B — triển khai format v1 đúng SPEC, parser/writer an toàn, streaming, temporary output và kiểm tra round-trip.
- Giai đoạn C — xây test tự động cho empty, zero blocks, 1 block, multi-block, partial block, corrupted/truncated file, overflow và file lớn.
- Giai đoạn D — hoàn thiện solver; phân biệt OPTIMAL_PROVEN / BEST_FOUND / INCOMPLETE, không quảng cáo binary fallback là tối ưu.
- Giai đoạn E — hoàn thiện tiến trình, hủy tác vụ, checkpoint/resume, log và báo cáo.
- Giai đoạn F — build Windows x64, chạy kiểm thử trên Windows, tạo installer và kiểm tra cài/gỡ trên máy sạch.

### 35.4. Trạng thái

- **ĐÃ THỰC HIỆN:** Đọc SPEC và toàn bộ nhật ký; kiểm tra cây repository và các tệp build/source/test/installer; lập danh sách lỗi và hạng mục còn thiếu.
- **CHƯA THỰC HIỆN:** Chưa sửa mã nguồn trong phiên kiểm kê này.
- **CHƯA KIỂM THỬ:** Chưa chạy build mới hoặc test mới trong phiên này.
- **CẦN NGƯỜI DÙNG XÁC NHẬN:** Giao diện cuối cùng là ứng dụng cửa sổ Windows (GUI) hay tiếp tục CLI. Không tự coi recipe installer hiện tại là phần mềm đã phát hành.
- **LƯU Ý:** Không cam kết solver chứng minh k_min cho mọi block 2^24 bit nếu chưa có thuật toán, chứng minh và benchmark tương ứng. Exact fallback chỉ là bảo toàn dữ liệu, không phải tối ưu nén.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Người dùng xác nhận giao diện cửa sổ và tiến trình)

## 36. Quyết định UX đã được người dùng xác nhận

Người dùng xác nhận PowerFile phải dùng **giao diện cửa sổ Windows**, đồng thời yêu cầu chọn nơi lưu khi khôi phục tệp gốc và hiển thị thanh tiến trình cho cả hai chiều xử lý.

### 36.1. Yêu cầu chính thức

1. **Ứng dụng GUI Windows:** Giao diện cửa sổ là giao diện sản phẩm chính. CLI nếu được giữ lại chỉ là phương án phụ trợ/automation, không thay thế GUI.
2. **Chọn nơi lưu tệp gốc:** Khi hợp nhất/giải mã file PowerFile, phải mở hộp thoại cho người dùng chọn thư mục và tên tệp khôi phục. Nếu người dùng hủy chọn đường dẫn thì không chạy tác vụ. Không tự ý ghi đè tệp đang tồn tại; phải xác nhận rõ. Đầu ra được ghi vào tệp tạm, xác minh xong mới công bố thành tệp đích.
3. **Tiến trình phân rã/mã hóa:** Có thanh tiến trình thể hiện phần trăm, số block hoàn tất/tổng block, giai đoạn và trạng thái. Khi solver đang xử lý một block mà chưa đo được tiến độ nội bộ, hiển thị trạng thái/hoạt động thay vì tạo phần trăm giả.
4. **Tiến trình hợp nhất/giải mã:** Có thanh tiến trình riêng, thể hiện phần trăm, số block đã giải mã và ghi an toàn/tổng block, giai đoạn và trạng thái. Chỉ báo hoàn tất sau khi xác minh kích thước đầu ra khớp Header và tệp đích được công bố thành công.
5. **Trạng thái giao diện:** Phân biệt chờ, đang chạy, xác minh, hoàn tất, đã hủy và thất bại; cửa sổ không được treo trong khi xử lý nền.

### 36.2. Đồng bộ SPEC

- Đã bổ sung mục 12 vào powerfile_standalone_work/SPEC.md.
- SPEC commit: 40d9d95ce05438960246ed32e48d50e1cf06d7d1.
- SPEC blob SHA mới: 92fd0e2e042a9958ff8f06bf9bec0cf12b0fe773.
- Các yêu cầu GUI, Save As, tiến trình phân rã và tiến trình hợp nhất hiện là yêu cầu đã xác nhận.
- Ngôn ngữ giao diện, bố cục chi tiết và framework GUI vẫn chưa chốt; sẽ được lựa chọn trong thiết kế triển khai, không tự ghi là quyết định của người dùng.

### 36.3. Trạng thái thực hiện

- **ĐÃ THỰC HIỆN:** Đọc SPEC trước; đọc nhật ký GPT theo các phần trên nhánh main; ghi nhận xác nhận GUI và yêu cầu tiến trình.
- **ĐÃ THỰC HIỆN:** Cập nhật SPEC mục 12.
- **CHƯA THỰC HIỆN:** Chưa viết giao diện GUI, hộp thoại Save As hoặc các thanh tiến trình trong mã nguồn.
- **CHƯA KIỂM THỬ:** Chưa build GUI, chưa chạy thử chọn đường dẫn, chưa kiểm thử tiến trình encode/decode và chưa tạo installer.
- **BƯỚC TIẾP THEO:** Thiết kế kiến trúc GUI/worker và triển khai theo giai đoạn; ưu tiên format v1 an toàn và kiểm thử round-trip trước khi đóng gói giao diện hoàn chỉnh.
- **GHI CHÚ LỊCH SỬ:** Mục 35.4 từng ghi “cần người dùng xác nhận GUI hay CLI”. Quyết định mới tại mục 36 thay thế trạng thái chờ đó; nội dung cũ được giữ nguyên để bảo toàn lịch sử.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Kiểm tra kiến trúc mã nguồn sau khi chốt GUI)

## 37. Kiểm tra hiện trạng source/build/installer

Sau khi ghi nhận yêu cầu GUI, đã đọc lại các tệp triển khai hiện tại trên main:
- powerfile_standalone_work/CMakeLists.txt
- powerfile_standalone_work/src/main.cpp
- powerfile_standalone_work/scripts/build-windows.ps1
- powerfile_standalone_work/installer/PowerFile.iss
- powerfile_standalone_work/README_USER.md
- powerfile_standalone_work/RELEASE_STATUS.md

### 37.1. Hiện trạng xác minh từ mã nguồn

1. Source hiện chỉ có CLI; chưa có cửa sổ, control, hộp thoại chọn tệp hoặc progress bar GUI.
2. CMake chỉ tạo executable powerfile từ src/main.cpp; chưa có GUI target hoặc liên kết Windows UI libraries.
3. Build script Windows chỉ copy powerfile.exe CLI và tài liệu vào dist; chưa build GUI.
4. Inno Setup hiện tạo shortcut kiểu Command Prompt; không có shortcut mở ứng dụng cửa sổ.
5. Source vẫn ghi Header cũ: magic 8 byte PWRFILE1, version và block size là uint32. Điều này không tương thích Header 32 byte PWFL theo SPEC mục 11.
6. Công thức block count hiện tại dùng (original_bits + BLOCK_BITS - 1) / BLOCK_BITS, cần thay bằng phép chia + số dư để tránh overflow.
7. Encode/decode hiện mở trực tiếp output với truncate; chưa thực hiện temporary output + verify + publish an toàn như SPEC 11.7.
8. Decode chưa đọc/kiểm tra hai trường padding trong Header theo SPEC mới.
9. Tiến trình hiện chỉ in ra stderr theo dòng console; chưa có callback/progress event để cập nhật giao diện.
10. README, release status và installer đều đang mô tả/đóng gói prototype CLI; chưa thể gọi đây là bản GUI hay installer hoàn chỉnh.

### 37.2. Hướng kỹ thuật đề xuất

- Đề xuất dùng **Win32 native GUI** (Windows API + Common Controls + Windows Shell file dialogs) để tạo ứng dụng cửa sổ mà không thêm runtime GUI bên ngoài. Đây là lựa chọn kỹ thuật đề xuất của quá trình triển khai, không phải yêu cầu framework do người dùng chỉ định.
- Tách core xử lý khỏi giao diện; worker thread thực hiện encode/decode và gửi progress events về UI thread để cửa sổ không bị treo.
- Dùng hộp thoại Save As của Windows cho đường dẫn khôi phục; hủy hộp thoại thì không bắt đầu decode.
- Tạo progress model dùng chung cho CLI/test và GUI; chỉ tăng tiến độ block sau khi block đã hoàn tất/được xác minh, không bịa phần trăm nội bộ solver.
- Ưu tiên sửa format v1 theo SPEC, parser/writer và temporary output trước; sau đó mới gắn GUI, progress, installer và kiểm thử Windows.

### 37.3. Trạng thái

- **ĐÃ THỰC HIỆN:** Đọc và kiểm tra các tệp source/build/installer/tài liệu nêu trên; xác định các điểm không tương thích với SPEC và các phần GUI còn thiếu.
- **ĐỀ XUẤT:** Dùng Win32 native GUI, worker thread và progress events; chưa coi framework này là quyết định người dùng đã xác nhận.
- **CHƯA THỰC HIỆN:** Chưa sửa source, CMake, build script hoặc installer trong lượt kiểm tra này.
- **CHƯA KIỂM THỬ:** Chưa build GUI, chưa build Windows, chưa test parser/writer mới, Save As hoặc progress bars.
- **BƯỚC TIẾP THEO:** Refactor core và sửa format v1 an toàn, thêm test; sau đó triển khai Win32 GUI và đóng gói installer.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Triển khai lõi format v1, xác minh byte-for-byte và GUI Windows)

## 38. Bắt đầu viết mã theo ưu tiên tuyệt đối: khôi phục đúng dữ liệu gốc

Người dùng yêu cầu bắt đầu viết mã và nhấn mạnh ưu tiên số một là phân rã/hợp nhất phải khôi phục chính xác dữ liệu gốc. Phiên này đã chuyển từ kiểm kê sang triển khai một tranche đầu tiên.

### 38.1. Các tệp mã nguồn đã triển khai

- `powerfile_standalone_work/src/core.hpp`: API lõi, progress event, cancellation flag.
- `powerfile_standalone_work/src/core.cpp`: format v1, Header, block I/O, Big Integer, encoder/decoder, temporary output, kiểm tra và công bố an toàn.
- `powerfile_standalone_work/src/main.cpp`: CLI phục vụ automation/test.
- `powerfile_standalone_work/src/gui_win32.cpp`: giao diện cửa sổ Windows native.
- `powerfile_standalone_work/tests/format_tests.cpp`: kiểm thử round-trip và dữ liệu lỗi.
- `powerfile_standalone_work/CMakeLists.txt`: core library, CLI, CTest và Windows GUI target.
- `.github/workflows/powerfile-ci.yml`: CI Linux và Windows.
- Đã cập nhật build script Windows, Inno Setup recipe, README_USER, RELEASE_STATUS và TEST_REPORT.

### 38.2. ĐÃ THỰC HIỆN trong lõi xử lý

1. Đã thay Header cũ PWRFILE1 bằng Header v1 đúng SPEC: 32 byte, magic PWFL, version/flags uint16, OriginalBitLength uint64, BlockCount uint64, hai padding word uint16 và Reserved uint32; Big-endian.
2. Tính BlockCount bằng thương + số dư, tránh phép cộng có thể tràn.
3. Chỉ nhận tệp byte-aligned ở phiên bản triển khai hiện tại; đọc/ghi streaming theo block 2 MiB, không nạp toàn bộ file vào RAM.
4. Chuyển block sang Big Integer MSB-first; số hạng được xác minh bằng số học nguyên chính xác.
5. Encoder dùng một số hạng trực tiếp cho N trong miền uint32; với block lớn hơn dùng binary decomposition chính xác. Binary decomposition bảo đảm tổng đúng nhưng **không chứng minh k tối thiểu**.
6. Decoder kiểm tra magic/version/flags/reserved, độ dài Header, block count, padding, separator, record 8 byte, miền lũy thừa, tổng block và các bit padding cuối.
7. Encode và decode ghi vào tệp tạm cùng thư mục đích; không tự động ghi đè tệp đích đang tồn tại.
8. Encoder có bước kiểm tra độc lập: đóng archive tạm, giải mã lại archive đó, so sánh từng byte của tệp khôi phục với tệp nguồn; chỉ công bố archive sau khi so sánh giống tuyệt đối.
9. Decoder chỉ công bố tệp gốc sau khi toàn bộ block hợp lệ và số byte đầu ra khớp Header.
10. Bộ cộng riêng cho các số hạng 2^y dùng limb 64-bit có xử lý carry chính xác, tránh cộng Big Integer khổng lồ lặp đi lặp lại cho binary fallback.
11. Có progress callback theo block và cancellation an toàn tại ranh giới block; encode read-back verification cũng nhận tín hiệu hủy.
12. Có test bảo vệ tệp đích đã tồn tại, từ chối Header bị cắt và từ chối bit padding bị sửa.

### 38.3. ĐÃ THỰC HIỆN trong GUI Windows

- Thêm mã Win32 native GUI, không cần Qt runtime.
- Có nút chọn tệp nguồn.
- Có thao tác PHÂN RÃ/MÃ HÓA và HỢP NHẤT/KHÔI PHỤC.
- Có hai progress bar riêng cho phân rã và hợp nhất.
- Khi khôi phục, hộp thoại Open chọn archive rồi hộp thoại Save As bắt buộc chọn tên và thư mục tệp gốc. Hủy Save As thì không bắt đầu tác vụ.
- Worker thread xử lý nền, UI nhận progress qua message queue; có nút yêu cầu dừng sau block hiện tại.
- CMake tạo cả CLI và GUI target trên Windows.
- Build script/installer recipe được đổi sang GUI-first, giữ CLI làm công cụ phụ.

### 38.4. Kiểm thử đã chạy và kết quả

- **ĐÃ KIỂM THỬ:** GitHub Actions Linux CI run 49521989083, commit được kiểm thử d8ee8a6d31e6da90d920ae25cf544cf89ba600e3.
- Configure: PASS; Build: PASS; CTest: PASS (1/1 test target, 0.34 giây).
- Bộ test có 8 fixture round-trip: tệp rỗng, byte 0, byte 1, tệp zero ngắn, chuỗi byte hỗn hợp, đúng block 2 MiB, tệp nhiều block 2 MiB + 37 byte và dữ liệu ngẫu nhiên xác định 131,071 byte.
- Các kiểm tra bổ sung: Header rỗng đúng 32 byte và magic PWFL; bit padding bị sửa phải bị từ chối; tệp đích có sẵn không bị ghi đè; Header bị cắt phải bị từ chối và không công bố đầu ra.
- Có một lần CI build thất bại tại commit 0113be1 do biến test `rejected` chưa được khai báo đúng vị trí; đã sửa test và lần CI sau tại d8ee8a6 PASS.
- GCC/Boost từng phát ra warning array-bounds bên trong cpp_int shift; sau đó đã đổi kiểm tra padding sang phép lấy trailing-bit index exact. Thay đổi warning này đang chờ lượt CI mới xác nhận.

### 38.5. Trạng thái Windows và phát hành

- **CHƯA KIỂM THỬ:** Chưa có kết quả Windows/MSVC build của GUI ở thời điểm ghi mục này.
- Windows CI run 49522296213: job Linux PASS; job Windows đang chạy bước cài Boost headers, chưa tới bước configure/build/test.
- **CHƯA KIỂM THỬ:** Chưa chạy GUI thủ công, Save As, Unicode path, progress/cancel, tệp 10 GB hoặc Inno Setup.
- **CHƯA PHÁT HÀNH:** Chưa có Setup.exe được build và xác nhận; chưa có binary Windows để phân phối.

### 38.6. Giới hạn quan trọng cần nói rõ

- Solver tổng quát chứng minh minimum k chưa được triển khai. Binary fallback bảo toàn dữ liệu chính xác nhưng có thể tạo rất nhiều record và không phải nén tối ưu.
- Format v1 không có checksum/hash trong Header; Reserved phải giữ 0. Encoder tự giải mã và so sánh byte-for-byte trước khi công bố archive mới, nhưng nếu archive bị sửa độc lập về sau thành một archive khác vẫn hợp lệ thì v1 không thể xác thực nó với nguồn ban đầu nếu không có hash ngoài.
- Đã bổ sung nguyên tắc dữ liệu chính xác ưu tiên tuyệt đối vào SPEC mục 13; không tự ý nhét checksum vào Reserved hoặc thay đổi Header v1.

### 38.7. Đồng bộ và bước tiếp theo

- SPEC commit bổ sung mục 13: b892f014933f5232833cf6f754ad540b946a8c33.
- Các mã nguồn và tài liệu đã được commit trực tiếp trên main; commit cuối cùng tại thời điểm ghi cần được xác minh lại từ branch head.
- **BƯỚC TIẾP THEO:** Chờ Windows CI; sửa mọi lỗi compile/test; kiểm thử malformed records/separators và các biên padding; sau đó chạy GUI trên Windows, hoàn thiện build/installer. Chưa tuyên bố sản phẩm hoàn tất hoặc phát hành.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Kết quả Windows CI đầu tiên và sửa runtime test)

## 39. Windows CI đã compile được GUI, phát hiện lỗi liên kết ở test target

### 39.1. Kết quả CI

- Workflow run: 49522296213.
- Job Linux: **PASS** (configure, build, CTest).
- Job Windows: configure thành công; **Win32 GUI target đã compile và tạo PowerFile.exe**.
- Windows job thất bại ở bước link executable test PowerFile_format_tests.exe, không phải do source GUI. Log báo LNK2038 RuntimeLibrary mismatch: core library dùng MT_StaticRelease, trong khi test object dùng MD_DynamicRelease; kéo theo LNK2005/LNK1169.
- Vì bước build chung thất bại, Windows CTest chưa được chạy.

### 39.2. Sửa lỗi

- Đã bổ sung MSVC_RUNTIME_LIBRARY = MultiThreaded (Debug tương ứng MultiThreadedDebug) cho target powerfile_format_tests trong CMakeLists.txt, đồng bộ với core/CLI/GUI.
- CMake fix commit: 1c49755f027cf6de001e2e2c50d5191a72f29ede.
- **CHƯA KIỂM THỬ LẠI:** Fix này đang chờ Windows CI của commit mới hoàn tất.

### 39.3. Trạng thái

- **ĐÃ THỰC HIỆN:** Đọc log Windows CI, xác định lỗi runtime mismatch; xác nhận GUI executable đã compile; sửa cấu hình runtime của test target.
- **CHƯA KIỂM THỬ:** Chưa có Windows CTest pass; chưa chạy GUI thủ công.
- **BƯỚC TIẾP THEO:** Chờ Windows CI sau commit CMake fix; nếu build/test pass, tiếp tục kiểm thử GUI và installer. Nếu lỗi khác xuất hiện, sửa theo log thực tế.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Mở rộng test parser và ưu tiên CI mới nhất)

## 40. Mở rộng kiểm thử định dạng và giảm hàng đợi CI

### 40.1. Test mới đã thêm

Trong `powerfile_standalone_work/tests/format_tests.cpp`, bổ sung:
- Từ chối separator 64-bit zero xuất hiện sau block cuối.
- Từ chối bản ghi 64-bit bị cắt còn một phần.
- Từ chối Header có BlockCount không khớp OriginalBitLength.
- Mọi trường hợp lỗi đều xác nhận không công bố tệp đầu ra.

Commit test: 3af1a1fd14897f5c628ce7170aef86afd56ea049.
**CHƯA KIỂM THỬ:** Các test bổ sung này chưa có kết quả CI pass tại thời điểm ghi.

### 40.2. Cấu hình CI

- Đã thêm concurrency group theo branch/ref và cancel-in-progress để tránh tiêu tốn runner cho các commit cũ khi source tiếp tục thay đổi.
- Commit workflow concurrency: 5cb701cb7fb91be6136c881df42cce0dd063c3ad.
- Workflow run mới theo commit này: 49523287084, trạng thái QUEUED tại thời điểm ghi.

### 40.3. Trạng thái kiểm thử mới nhất

- Linux CI đã PASS ở các commit trước; run mới cần chạy lại với test bổ sung và CMake runtime fix mới nhất.
- Windows GUI target đã compile trong run 49522296213; toàn job thất bại khi link test target do mismatch MT/MD runtime. CMake fix đã được commit tại 1c49755f027cf6de001e2e2c50d5191a72f29ede.
- Chưa có kết quả xác nhận fix runtime trên Windows; chưa có Windows CTest pass.
- **BƯỚC TIẾP THEO:** Chờ run mới nhất, kiểm tra log từng job; cập nhật TEST_REPORT/RELEASE_STATUS theo đúng kết quả thực tế, không suy diễn.

### 40.4. Đồng bộ

- Đã nối mục 40 vào NHAT_KY_GPT.md trên main; cần đăng cùng nội dung lên Issue #1 và xác minh hai nơi.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Người dùng xác nhận solver tối ưu k là trái tim PowerFile)

## 41. Thuật toán tìm k tối ưu là trái tim của phần mềm

Người dùng yêu cầu bổ sung rõ vào định hướng dự án rằng **thuật toán tìm k tối ưu là trái tim của PowerFile**. Đây là nguyên tắc ưu tiên chiến lược, không phải một tính năng phụ.

### 41.1. Nội dung đã ghi vào SPEC

- Solver tìm (k_{\min}) là năng lực thuật toán trung tâm và mục tiêu phát triển chiến lược số một của PowerFile.
- Mỗi block phải được biểu diễn bằng tổng lũy thừa chính xác với số hạng ít nhất có thể trong miền cơ số/số mũ đã xác nhận.
- GUI, I/O, định dạng, mã hóa/giải mã, bộ nhớ, đa luồng và đóng gói phải phục vụ/bảo vệ mục tiêu solver; không được thay thế mục tiêu đó.
- Phân biệt nghiêm ngặt `OPTIMAL_PROVEN`, `BEST_FOUND` và `INCOMPLETE`. Chỉ gọi tối ưu khi có chứng minh không tồn tại nghiệm với ít số hạng hơn.
- Duy trì incumbent/BEST_K; xây dựng solver cho (k=1), (k=2), (k\ge3); nghiên cứu candidate generation, integer roots, LAG/multi-candidate greedy, backtracking, MITM, Branch and Bound, local improvement và proof ledger.
- Heuristic/logarit chỉ định hướng hoặc xếp hạng ứng viên; không được dùng để cắt tỉa nếu không có chứng minh. Mọi nghiệm phải được xác minh bằng Big Integer chính xác.
- Binary fallback hiện tại chỉ bảo toàn dữ liệu, không bảo đảm tối ưu (k); phải báo đúng trạng thái, không quảng cáo là nén tối ưu.
- Benchmark phải đo cả chất lượng (k) lẫn thời gian/tài nguyên.

### 41.2. Đồng bộ

- **ĐÃ THỰC HIỆN:** Đọc SPEC.md trên main trước khi cập nhật.
- **ĐÃ THỰC HIỆN:** Đọc toàn bộ NHAT_KY_GPT.md trên main trước khi cập nhật.
- **ĐÃ THỰC HIỆN:** Bổ sung mục 14 vào SPEC.md để xác lập solver tối ưu (k) là trái tim PowerFile.
- **ĐÃ THỰC HIỆN:** Bổ sung mục 41 vào NHAT_KY_GPT.md để lưu quyết định và trạng thái.
- **CHƯA THỰC HIỆN:** Chưa thay đổi thuật toán hay mã nguồn solver trong lượt này.
- **CHƯA KIỂM THỬ:** Chưa có benchmark/chứng minh mới; không có tuyên bố solver đã hoàn thành.
- **BƯỚC TIẾP THEO:** Đối chiếu source và các gói nghiên cứu cũ với mục tiêu mục 14 trước khi quyết định thiết kế/viết tiếp solver.



---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Xác nhận tìm k theo ngân sách thời gian, mặc định 5 giây)

## 42. Tìm kiếm k theo thời gian — mô hình Anytime Optimization

Người dùng xác nhận không nên buộc phần mềm chờ đến khi tìm được/chứng minh được k_min vì thời gian có thể kéo dài không xác định. Thay vào đó, PowerFile cần tối ưu chất lượng nghiệm theo ngân sách thời gian do người dùng chọn.

### 42.1. Yêu cầu đã xác nhận

- Giao diện tìm kiếm k cho phép tùy chỉnh thời gian.
- Ngân sách mặc định là **5 giây**.
- Người dùng có thể chọn mốc khác, ví dụ 10 giây hoặc thời gian tùy chỉnh.
- Solver cần tìm nghiệm tốt nhanh, sau đó tiếp tục thử các phương án để cải thiện k trong thời gian còn lại.
- Khi hết thời gian, trả về nghiệm hợp lệ tốt nhất đã tìm được; không bắt người dùng chờ vô hạn để chứng minh k_min.
- Nếu chứng minh được tối ưu trước hạn thì báo OPTIMAL_PROVEN; nếu chưa chứng minh thì báo BEST_FOUND hoặc INCOMPLETE đúng thực tế.
- Thời gian tìm kiếm dài hơn thường tăng cơ hội cải thiện k hoặc chứng minh tối ưu, nhưng không bảo đảm k luôn giảm theo từng mốc và không bảo đảm tìm được k_min.

### 42.2. Định hướng thuật toán

- Áp dụng mô hình Anytime Optimization, giữ incumbent/BEST_K trong toàn bộ quá trình.
- Phối hợp tham lam để có nghiệm ban đầu nhanh với multi-candidate/LAG, local improvement, backtracking, Meet-in-the-Middle, Branch and Bound và các phương pháp phù hợp khác.
- Ưu tiên tiếp tục từ nghiệm/trạng thái tìm kiếm trước khi người dùng tăng thời gian, nếu có thể lưu checkpoint hiệu quả.
- Hết thời gian phải dừng an toàn; mọi nghiệm được chấp nhận vẫn phải xác minh bằng Big Integer chính xác.

### 42.3. Đồng bộ và trạng thái

- **ĐÃ THỰC HIỆN:** Đọc SPEC.md và NHAT_KY_GPT.md trên main trước khi cập nhật.
- **ĐÃ THỰC HIỆN:** Bổ sung SPEC mục 15 về ngân sách thời gian, mô hình anytime và giao diện mặc định 5 giây.
- **ĐÃ THỰC HIỆN:** Bổ sung mục 42 vào nhật ký GPT.
- **CHƯA THỰC HIỆN:** Chưa thay đổi mã nguồn solver hoặc GUI; chưa có bộ điều phối thời gian/checkpoint.
- **CHƯA KIỂM THỬ:** Chưa benchmark 5/10/30 giây; chưa xác nhận mức cải thiện k thực tế theo thời gian.
- **BƯỚC TIẾP THEO:** Khi triển khai solver, xây dựng cơ chế tìm nghiệm ban đầu nhanh, cải thiện liên tục, dừng theo deadline và báo trạng thái chứng minh trung thực.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Tích hợp solver tìm k theo thời gian và trường tùy chỉnh 5 giây)

## 43. Tranche solver Anytime đầu tiên đã được nối vào encoder

Người dùng yêu cầu hoàn thiện mã nguồn. Đã đọc SPEC.md trước, sau đó đọc toàn bộ NHAT_KY_GPT.md; kiểm kê source, CI và các ghi chú nghiên cứu LAG cũ trước khi sửa.

### 43.1. Mã nguồn đã thay đổi

- Thêm src/solver.hpp và src/solver.cpp: bộ tìm kiếm có giới hạn thời gian, sinh ứng viên cơ số theo các lớp, dùng logarit để xếp thứ tự ứng viên, xác minh lũy thừa bằng Big Integer, giữ nhiều nhánh trong beam nhỏ và duy trì incumbent.
- Tích hợp solver vào src/core.cpp. Ngân sách áp dụng riêng cho từng block 2^24 bit; mặc định 5 giây. Kết quả báo k, số ứng viên đã kiểm tra, thời gian và trạng thái.
- Thêm Options.optimization_time_seconds trong src/core.hpp.
- Thêm trường nhập thời gian tối ưu k (giây/block), mặc định 5, trong src/gui_win32.cpp.
- CLI src/main.cpp nhận tham số thời gian tùy chọn khi encode.
- CMakeLists.txt biên dịch solver.cpp.
- tests/format_tests.cpp bổ sung kiểm tra trường hợp tìm thấy một lũy thừa chính xác (k=1) và ứng viên hai số hạng gần lũy thừa. Các fixture round-trip thông thường đặt thời gian tìm kiếm bằng 0 để kiểm thử format nhanh và xác định.

### 43.2. Quy tắc kết quả và giới hạn cần công khai

- Nếu tìm thấy biểu diễn chính xác một số hạng, k=1 được chứng minh tối ưu toàn cục; N=0 cũng có k=0.
- Các trường hợp còn lại hiện báo BEST_FOUND; solver hiện tại chưa chứng minh tổng quát k=2 hoặc k>=3.
- Khi hết thời gian, phần dư được ghi bằng khai triển nhị phân chính xác. Tính đúng đắn/khôi phục dữ liệu vẫn ưu tiên tuyệt đối.
- Tăng thời gian chỉ tăng cơ hội cải thiện nghiệm; không bảo đảm k giảm hoặc đạt k_min.
- Đây là tranche thuật toán ban đầu, chưa phải hoàn thiện cuối cùng của solver. Cần tiếp tục phát triển candidate engine, backtracking/local improvement, MITM, cận chứng minh và proof ledger.

### 43.3. Sửa lỗi decoder và CI

- Trước đó Windows CI đã compile GUI/CLI/test nhưng CTest gặp segmentation fault.
- Đã sửa decoder để không gọi Boost import_bits với toàn bộ mảng limb bằng 0; chỉ import từ limb khác 0 cao nhất. Đồng thời giảm công việc trên block zero-heavy.
- CI Linux/Windows cho tranche solver mới đang chờ chạy lại trên commit mới nhất; chưa ghi nhận pass.
- Chưa benchmark chất lượng k với block thực 2^24 bit ở các mốc 5/10/30 giây; chưa kiểm thử GUI thủ công hoặc installer.

### 43.4. Trạng thái

- **ĐÃ THỰC HIỆN:** Thêm solver thời gian giới hạn và nối vào pipeline encode.
- **ĐÃ THỰC HIỆN:** Giao diện GUI có mặc định 5 giây/block và cho phép nhập thời gian khác.
- **ĐÃ THỰC HIỆN:** CLI hỗ trợ tham số giây/block.
- **ĐÃ THỰC HIỆN:** Bổ sung test solver một hạng và gần lũy thừa hai hạng.
- **CHƯA KIỂM THỬ:** CI mới nhất, Windows CTest, benchmark block 2^24 bit, GUI thủ công, installer.
- **CHƯA HOÀN THÀNH:** Chứng minh k_min tổng quát; solver k=2 và k>=3 vẫn là việc tiếp theo.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Kết quả CI đầu tiên sau tích hợp solver)

## 44. Linux CI đã PASS; Windows CI đang chờ xác nhận

- Workflow run: 49529867245.
- Source commit được kiểm thử: c2837589f232f6daa2d94440341a58f357f66a10.
- **ĐÃ KIỂM THỬ — Linux:** CMake configure PASS; build PASS; CTest PASS (1/1 test target). Test executable hoàn tất trong 0.21 giây, tổng CTest 0.25 giây. Bao gồm test solver một hạng, ứng viên hai hạng gần lũy thừa và các fixture format/round-trip.
- **CHƯA KIỂM THỬ XONG — Windows:** Job Windows vẫn đang ở bước cài Boost headers; chưa tới configure/build/CTest. Không được ghi nhận Windows pass.
- Đã cập nhật TEST_REPORT.md để lưu kết quả Linux và trạng thái Windows.
- **BƯỚC TIẾP THEO:** Chờ Windows CI; nếu CTest vẫn crash, lấy log và sửa theo lỗi thực tế. Sau khi CI ổn định, bổ sung test encode→decode có bật solver, benchmark block 2^24 bit ở 5/10/30 giây, rồi kiểm tra GUI/installer trên Windows.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Chốt mục tiêu Beta: tối ưu k theo thời gian, không theo đuổi k_min)

## 45. Mục tiêu của Beta là nghiệm k tốt nhất trong thời gian người dùng cho phép

Người dùng làm rõ và xác nhận nguyên tắc sản phẩm: **k_min không phải mục tiêu của bản Beta**. Mục tiêu là tìm nghiệm có số hạng (k) tốt nhất có thể, nhanh nhất có thể, trong ngân sách thời gian tìm kiếm do người dùng chọn.

### 45.1. Quyết định đã xác nhận

- Solver cần có nghiệm chính xác hợp lệ thật nhanh, rồi tiếp tục cải thiện nghiệm và giảm k trong thời gian còn lại (Anytime Optimization).
- Ngân sách mặc định hiện tại là 5 giây/block; người dùng có thể thay đổi.
- Khi hết thời gian, trả về nghiệm có k nhỏ nhất mà solver đã tìm thấy và xác minh chính xác trong lượt tìm kiếm đó; không chờ vô hạn để chứng minh không có nghiệm tốt hơn.
- Tất cả nghiệm phải được xác minh bằng Big Integer/số học nguyên chính xác. Phương án dự phòng phải bảo đảm khôi phục dữ liệu chính xác.
- Tăng thời gian chỉ tăng cơ hội tìm được k tốt hơn; không bảo đảm k giảm và không bảo đảm đạt k_min.
- k_min chỉ là mốc tham chiếu toán học/nghiên cứu hoặc trường hợp có thể chứng minh nhanh; không phải mục tiêu bắt buộc, tiêu chí chặn phát hành hay thước đo thành công của Beta.
- Chỉ số thành công của Beta là chất lượng k thực tế trong ngân sách thời gian, cùng tốc độ, độ ổn định và khả năng khôi phục chính xác.

### 45.2. Điều chỉnh định hướng đặc tả

- Mục 16 của SPEC.md được bổ sung để làm rõ quyết định mới nhất và ưu tiên của Beta.
- Những mô tả cũ xem chứng minh k_min là mục tiêu số một/điều kiện thành công được hiểu lại theo quyết định mới này. Lịch sử cũ được giữ nguyên, không xóa.
- “Trái tim” của Beta là bộ tối ưu k theo thời gian (time-bounded anytime optimizer), không phải bộ chứng minh k_min.

### 45.3. Trạng thái và đồng bộ

- **ĐÃ THỰC HIỆN:** Ghi quyết định vào SPEC.md và mục 45 của NHAT_KY_GPT.md trên nhánh main.
- **ĐÃ THỰC HIỆN:** Đăng cùng nội dung quyết định lên GitHub Issue #1.
- **ĐÃ KIỂM THỬ:** Đọc lại độc lập hai tệp và xác minh Issue #1 có bình luận tương ứng.
- **CHƯA THỰC HIỆN:** Lượt này chỉ chốt mục tiêu sản phẩm/tài liệu; chưa thay đổi thuật toán hay mã nguồn.


---

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Rà soát tiến độ và xác định lỗi Windows CI)

## 46. Trạng thái kiểm thử sau tranche solver thời gian

### 46.1. CI và lỗi Windows được xác định

- Run 49530327881 trên commit 98f7b18e998c163006696a5ef250d87df0361e2d đã hoàn tất: Linux **PASS**, Windows **FAIL**.
- Linux: configure, build và CTest đều PASS.
- Windows: CMake configure PASS; compile thành công core, CLI và GUI, tạo được `PowerFile.exe`. Bước build test target thất bại vì `tests/format_tests.cpp` include `solver.hpp`, nhưng target `powerfile_format_tests` không nhận include path của Boost: MSVC báo không tìm thấy `boost/multiprecision/cpp_int.hpp`.
- Do lỗi build test target, Windows CTest bị bỏ qua. Đây là lỗi cấu hình dependency/include của test target; chưa có bằng chứng cho thấy GUI source không biên dịch.
- MSVC cũng phát ra warning C4267 ở solver.cpp do chuyển đổi size_t sang unsigned int; chưa phải lỗi build nhưng cần rà soát để loại nguy cơ mất dữ liệu.
- Run 49529867245 bị cancel; run 49531049838 hiện pending và chưa tạo job tại thời điểm kiểm tra. Không ghi nhận hai run này là Windows pass.

### 46.2. Trạng thái sản phẩm hiện tại

- **ĐÃ THỰC HIỆN:** Format v1, streaming block, Big Integer, encoder/decoder, read-back verification, GUI Win32, CLI, solver time-bounded ban đầu, thời gian tùy chỉnh 5 giây/block.
- **ĐÃ KIỂM THỬ:** Linux CI pass cho source solver (run 49530327881).
- **ĐÃ KIỂM THỬ MỘT PHẦN:** Windows đã configure và compile core/CLI/GUI, nhưng toàn job fail ở test target do thiếu Boost include propagation.
- **CHƯA KIỂM THỬ:** Windows CTest; encode→decode integration test có bật solver; benchmark block 2 MiB theo 5/10/30 giây; GUI thủ công; installer và cài đặt thực tế.
- **CHƯA HOÀN THÀNH:** Nâng chất lượng solver theo mục tiêu Beta, kiểm thử thực tế chất lượng k trong ngân sách thời gian và phát hành bản cài đặt.

### 46.3. Bước tiếp theo

1. Sửa CMake để target test nhận đúng Boost include/dependency, đồng thời kiểm tra các chuyển đổi size_t trong solver.
2. Chạy lại Linux/Windows CI và yêu cầu cả hai CTest pass.
3. Thêm encode→decode integration test với solver bật và xác nhận byte-for-byte.
4. Benchmark block 2 MiB ở 5/10/30 giây: ghi k, thời gian thực tế, số candidate, dung lượng archive và RAM.
5. Sau đó mới kiểm tra GUI trên Windows và đóng gói installer.

### 46.4. Đồng bộ

- Đã cập nhật TEST_REPORT.md, RELEASE_STATUS.md và mục 46 của NHAT_KY_GPT.md.
- Đã đăng nội dung trạng thái tương ứng lên GitHub Issue #1.
- Đã đọc lại độc lập các tài liệu và xác minh phần trạng thái mới sau khi ghi.


# BỔ SUNG NHẬT KÝ — 15-12-2026 (Sửa dependency Boost, thêm integration test solver và rà soát narrowing)

## 47. Đã sửa cấu hình include, thêm kiểm thử tích hợp và loại cảnh báo chuyển kiểu đã xác định

### 47.1. Thay đổi mã nguồn

- **ĐÃ THỰC HIỆN:** Sửa `CMakeLists.txt`: chuyển `${BOOST_INCLUDE_DIR}` thành include directory PUBLIC của `powerfile_core`. Lý do: `solver.hpp` là public header và trực tiếp include Boost.Multiprecision; mọi target phụ thuộc core (đặc biệt `powerfile_format_tests`) phải kế thừa include path này.
- **ĐÃ THỰC HIỆN:** Bổ sung integration test trong `tests/format_tests.cpp`: tạo block 2 MiB có giá trị `3^40 + 5`, chạy encoder với solver bật và ngân sách 2 giây/block, xác nhận encoder báo kết quả block, giải mã archive và so sánh byte-for-byte với nguồn.
- **ĐÃ THỰC HIỆN:** Sửa ba khai báo trong `solver.cpp` dùng kiểu `unsigned` để nhận kết quả `boost::multiprecision::msb` sang `size_t`, đúng với kiểu chỉ số/kích thước trả về và loại cảnh báo MSVC C4267 đã quan sát ở các dòng 64, 287, 288.
- Các commit:
  - CMake Boost include propagation: `d7cb5c08e680bd437c96082aaa0af1cf92829cb2`.
  - Solver-enabled encode/decode integration test: `4906f073366c99da78e1c691fdfcc4465d735558`.
  - Sửa kiểu chỉ số bit/narrowing: `fa67159452e17748bfb7c57041503e7ffd936484`.

### 47.2. Kiểm thử CI

- Workflow mới nhất tại thời điểm ghi: run `49531817063`, source commit `fa67159452e17748bfb7c57041503e7ffd936484`.
- Linux và Windows jobs đã được tạo nhưng còn QUEUED/PENDING khi kiểm tra; **CHƯA KIỂM THỬ XONG**. Không ghi nhận build hoặc CTest pass cho commit mới này.
- Run trước `49530327881` xác nhận nguyên nhân lỗi Windows là test target thiếu Boost include path; các cảnh báo C4267 tương ứng với việc nhận kết quả `msb` vào kiểu `unsigned`.
- **CHƯA XÁC NHẬN:** CMake fix đã giải quyết C1083 trên MSVC hay chưa; các cảnh báo C4267 đã biến mất hay chưa; integration test có pass trên Linux/Windows hay không.

### 47.3. Benchmark và trạng thái phát hành

- **CHƯA THỰC HIỆN:** Benchmark block 2 MiB ở 5/10/30 giây; chưa có số liệu k, elapsed thực tế, số candidate, kích thước archive và RAM.
- **CHƯA THỰC HIỆN:** Kiểm thử GUI thủ công, Inno Setup installer, cài đặt/gỡ cài đặt trên Windows sạch.
- PowerFile vẫn là development build, chưa đủ điều kiện tuyên bố Beta release hoàn chỉnh.

### 47.4. Đồng bộ

- **ĐÃ THỰC HIỆN:** Cập nhật CMake, test và solver trên nhánh `main`.
- **ĐÃ THỰC HIỆN:** Ghi mục 47 vào `NHAT_KY_GPT.md`, cập nhật `TEST_REPORT.md` và `RELEASE_STATUS.md`.
- **CHƯA XÁC MINH:** Cần đọc lại độc lập cả ba tệp sau khi ghi và kiểm tra Issue #1 có bình luận khớp nội dung mục 47.
- **BƯỚC TIẾP THEO:** Theo dõi run 49531817063; nếu Windows vẫn lỗi, đọc log mới rồi sửa đúng lỗi thực tế. Chỉ sau khi CI xanh mới chuyển sang benchmark solver 5/10/30 giây và kiểm thử GUI/installer.

