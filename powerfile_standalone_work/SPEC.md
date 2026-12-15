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


## Quyết định định dạng đã được người dùng xác nhận — 15-12-2026

Người dùng đã đồng ý toàn bộ quy ước định dạng được đề xuất trong phiên 15-12-2026. Các quyết định này thay thế những ghi chú "chưa xác nhận" tương ứng ở các phần trên:

1. **Thứ tự bit:** MSB-first khi chuyển chuỗi bit của mỗi khối thành số nguyên.
2. **Endianness:** Big-endian cho bản ghi 64 bit (gồm hai trường 32 bit: cơ số trước, số mũ sau).
3. **Header:** Có header cố định 32 byte, chứa tối thiểu magic, phiên bản định dạng, tổng số bit gốc và số lượng khối. Bố trí offset, độ rộng từng trường, giá trị magic và cách mã hóa số nguyên trong header cần được đặc tả chi tiết trước khi triển khai bộ đọc/ghi ổn định; không tự suy đoán các giá trị này.
4. **Padding:** Giữ nguyên yêu cầu dùng đơn vị 16 bit; ghép hai đơn vị 16 bit thành một giá trị đếm padding 32 bit để biểu diễn đầy đủ miền padding có thể có của một khối 2^24 bit. Không thay bằng một trường 24 bit đơn. Thứ tự hai đơn vị và vị trí lưu dãy padding trong file cần được đặc tả chi tiết trước khi triển khai.
5. **Dấu phân cách:** Bản ghi 64 bit toàn 0 chỉ xuất hiện giữa hai khối; không ghi dấu phân cách sau khối cuối.
6. **EOF:** EOF vật lý kết thúc khối cuối.
7. **Khối N=0:** Đoạn khối không có bản ghi số hạng; nhận diện vị trí khối theo số lượng khối trong header và vị trí dấu phân cách, không nhầm đoạn rỗng với EOF.

Các điểm trên đã được người dùng xác nhận về nguyên tắc. Các chi tiết bố trí byte/offset và cách tuần tự hóa metadata chưa được chốt ở mức đủ để viết parser tương thích; phải hoàn thiện chúng trong SPEC trước khi khóa định dạng và triển khai.



## 11. Đặc tả byte layout chính thức — Header, Padding, block rỗng và EOF

**Trạng thái:** Quyết định thiết kế do ChatGPT chốt theo ủy quyền rõ ràng của người dùng ngày 15-12-2026. Phần này là quy tắc chuẩn hiện hành và thay thế các mô tả còn mở hoặc mâu thuẫn ở các mục trước; các mục cũ được giữ lại để bảo toàn lịch sử.

### 11.1. Quy ước byte chung

- Header có đúng 32 byte.
- Tất cả trường số nguyên trong Header và các bản ghi đều dùng Big-endian.
- Offset trong bảng dưới đây tính từ 0, là offset byte.
- Magic gồm đúng 4 byte ASCII PWFL.
- Phiên bản định dạng hiện tại là số nguyên không dấu 16 bit có giá trị 1.
- Flags hiện tại phải bằng 0. Bộ đọc phiên bản 1 từ chối flags khác 0.
- Các byte dự phòng phải bằng 0; bộ đọc phiên bản 1 từ chối giá trị khác 0.

### 11.2. Bố trí chính xác Header 32 byte

| Offset | Độ dài | Kiểu | Nội dung |
|---:|---:|---|---|
| 0 | 4 | byte[4] | Magic ASCII PWFL |
| 4 | 2 | uint16 | Version = 1 |
| 6 | 2 | uint16 | Flags = 0 |
| 8 | 8 | uint64 | Tổng số bit gốc OriginalBitLength |
| 16 | 8 | uint64 | Số block BlockCount |
| 24 | 2 | uint16 | PaddingWordHigh |
| 26 | 2 | uint16 | PaddingWordLow |
| 28 | 4 | uint32 | Reserved = 0 |

Tổng độ dài: 4 + 2 + 2 + 8 + 8 + 2 + 2 + 4 = **32 byte**.

### 11.3. Cách lưu hai đơn vị 16 bit của Padding

Hai đơn vị 16 bit được lưu liền nhau trong Header, tại offset 24–27, đều theo Big-endian:

- Byte 24–25: 16 bit cao.
- Byte 26–27: 16 bit thấp.
- Giá trị padding đầy đủ: PaddingBits = (PaddingWordHigh << 16) | PaddingWordLow.

Padding chỉ mô tả số bit 0 được thêm vào cuối block cuối cùng để đưa block đó đủ 2^24 bit. Không có padding riêng cho các block đầy đủ ở giữa.

Gọi B = 2^24 và r = OriginalBitLength mod B:
- Nếu OriginalBitLength = 0, PaddingBits = 0.
- Nếu r = 0, PaddingBits = 0.
- Nếu r > 0, PaddingBits = B - r.

Vì vậy PaddingBits nằm trong miền 0 đến 2^24 - 1, vừa đủ chứa bằng hai đơn vị 16 bit. Bộ giải mã phải tính lại giá trị mong đợi từ OriginalBitLength và từ chối Header nếu PaddingBits không khớp; không được tin riêng trường padding mà bỏ qua kiểm tra nhất quán.

### 11.4. Xác định số block và xử lý tệp rỗng

Đặt B = 2^24 bit, L = OriginalBitLength. Số block chính xác là:

- q = L / B (phép chia nguyên)
- r = L % B
- BlockCount = q + (r != 0 ? 1 : 0)

Cách tính bằng thương và số dư tránh phép cộng L + B - 1 có thể tràn uint64. Header phiên bản 1 hỗ trợ OriginalBitLength trong miền uint64; đầu vào vượt miền này phải bị từ chối, không được wrap/truncate.

Trường hợp tệp rỗng:
- OriginalBitLength = 0.
- BlockCount = 0.
- PaddingBits = 0.
- Tệp mã hóa chỉ có Header 32 byte; không có payload, block record hoặc separator.
- Nếu BlockCount = 0 mà còn bất kỳ byte payload nào, bộ giải mã báo định dạng không hợp lệ.

Với tệp không rỗng, BlockCount phải lớn hơn 0 và đúng bằng công thức trên. Header có BlockCount hoặc PaddingBits không khớp công thức đều bị từ chối.

### 11.5. Quy tắc đọc block, block N=0, separator và EOF

Payload được đọc thành đúng BlockCount đoạn theo thứ tự:

- Mỗi bản ghi số hạng có độ dài 8 byte (64 bit), Big-endian: 4 byte đầu là uint32 cơ số x, 4 byte sau là uint32 số mũ y.
- Bản ghi 8 byte toàn 0 là separator dành riêng; không phải số hạng.
- Giữa hai block liên tiếp có đúng một separator. Với BlockCount = n > 0, toàn payload phải có đúng n-1 separator.
- Không ghi separator sau block cuối; EOF vật lý kết thúc block cuối.

Thuật toán đọc xác định ranh giới:
1. Nếu BlockCount = 0, yêu cầu EOF ngay sau Header.
2. Với từng block từ 0 đến BlockCount-2: đọc các bản ghi 8 byte cho đến khi gặp separator 8 byte toàn 0. Separator đó kết thúc block hiện tại. Nếu gặp EOF trước separator hoặc chỉ đọc được một phần bản ghi 8 byte, báo tệp bị cắt/hỏng.
3. Với block cuối: đọc các bản ghi 8 byte đến EOF. Nếu gặp separator toàn 0 ở block cuối, báo định dạng không hợp lệ vì separator cuối bị cấm.
4. Sau khi đủ BlockCount block, phải kết thúc đúng tại EOF; không chấp nhận dữ liệu thừa.

Block có N=0 được biểu diễn bằng đoạn có **0 bản ghi số hạng**:
- Nếu là block không cuối, separator xuất hiện ngay tại vị trí bắt đầu đoạn và kết thúc block rỗng đó.
- Nếu là block cuối, EOF xuất hiện ngay tại vị trí bắt đầu đoạn.
- Nếu có nhiều block rỗng liên tiếp, mỗi block không cuối vẫn được đóng bằng một separator riêng; số block đã khai báo trong Header xác định chính xác số đoạn cần đọc.
- Không suy luận EOF chỉ từ việc đoạn hiện tại không có bản ghi. Chỉ EOF vật lý mới kết thúc block cuối.

Do số hạng hợp lệ không thể mã hóa thành 64 bit toàn 0 theo quy tắc cặp chuẩn, separator không xung đột với bản ghi số hạng hợp lệ.

### 11.6. Kiểm tra hợp lệ bắt buộc của parser

Parser phiên bản 1 phải kiểm tra tối thiểu:
- Magic đúng PWFL, Version đúng 1.
- Flags và Reserved bằng 0.
- Header đủ 32 byte.
- BlockCount khớp công thức từ OriginalBitLength.
- PaddingBits khớp công thức từ OriginalBitLength.
- Có đúng BlockCount-1 separator; không có separator sau block cuối.
- Không có bản ghi 8 byte bị thiếu/truncated.
- Không có payload nếu BlockCount = 0; không có byte thừa sau block cuối.
- Mỗi block được giải mã thành số nguyên đúng miền 0 đến 2^(2^24)-1; tổng lũy thừa phải được xác minh chính xác.
- Khi giải mã block cuối, chỉ loại đúng PaddingBits bit đã thêm; tổng số bit xuất ra phải bằng OriginalBitLength.

Các lỗi trên phải làm quá trình giải mã dừng với thông báo định dạng không hợp lệ hoặc dữ liệu bị cắt; tuyệt đối không tự đoán ranh giới block, tự bỏ separator hoặc âm thầm sửa Header.


### 11.7. Giới hạn kích thước tệp, phép tính an toàn và khôi phục tệp lớn

Header phiên bản 1 dùng uint64 cho OriginalBitLength và BlockCount. OriginalBitLength được tính theo **bit**, không phải byte. Vì vậy:

- Mọi phép chuyển đổi từ kích thước byte sang bit phải dùng phép nhân có kiểm tra: chỉ tính `L = FileSizeBytes * 8` khi `FileSizeBytes <= UINT64_MAX / 8`. Nếu vượt giới hạn, từ chối trước khi tạo Header; không wrap, không cắt cụt.
- Với tệp nguồn thông thường có kích thước nguyên byte, giới hạn biểu diễn của uint64 bit là tối đa `floor((2^64 - 1) / 8) = 2^61 - 1` byte. Tệp 10 GB hoặc 10 GiB thấp hơn giới hạn này rất nhiều.
- Tính BlockCount bằng thương và số dư như mục 11.4; không dùng phép cộng có nguy cơ tràn. Trước khi cấp phát, tính offset, tăng bộ đếm hoặc tính kích thước buffer, mọi phép toán số học phải được kiểm tra tràn.
- Bộ mã hóa và giải mã phải làm việc theo luồng (streaming), từng block/buffer; không yêu cầu nạp toàn bộ tệp nguồn hoặc tệp mã hóa vào RAM. Dùng bộ đếm 64 bit cho số byte/bit đã đọc và ghi, kiểm tra mọi lần cộng dồn.
- OriginalBitLength mô tả chính xác độ dài tệp nguồn trước khi chia block. Nó không mô tả kích thước tệp .pwf sau mã hóa. Kích thước .pwf được xác định bởi Header, các bản ghi và EOF; không được dùng kích thước .pwf để suy ra độ dài tệp gốc.
- Khi giải mã, ghi nối tiếp các block theo thứ tự vào tệp đích tạm. Chỉ công bố hoàn tất sau khi đã đọc đúng BlockCount, xác minh độ dài đầu ra bằng chính xác OriginalBitLength, xử lý đúng padding cuối và hoàn tất kiểm tra dữ liệu. Không chuyển đổi độ dài sang kiểu 32 bit hoặc dùng API I/O có giới hạn 32 bit.
- Với nguồn là tệp byte-aligned, số byte mong đợi sau giải mã là `OriginalBitLength / 8`; phải xác nhận `OriginalBitLength % 8 = 0` nếu định dạng/ứng dụng chỉ nhận tệp byte. Nếu phần mềm hỗ trợ nguồn có độ dài bit không nguyên byte, phải có quy ước đóng gói byte cuối rõ ràng; không tự ý làm tròn độ dài bit.

**Ví dụ kiểm tra dung lượng:**
- 10 GB thập phân = 10,000,000,000 byte = 80,000,000,000 bit. Với block 2^24 bit: 4,768 block đầy đủ và 1 block cuối có 6,234,112 bit; tổng 4,769 block; padding cuối 10,543,104 bit.
- 10 GiB = 10,737,418,240 byte = 85,899,345,920 bit = đúng 5,120 block; padding bằng 0.

Kích thước tệp lớn không làm tràn Header trong giới hạn uint64 nói trên. Mọi đầu vào vượt giới hạn phải bị từ chối an toàn trước khi bắt đầu mã hóa.


## 12. Giao diện ứng dụng Windows — quyết định đã được người dùng xác nhận

**Trạng thái:** ĐÃ XÁC NHẬN ngày 15-12-2026. Phần này bổ sung và giải quyết mục quyết định còn mở về GUI/CLI ở mục 9.5. CLI có thể được giữ làm công cụ phụ trợ/automation, nhưng sản phẩm người dùng chính phải có giao diện cửa sổ Windows.

### 12.1. Chọn tệp và nơi lưu

- Ứng dụng phải có giao diện chọn tệp nguồn để phân rã/mã hóa.
- Khi hợp nhất/giải mã tệp PowerFile để khôi phục tệp gốc, ứng dụng **bắt buộc cho người dùng chọn nơi lưu và tên tệp đầu ra** bằng hộp thoại Save As hoặc giao diện tương đương.
- Không tự động ghi đè tệp nguồn hoặc một tệp đầu ra đang tồn tại mà không có xác nhận rõ ràng của người dùng.
- Đường dẫn đích phải được xác nhận trước khi bắt đầu ghi kết quả. Việc giải mã vẫn phải ghi vào tệp tạm, xác minh hoàn tất rồi mới công bố/đổi tên thành tệp đích theo quy tắc an toàn tại mục 11.7.
- Nếu người dùng hủy hộp thoại chọn nơi lưu, tác vụ giải mã không được bắt đầu.

### 12.2. Thanh tiến trình phân rã/mã hóa

- Khi phân rã tệp nguồn thành định dạng PowerFile, giao diện phải hiển thị thanh tiến trình riêng.
- Hiển thị tối thiểu: phần trăm hoàn thành, số block đã xử lý/tổng số block, giai đoạn hiện tại và trạng thái tác vụ.
- Khi có thể đo chính xác tiến độ theo block, phần trăm phải dựa trên số block đã hoàn tất; không hiển thị phần trăm giả tạo.
- Trong lúc solver đang xử lý một block, giao diện có thể hiển thị trạng thái/giai đoạn con và thời gian đã chạy; nếu chưa đo được tiến độ nội bộ thì dùng chỉ báo hoạt động thay vì bịa phần trăm.

### 12.3. Thanh tiến trình hợp nhất/giải mã

- Khi hợp nhất/giải mã tệp PowerFile để khôi phục tệp gốc, giao diện phải hiển thị thanh tiến trình riêng.
- Hiển thị tối thiểu: phần trăm hoàn thành, số block đã giải mã/ghi xong trên tổng số block, giai đoạn hiện tại và trạng thái tác vụ.
- Tiến độ chỉ tăng khi block đã được xác minh và ghi an toàn vào tệp tạm; chỉ báo hoàn tất sau khi kiểm tra kích thước đầu ra khớp Header và tệp đích được công bố thành công.

### 12.4. Trạng thái và lỗi

- Giao diện phải phân biệt đang chờ, đang chạy, đang xác minh, hoàn tất, người dùng đã hủy và thất bại.
- Khi có lỗi, hiển thị thông báo đủ rõ để người dùng biết tác vụ không hoàn tất; không để tệp tạm dở dang bị hiểu nhầm là tệp gốc hợp lệ.
- Tiến trình GUI không được làm treo cửa sổ; xử lý nền phải cập nhật giao diện an toàn.

### 12.5. Trạng thái quyết định

- **ĐÃ XÁC NHẬN:** Ứng dụng Windows có giao diện cửa sổ.
- **ĐÃ XÁC NHẬN:** Người dùng phải chọn nơi lưu/tên tệp khi giải mã để khôi phục tệp gốc.
- **ĐÃ XÁC NHẬN:** Có thanh tiến trình phân rã/mã hóa và thanh tiến trình hợp nhất/giải mã.
- **CHƯA CHỐT:** Ngôn ngữ hiển thị, phong cách giao diện, bố cục chi tiết và bộ công nghệ GUI. Các chi tiết này sẽ được chọn trong thiết kế triển khai, ưu tiên ứng dụng Windows standalone, dễ dùng và không yêu cầu người dùng cài công cụ phát triển.


## 13. Nguyên tắc ưu tiên tuyệt đối: bảo toàn và xác minh dữ liệu gốc

**Trạng thái:** ĐÃ XÁC NHẬN bởi người dùng ngày 15-12-2026. Đây là tiêu chí chấp nhận cao nhất cho mọi giai đoạn triển khai.

### 13.1. Phân rã/mã hóa

- Mọi byte của tệp nguồn phải được giữ nguyên trong biểu diễn PowerFile; không được bỏ byte 0 đầu/cuối, đổi thứ tự byte, làm tròn, cắt ngắn hoặc tự ý thêm dữ liệu có ý nghĩa.
- Chuyển đổi block sang Big Integer phải là phép ánh xạ một-một theo MSB-first đã chốt. Padding chỉ được thêm ở cuối block cuối và phải khớp Header.
- Bản ghi được ghi ra phải tái tạo chính xác Big Integer của block khi cộng các lũy thừa bằng số học nguyên.
- **Trước khi công bố tệp PowerFile**, encoder phải đọc lại tệp tạm, giải mã độc lập và so sánh byte-for-byte với tệp nguồn. Nếu khác dù chỉ một byte, không được công bố tệp kết quả.
- Nếu nguồn thay đổi/bị cắt trong khi đang đọc, tác vụ phải thất bại và xóa tệp tạm; không công bố một archive được tạo từ luồng đầu vào không nhất quán.

### 13.2. Hợp nhất/giải mã

- Decoder phải kiểm tra Header, Version, Flags, Reserved, OriginalBitLength, BlockCount, Padding, ranh giới block, separator, bản ghi, miền giá trị và tổng Big Integer chính xác.
- Phải xác minh các bit padding ở cuối block cuối đều bằng 0 trước khi bỏ chúng.
- Chỉ ghi vào tệp tạm trong thư mục đích; không ghi trực tiếp lên tệp đích.
- Chỉ công bố tệp khôi phục sau khi toàn bộ block đã giải mã hợp lệ và kích thước đầu ra đúng chính xác OriginalBitLength/8 đối với tệp byte-aligned.
- Tệp đích đã tồn tại không được tự động ghi đè. Người dùng phải chọn tên khác; thao tác hủy Save As thì không bắt đầu giải mã.
- Nếu bất kỳ kiểm tra nào thất bại, tác vụ phải báo lỗi và không để lại tệp đầu ra dở dang có thể bị hiểu nhầm là tệp hợp lệ.

### 13.3. Độ chính xác khôi phục và tối ưu số hạng là hai tiêu chí độc lập

- **Độ chính xác khôi phục:** bắt buộc tuyệt đối. Một nghiệm có nhiều số hạng nhưng tổng chính xác vẫn được ưu tiên hơn một nghiệm ngắn hơn nhưng sai.
- **Tối ưu số hạng k:** mục tiêu thuật toán riêng. Chỉ gắn nhãn OPTIMAL_PROVEN khi có chứng minh; nếu chưa có thì ghi BEST_FOUND/INCOMPLETE.
- Heuristic, logarit, SIMD, GPU, đa luồng và mọi tối ưu hiệu năng không được phép làm thay đổi kết quả số nguyên hoặc loại nhầm dữ liệu.

### 13.4. Giới hạn xác thực archive của định dạng v1

- Header v1 hiện không có trường checksum/hash; trường Reserved phải bằng 0 và không được tự ý dùng để nhét checksum.
- Encoder có thể tự xác minh archive mới tạo bằng cách giải mã lại và so sánh với nguồn trước khi công bố.
- Khi archive đã được lưu trữ rồi bị thay đổi độc lập, decoder v1 có thể phát hiện lỗi cấu trúc, lỗi số học, sai padding hoặc sai kích thước; nhưng không thể chứng minh archive đó vẫn là bản gốc nếu thay đổi tạo thành một archive khác vẫn hợp lệ.
- Muốn phát hiện chắc chắn mọi thay đổi dữ liệu sau khi phát hành cần có checksum/hash được đặc tả chính thức trong một phiên bản định dạng tương thích mới hoặc một manifest/sidecar được quản lý cùng archive. Không được tự ý thay đổi Header v1 để thêm checksum.

### 13.5. Trạng thái xác nhận

- **ĐÃ XÁC NHẬN:** Ưu tiên số một là dữ liệu khôi phục chính xác từng byte.
- **ĐÃ XÁC NHẬN:** Phân rã/hợp nhất không được làm mất hoặc thay đổi dữ liệu gốc.
- **ĐÃ XÁC NHẬN:** Khi không thể xác minh, phải dừng và báo lỗi, không công bố đầu ra không hợp lệ.


## 14. Thuật toán tìm k tối ưu — trái tim của PowerFile

**Trạng thái:** NGUYÊN TẮC CỐT LÕI được người dùng yêu cầu bổ sung ngày 15-12-2026. Mục này làm rõ thứ tự ưu tiên kiến trúc và tiêu chí phát triển; không tuyên bố solver tổng quát đã được triển khai.

### 14.1. Vai trò trung tâm

- Thuật toán tìm số hạng tối ưu (k_{\min}) là **trái tim của PowerFile**, là năng lực thuật toán trung tâm tạo nên mục đích và giá trị của phần mềm.
- Mục tiêu chính của PowerFile không chỉ là chuyển đổi định dạng hoặc khôi phục dữ liệu, mà là tìm biểu diễn chính xác mỗi block bằng tổng số lũy thừa với số lượng số hạng ít nhất có thể, theo miền (x,y) đã quy định tại mục 4.
- Mọi thành phần khác — giao diện, đọc/ghi tệp, định dạng archive, mã hóa/giải mã, quản lý bộ nhớ, đa luồng, SIMD, logging và đóng gói — phải hỗ trợ, bảo vệ hoặc khai thác kết quả của solver; không được làm sai lệch mục tiêu toán học này.
- Khi phải lựa chọn thứ tự đầu tư phát triển, solver tìm (k_{\min}) là ưu tiên nghiên cứu và phát triển chiến lược số một. Các phần I/O và khôi phục dữ liệu vẫn là điều kiện an toàn bắt buộc để sản phẩm sử dụng được, nhưng không thay thế solver và không được xem binary fallback là thành tựu tối ưu nén.

### 14.2. Tiêu chí kết quả không được đánh đồng

Mỗi block phải báo cáo rõ một trong các trạng thái:
- `OPTIMAL_PROVEN`: đã tìm thấy biểu diễn chính xác với (k=k_{\min}), đồng thời có chứng minh/kiểm tra đầy đủ rằng không tồn tại biểu diễn hợp lệ với ít hơn (k) số hạng.
- `BEST_FOUND`: đã tìm thấy biểu diễn chính xác có (k) số hạng tốt nhất hiện biết trong ngân sách tìm kiếm, nhưng chưa chứng minh không có nghiệm ngắn hơn.
- `INCOMPLETE`: chưa hoàn tất việc tìm kiếm/chứng minh; nếu có incumbent thì phải báo riêng số hạng và xác minh chính xác của incumbent.
- Không được gắn nhãn tối ưu dựa trên greedy, heuristic, logarit, beam search hoặc việc không tìm thấy nghiệm tốt hơn trong một khoảng thời gian hữu hạn.
- Mọi nghiệm được trả về, kể cả BEST_FOUND, phải được xác minh bằng số học nguyên chính xác: tổng các (x_i^{y_i}) đúng bằng (N), từng cặp thuộc miền hợp lệ và không có số hạng 0.

### 14.3. Kiến trúc solver và nguyên tắc chứng minh

- Tách solver thành module độc lập với GUI và I/O; định nghĩa giao diện đầu vào (N), miền cơ số/số mũ, ngân sách tài nguyên, trạng thái hủy và đầu ra gồm nghiệm, trạng thái chứng minh, thống kê và proof ledger.
- Duy trì nghiệm tốt nhất hiện có (incumbent/BEST_K) trong suốt quá trình; nghiệm mới chỉ thay incumbent khi có ít số hạng hơn và vẫn được xác minh chính xác.
- Tổ chức tìm kiếm theo thứ tự (k) tăng dần hoặc dùng phương pháp tương đương có chứng minh; phải xử lý các trường hợp (k=1), (k=2) và (k\ge3), không dừng ở dạng một lũy thừa cộng một lũy thừa hoặc binary fallback.
- Nghiên cứu và kết hợp sinh ứng viên lũy thừa, logarithmic estimates, integer roots, multi-candidate greedy, backtracking, Meet-in-the-Middle, Branch and Bound, local improvement và song song hóa. Đây là các kỹ thuật tìm kiếm/định hướng; riêng heuristic không được dùng làm căn cứ cắt tỉa không chứng minh.
- Mọi phép cắt tỉa để chứng minh tối ưu phải dựa trên cận toán học hợp lệ, kiểm tra bằng số học chính xác hoặc lập luận đầy đủ; không loại nhánh chỉ vì điểm heuristic thấp.
- Proof ledger phải ghi nhận miền đã xét, các nhánh đã loại, cận dùng để loại, căn cứ chứng minh và trạng thái hoàn tất. Chỉ công bố OPTIMAL_PROVEN khi ledger và quy trình tìm kiếm chứng minh bao phủ đầy đủ mọi khả năng có ít hơn (k) số hạng.
- Logarit và floating point chỉ được dùng để xếp hạng hoặc ước lượng ứng viên. Trước khi chấp nhận, loại bỏ hoặc cắt nhánh, phải hiệu chỉnh bằng căn nguyên/lũy thừa giới hạn và phép toán Big Integer chính xác.

### 14.4. Hiệu quả nén và báo cáo

- Vì mỗi số hạng tương ứng một bản ghi 64 bit, giảm (k) trực tiếp giảm số bản ghi payload của block. Solver cần báo cáo ít nhất (k), số byte record, thời gian tìm kiếm, số ứng viên/nhánh đã xét và trạng thái chứng minh.
- Benchmark phải so sánh số hạng và thời gian giữa baseline (ví dụ binary decomposition), greedy, LAG và các solver cải tiến trên cùng bộ dữ liệu. Không chỉ báo tốc độ mà bỏ qua chất lượng (k).
- Không hy sinh tính chính xác khôi phục để giảm (k). Độ chính xác dữ liệu là điều kiện bắt buộc; tối ưu (k) là mục tiêu toán học trung tâm trong miền các biểu diễn chính xác.
- Nếu solver chưa thể chứng minh tối ưu cho block đầy đủ (2^{24}) bit trong thực tế, phần mềm phải công khai giới hạn và trạng thái BEST_FOUND/INCOMPLETE; không quảng cáo là đã nén tối ưu.

### 14.5. Trạng thái triển khai

- **ĐÃ XÁC NHẬN VỀ ĐỊNH HƯỚNG:** Thuật toán tìm (k) tối ưu là trái tim của PowerFile.
- **CHƯA HOÀN THÀNH:** Solver tổng quát chứng minh (k_{\min}) cho mọi block.
- **KHÔNG ĐƯỢC ĐÁNH ĐỒNG:** Binary fallback hiện tại bảo toàn dữ liệu chính xác nhưng không bảo đảm (k) tối thiểu.
- Các thuật toán/kiến trúc liệt kê tại mục này là yêu cầu nghiên cứu và thiết kế; không được ghi thành ĐÃ THỰC HIỆN hoặc ĐÃ KIỂM THỬ khi chưa có mã nguồn, chứng minh và kết quả test tương ứng.


## 15. Tối ưu hóa solver theo ngân sách thời gian (Anytime Optimization)

**Trạng thái:** ĐỊNH HƯỚNG ĐÃ ĐƯỢC NGƯỜI DÙNG XÁC NHẬN ngày 15-12-2026. Đây là yêu cầu về hành vi tìm kiếm và giao diện; chưa có nghĩa solver đã được triển khai hoặc benchmark.

### 15.1. Nguyên tắc thời gian

- Chế độ tìm kiếm k có thời gian mặc định **5 giây cho mỗi block**.
- Người dùng có thể tùy chỉnh ngân sách thời gian (ví dụ 5 giây, 10 giây, 30 giây hoặc giá trị khác). Phạm vi và đơn vị lựa chọn cụ thể sẽ được chốt trong thiết kế giao diện.
- Không bắt buộc chờ đến khi chứng minh được k_min. Khi hết ngân sách, solver phải trả về nghiệm chính xác tốt nhất đã tìm được (nếu có), cùng trạng thái chứng minh tương ứng.
- Nếu chứng minh được OPTIMAL_PROVEN trước khi hết thời gian, solver có thể dừng sớm.
- Mặc định 5 giây là ngân sách tìm kiếm, không phải cam kết rằng mọi block đều tìm được nghiệm hoặc đạt chất lượng k cụ thể trong 5 giây.

### 15.2. Tìm kiếm kiểu Anytime

- Solver phải hướng tới mô hình anytime: tạo nghiệm hợp lệ ban đầu nhanh, sau đó tiếp tục cải thiện incumbent/BEST_K trong suốt thời gian còn lại.
- Có thể phối hợp greedy, multi-candidate greedy/LAG, candidate ranking, local improvement, backtracking, Meet-in-the-Middle, Branch and Bound và các chiến lược hợp lệ khác.
- Các chiến lược được điều phối theo hiệu quả thực nghiệm; không mặc định một thuật toán duy nhất luôn tốt nhất cho mọi block.
- Khi người dùng tăng ngân sách thời gian, thiết kế nên cho phép tiếp tục từ incumbent và trạng thái tìm kiếm/checkpoint đã lưu thay vì bỏ kết quả trước và bắt đầu lại, nếu chi phí lưu/khôi phục trạng thái hợp lý.
- Thời gian tăng thường tạo thêm cơ hội tìm được k nhỏ hơn hoặc hoàn tất chứng minh, nhưng không bảo đảm nghiệm sẽ cải thiện đơn điệu ở từng khoảng thời gian, không bảo đảm tỷ lệ cải thiện cố định và không bảo đảm đạt k_min.

### 15.3. Dừng và báo cáo kết quả

- Khi hết thời gian, dừng tìm kiếm có kiểm soát, bảo toàn incumbent đã xác minh; không làm gián đoạn thao tác ghi archive theo cách tạo đầu ra hỏng.
- Báo cáo tối thiểu: ngân sách thời gian yêu cầu, thời gian thực tế, k tốt nhất tìm được, số byte payload tương ứng, số ứng viên/nhánh đã xét và trạng thái OPTIMAL_PROVEN/BEST_FOUND/INCOMPLETE.
- Hết thời gian mà chưa chứng minh tối ưu thì phải báo BEST_FOUND (nếu có nghiệm hợp lệ) hoặc INCOMPLETE; tuyệt đối không đổi nhãn thành k_min.
- Mọi nghiệm vẫn phải được xác minh bằng Big Integer chính xác. Giới hạn thời gian không được làm giảm tính chính xác hay khả năng khôi phục dữ liệu.

### 15.4. Giao diện

- Giao diện tìm kiếm k phải cho phép người dùng tùy chỉnh ngân sách thời gian.
- Giá trị mặc định khi mở phần mềm là **5 giây**.
- Giao diện phải hiển thị thời gian tìm kiếm và trạng thái/nghiệm tốt nhất hiện tại; không hiển thị phần trăm tiến độ giả nếu không đo được tiến độ tìm kiếm có ý nghĩa.

### 15.5. Trạng thái triển khai

- **ĐÃ XÁC NHẬN VỀ YÊU CẦU:** Tìm kiếm tối ưu theo thời gian; mặc định 5 giây; người dùng có thể tùy chỉnh.
- **CHƯA THỰC HIỆN:** Chưa xây dựng bộ điều phối anytime, checkpoint/resume, bộ chọn thời gian trên GUI hoặc cơ chế dừng thời gian.
- **CHƯA KIỂM THỬ:** Chưa benchmark chất lượng k theo các ngân sách 5/10/30 giây trên dữ liệu thực tế.


### 15.6. Cập nhật triển khai solver ban đầu — 15-12-2026

Đã tích hợp tranche solver thời gian giới hạn đầu tiên vào source:
- Tệp mới: src/solver.hpp và src/solver.cpp.
- Solver tạo danh sách cơ số ứng viên theo các lớp; logarithm chỉ xếp thứ tự/đề xuất ứng viên. Mỗi lũy thừa được kiểm tra bằng phép toán Big Integer chính xác.
- Dùng multi-candidate beam nhỏ để giữ nhiều phần dư/nhánh có triển vọng; duy trì incumbent và số hạng tốt nhất.
- Ngân sách thời gian được áp dụng riêng cho từng block; mặc định 5 giây. GUI Windows có trường nhập số giây/block; CLI có tham số tùy chọn.
- Khi hết thời gian, phần dư chưa phân rã được ghi bằng khai triển nhị phân chính xác. Vì vậy solver tìm kiếm không được phép làm mất khả năng round-trip.
- Trạng thái OPTIMAL_PROVEN hiện chỉ được xác nhận cho trường hợp k=0 hoặc k=1 có biểu diễn chính xác đã tìm thấy. Những trường hợp khác báo BEST_FOUND; chưa có chứng minh tổng quát cho k=2 hoặc k>=3.
- Đây là solver heuristic ban đầu, không phải lời giải hoàn chỉnh của bài toán k_min. Cần tiếp tục cải thiện candidate engine, beam/backtracking, local improvement, MITM, proof ledger và các chứng minh/cận hợp lệ.
- **CHƯA KIỂM THỬ ĐẦY ĐỦ:** Chờ CI mới nhất sau khi tích hợp solver; cần benchmark block 2^24 bit với ngân sách 5/10/30 giây và đo k, thời gian, RAM, kích thước archive.


## 16. QUYẾT ĐỊNH ƯU TIÊN CHO BẢN BETA — TỐI ƯU k THEO NGÂN SÁCH THỜI GIAN

**Quyết định người dùng xác nhận ngày 15-12-2026:** Mục tiêu sản phẩm của bản Beta KHÔNG phải tìm hoặc chứng minh (k_{\min}). Mục tiêu là tìm được nghiệm có số hạng (k) tốt nhất có thể, nhanh nhất có thể, trong ngân sách thời gian tìm kiếm do người dùng cho phép.

Các quy tắc sản phẩm áp dụng cho Beta:

1. Solver phải ưu tiên tìm một nghiệm chính xác hợp lệ thật nhanh, sau đó tiếp tục cải thiện nghiệm và giảm (k) trong thời gian còn lại (Anytime Optimization).
2. Thời gian mặc định hiện tại là 5 giây cho mỗi block; người dùng được quyền thay đổi. Thời gian là ngân sách tìm kiếm, không phải cam kết chất lượng nghiệm.
3. Khi hết ngân sách, trả về nghiệm có (k) nhỏ nhất mà solver đã tìm thấy và xác minh chính xác trong lượt tìm kiếm đó. Không kéo dài vô hạn chỉ để chứng minh không tồn tại nghiệm tốt hơn.
4. Mọi nghiệm được chấp nhận vẫn phải thỏa mãn đẳng thức tổng lũy thừa bằng chính xác (N), được xác minh bằng số học nguyên chính xác. Nếu solver chưa có nghiệm tốt hơn, phải có phương án dự phòng khôi phục chính xác.
5. Thời gian dài hơn tạo thêm cơ hội khám phá và cải thiện (k), nhưng không bảo đảm (k) luôn giảm, không bảo đảm tìm ra (k_{\min}), và không được tuyên bố tối ưu toàn cục nếu chưa có chứng minh.
6. Chỉ số đánh giá chính của Beta là chất lượng nghiệm thực tế (k) đạt được trong ngân sách thời gian, cùng thời gian thực thi, độ ổn định và khả năng khôi phục dữ liệu chính xác.
7. (k_{\min}) vẫn có thể được dùng làm mốc tham chiếu toán học/nghiên cứu hoặc cho các trường hợp có thể chứng minh nhanh; nó KHÔNG phải mục tiêu bắt buộc, tiêu chí chặn phát hành hay thước đo thành công của Beta.

**Quan hệ với các phần đặc tả trước:** Những đoạn trước đây mô tả việc chứng minh (k_{\min}) là “mục tiêu ưu tiên số một”, “trái tim” hoặc điều kiện thành công của sản phẩm được hiểu lại theo quyết định này. Đối với Beta, trái tim của PowerFile là bộ tối ưu (k) theo thời gian (time-bounded anytime optimizer), không phải bộ chứng minh (k_{\min}). Không xóa lịch sử các quyết định cũ; mục 16 này là quyết định ưu tiên mới nhất và có hiệu lực đối với mục tiêu Beta.
