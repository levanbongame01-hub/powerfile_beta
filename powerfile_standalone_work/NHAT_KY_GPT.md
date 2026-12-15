

# BỔ SUNG NHẬT KÝ — 15-12-2026 (Windows build đã qua, CTest phát hiện crash runtime)

## 49. Sửa được lỗi Boost build; Windows test executable bị Segmentation Fault

### 49.1. CI mới nhất

- Workflow run: `49532486304`; workflow head commit: `d650e17a3025d2e7969797e9d449f8f663af69df`, bao gồm source tranche tại `fa67159452e17748bfb7c57041503e7ffd936484` cùng các commit tài liệu.
- **ĐÃ KIỂM THỬ — Linux:** Configure, Build và CTest PASS.
- **ĐÃ KIỂM THỬ — Windows build:** Boost headers cài đặt thành công; CMake Configure PASS; biên dịch thành công thư viện core, CLI, Win32 GUI (`PowerFile.exe`) và `powerfile_format_tests.exe`.
- **ĐÃ XÁC NHẬN:** Lỗi trước đó do test target không nhận Boost include path đã được khắc phục trong run này.
- **FAIL — Windows CTest:** `powerfile_format_tests` bị `SegFault` sau khoảng 0.01 giây. Log không có stack trace và không chỉ rõ câu lệnh gây crash.

### 49.2. Phạm vi điều tra hiện tại

- Đọc lại `tests/format_tests.cpp`: chương trình chạy hai kiểm tra trực tiếp `optimize_block` trước khi tạo thư mục tạm và chạy các fixture format/round-trip.
- Vì vậy, hai kiểm tra solver đầu file là mục tiêu cô lập đầu tiên; **chưa có bằng chứng** xác nhận chính xác kiểm tra nào hoặc hàm nào gây crash.
- Không được kết luận lỗi là do solver chỉ dựa trên vị trí của các test trong source. Cần thêm stage marker có flush, tách test độc lập hoặc lấy Windows stack trace để xác định.
- Không được bỏ qua/vô hiệu hóa test chỉ để làm CI xanh.

### 49.3. Trạng thái phần mềm

- **ĐÃ KIỂM THỬ:** Linux CI pass; Windows build của core/CLI/GUI/tests pass.
- **CHƯA KIỂM THỬ PASS:** Windows CTest; solver-enabled integration test trên Windows chưa thể được coi là pass vì test process crash.
- **CHƯA THỰC HIỆN:** Benchmark solver block 2 MiB tại 5/10/30 giây; kiểm thử GUI thủ công; kiểm thử installer và cài/gỡ trên Windows sạch.
- PowerFile vẫn là development build, chưa đủ điều kiện công bố Beta hoàn chỉnh.

### 49.4. Bước tiếp theo

1. Tách test solver, format và solver-enabled integration thành các test case/CTest target riêng hoặc thêm marker có flush để xác định stage crash.
2. Chạy lại Windows CI và lấy diagnostic/stack trace; sửa nguyên nhân thực tế, không né test.
3. Yêu cầu Linux và Windows CTest cùng PASS trước khi benchmark 5/10/30 giây.
4. Tiếp tục GUI thủ công và installer sau khi test runtime ổn định.

### 49.5. Đồng bộ

- **ĐÃ THỰC HIỆN:** Cập nhật mục 49 vào nhật ký, TEST_REPORT.md và RELEASE_STATUS.md.
- **ĐÃ THỰC HIỆN:** Đăng nội dung mục 49 lên GitHub Issue #1.
- **CHƯA KIỂM THỬ XONG:** Cần đọc lại độc lập cả ba tệp và xác minh bình luận Issue sau khi ghi.

## 50. Ghi nhận hạng mục tối ưu thích ứng theo cấp phần cứng sau khi hoàn thành Beta

**Yêu cầu người dùng xác nhận ngày 15-12-2026:** Sau khi bản Beta PowerFile hoàn thành, tiếp tục một giai đoạn tối ưu riêng để phần mềm tự thích ứng thuật toán và cấu hình theo năng lực phần cứng thực tế của máy người dùng.

### 50.1. Phạm vi dự kiến sau Beta

- Khảo sát và nhận diện năng lực CPU: kiến trúc, số lõi/luồng và tập lệnh phần cứng có thể sử dụng an toàn.
- Khảo sát RAM khả dụng và đặt giới hạn bộ nhớ cho solver, beam width, số ứng viên, cache và tác vụ song song.
- Nghiên cứu lựa chọn chiến lược/thuật toán theo năng lực thiết bị; cân nhắc chế độ máy cấu hình thấp, trung bình và cao hoặc bộ điều chỉnh tự động chi tiết hơn.
- Nghiên cứu đa luồng theo block, cân bằng tải, pipeline đọc/tính toán/ghi, SIMD và các đường mã chuyên biệt CPU khi benchmark chứng minh có lợi.
- Có cơ chế dự phòng tương thích và giới hạn tài nguyên để không làm máy mất ổn định; không mặc định sử dụng 100% CPU/RAM.
- Cho phép người dùng chọn tự động hoặc cấu hình thủ công nếu thiết kế sản phẩm phù hợp.

### 50.2. Nguyên tắc bắt buộc

- Đây là **hạng mục sau Beta**, không mở rộng phạm vi hoặc trở thành điều kiện chặn hoàn thành Beta hiện tại.
- Không triển khai hoặc thay đổi kiến trúc trong lượt này; chỉ ghi nhận yêu cầu vào lộ trình.
- Mọi điều chỉnh phần cứng phải giữ nguyên tính chính xác Big Integer, xác minh tổng lũy thừa và round-trip từng byte.
- Không giả định máy nhiều lõi/RAM lớn luôn chạy nhanh hơn; phải benchmark trên phần cứng thực tế và chỉ giữ tối ưu có lợi ích đo được.
- Thời gian tìm kiếm do người dùng chọn vẫn phải được tôn trọng; cơ chế thích ứng không được âm thầm kéo dài ngân sách hoặc làm mất nghiệm incumbent đã xác minh.
- Chỉ công bố tính năng thích ứng là đã thực hiện/kiểm thử sau khi có mã nguồn, kiểm thử tương thích và số liệu benchmark.

### 50.3. Trạng thái

- **ĐÃ XÁC NHẬN — ĐỊNH HƯỚNG:** Thực hiện tối ưu thích ứng theo cấp phần cứng sau khi Beta hoàn thành.
- **ĐỀ XUẤT CHO GIAI ĐOẠN SAU BETA:** CPU/RAM detection, tự chọn cấu hình solver, điều phối luồng, SIMD/pipeline và benchmark theo thiết bị.
- **CHƯA THỰC HIỆN / CHƯA KIỂM THỬ:** Toàn bộ hạng mục kỹ thuật tại mục 50; chưa được coi là tính năng hiện có.
## 51. Kiểm tra lại trạng thái phần mềm và cô lập crash Windows tại fixture tệp rỗng

### 51.1. Kết quả CI đã xác nhận

- Workflow run `49537084112` (commit `dc610e5429ab104e6b35427444bcd2a3a4866747`): Linux Configure/Build/CTest PASS; Windows Configure và Build Core/CLI/GUI/test executable PASS; Windows CTest FAIL.
- Stage marker của Windows CTest xác nhận hai kiểm tra solver (`3^40` và `3^40 + 5`) đều chạy qua.
- Test tiến vào fixture định dạng đầu tiên `fixture 0` (tệp rỗng), rồi process bị SegFault. Chưa có marker bên trong fixture ở run này nên chưa xác định câu lệnh gây crash; không quy kết cho encode/decode/solver khi chưa có bằng chứng.

### 51.2. Thay đổi điều tra đã đẩy lên main

- Commit `16b5ece31669aab665c31d15178ea70790b7306b`.
- Helper test `write_bytes` chỉ gọi `ostream::write` khi vector không rỗng. Đây là biện pháp phòng vệ cho trường hợp `data()` trả con trỏ rỗng khi kích thước ghi bằng 0; chưa phải nguyên nhân đã chứng minh.
- Thêm marker sau từng bước ghi nguồn, encode, decode và so sánh của mỗi fixture để xác định điểm dừng nếu crash còn xảy ra.
- Không thay đổi thuật toán Core/Solver trong commit điều tra này; không vô hiệu hóa hay bỏ qua test.

### 51.3. CI mới nhất tại thời điểm ghi nhận

- Workflow run `49538455799`, commit `16b5ece31669aab665c31d15178ea70790b7306b`.
- Linux: PASS — Configure, Build và CTest hoàn tất thành công.
- Windows: đang chạy bước cài Boost; Configure/Build/CTest chưa có kết quả tại thời điểm ghi nhận.
- Thay đổi helper test chưa được xác nhận sửa crash Windows; phải chờ Windows CTest và đọc marker mới trước khi kết luận.

### 51.4. Đánh giá tình trạng phần mềm

- ĐÃ KIỂM THỬ: Linux CI pass; Windows compile Core/CLI/GUI/tests pass ở run trước; Windows solver unit checks pass ở run trước.
- CHƯA ĐẠT: Windows CTest chưa pass; chưa chứng minh toàn bộ round-trip fixtures chạy ổn định trên Windows.
- CHƯA KIỂM THỬ: Benchmark solver 5/10/30 giây, GUI thủ công, installer/cài đặt/gỡ cài đặt trên máy Windows sạch.
- KẾT LUẬN: PowerFile đang ở trạng thái development build; chưa đủ bằng chứng để gọi là hoạt động ổn định hoàn toàn hoặc phát hành Beta.

### 51.5. Đồng bộ

- Ghi nhận kết quả và commit điều tra vào TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1.
- Sau khi run `49538455799` hoàn tất, cập nhật kết quả Windows dựa trên log và marker thực tế; không giữ trạng thái pending nếu đã có kết quả cuối.


## 52. Bổ sung chẩn đoán bên trong encode/decode cho Windows empty-file SegFault — 15-12-2026

### 52.1. Bằng chứng mới từ workflow 49539026045

- Windows Configure và Build thành công; test executable được biên dịch.
- Hai solver unit checks đều qua.
- Fixture 0 (tệp rỗng) ghi nguồn thành công, nhưng không xuất hiện marker sau lời gọi `encode_file()`.
- Vì vậy crash xảy ra trong lời gọi `encode_file()` hoặc trong lời gọi lồng bên trong nó; chưa đủ bằng chứng để chỉ đích danh TempOutput, MoveFileW, decode_file hay filesystem.
- Giả thuyết trước đó chỉ dựa trên marker fixture là chưa đủ chính xác; không được kết luận nguyên nhân cụ thể khi chưa có checkpoint nội bộ.

### 52.2. Chẩn đoán đã thêm lên main

- `src/core.hpp`: thêm callback chẩn đoán tùy chọn trong `Options`; mặc định rỗng, không phát sinh log trong ứng dụng bình thường.
- `src/core.cpp`: thêm checkpoint tùy chọn quanh xác thực đường dẫn, đọc kích thước, mở stream, tạo tệp tạm, ghi Header, cấp phát buffer, kiểm tra EOF, seal archive, gọi decode nội bộ, so sánh byte và publish; nhánh decode tệp rỗng cũng có checkpoint.
- `tests/format_tests.cpp`: chỉ fixture 0 bật callback và in checkpoint ra stderr.
- Các commit đã đẩy:
  - core.cpp: `7ad4e20374f4c413b44ee0cc849637403bf709cc`
  - core.hpp: `01d7bdca27a08fd5b7dcd160d825c59f4d3151ec`
  - format_tests.cpp: `d74edf268fce963903ca9eee3ea77507f04062e5`
- Đây là instrumentation chẩn đoán, **không phải bản sửa lỗi đã xác nhận**.

### 52.3. Trạng thái kiểm thử và bước tiếp theo

- **ĐÃ THỰC HIỆN:** Bổ sung callback chẩn đoán không hoạt động khi không được cấu hình.
- **CHƯA KIỂM THỬ:** Windows CI sau các commit instrumentation; chưa có kết quả checkpoint nội bộ mới.
- **CHƯA XÁC ĐỊNH:** Câu lệnh gây SegFault chính xác.
- Chờ workflow mới, đọc marker DIAG cuối cùng. Từ marker cuối sẽ tách riêng thao tác tiếp theo và chỉ sửa khi đã xác định được vị trí lỗi.
- Không bỏ test, không đổi expected result và không công bố Beta khi Windows CTest chưa PASS.

### 52.4. Đồng bộ

- Nội dung mục 52 phải được đồng bộ với TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1.
- Sau khi ghi, xác minh độc lập cả ba tệp và comment Issue.

## 53. Sửa nguyên nhân có khả năng cao gây Windows SegFault trong đối chiếu round-trip — 15-12-2026

### 53.1. Bằng chứng và phân tích nguyên nhân

- Workflow `49540272776` cho thấy Windows CTest chạy qua cả hai solver unit checks, fixture 0 ghi file nguồn thành công, và `encode_file()` đi qua checkpoint `encode: internal decode returned` trước khi process SegFault.
- Trong `files_equal()`, mã cũ khai báo hai biến cục bộ `std::array<char,1024*1024> x{}, y{}`. Hai mảng chiếm tổng cộng 2 MiB stack ngay khi vào hàm.
- Đây là nguyên nhân phù hợp với vị trí crash và khác biệt nền tảng: stack mặc định của thread Windows có thể nhỏ hơn 2 MiB, trong khi Linux CI có stack lớn hơn. Vì vậy stack overflow khi vào `files_equal()` là chẩn đoán có cơ sở mạnh.
- Trước khi CI mới xác nhận, cần ghi nhận đây là **nguyên nhân được xác định từ mã nguồn và dấu vết**, chưa phải kết quả đã kiểm thử thành công trên Windows.

### 53.2. Bản sửa đã đẩy lên main

- Commit: `a3382e2945ede391e8a19b4c11c65d8964c52531`.
- Chuyển hai bộ đệm đối chiếu 1 MiB từ `std::array` cục bộ trên stack sang `std::vector<char>` cấp phát trên heap.
- Giữ nguyên kích thước buffer, vòng lặp đọc, kiểm tra số byte đọc, so sánh từng byte, kiểm tra EOF và xử lý hủy tác vụ.
- Không bỏ bước xác minh round-trip; không thay đổi định dạng file hoặc thuật toán solver.
- Bộ test fixture tệp rỗng hiện có sẽ đi qua đúng đường code này và là regression test trực tiếp cho lỗi stack overflow.

### 53.3. Trạng thái

- **ĐÃ THỰC HIỆN:** Sửa cấp phát bộ đệm của `files_equal()` và đẩy commit lên `main`.
- **CHƯA KIỂM THỬ:** Chưa có kết quả CI sau commit `a3382e2`; chưa được tuyên bố Windows SegFault đã hết.
- **CHỜ XÁC NHẬN:** Windows và Linux Configure/Build/CTest phải hoàn tất PASS.
- Nếu Windows vẫn lỗi, tiếp tục dùng callback DIAG hiện có để khoanh vùng checkpoint kế tiếp; không coi giả thuyết stack overflow là kết luận cuối cùng khi chưa có CI.

### 53.4. Đồng bộ nhật ký

- Ghi cùng nội dung kỹ thuật vào `TEST_REPORT.md`, `RELEASE_STATUS.md` và GitHub Issue #1.
- Sau khi cập nhật, đọc lại độc lập các tệp và bình luận Issue để xác nhận đồng bộ.
- PowerFile vẫn ở trạng thái development build cho đến khi toàn bộ kiểm thử và các cổng phát hành còn lại hoàn tất.
 
## 54. Xác nhận sửa Windows SegFault và mở điều tra thời gian CTest — 15-12-2026

### 54.1. Kết quả workflow sau bản sửa

- Workflow run: `49541737641`, run number 82, head SHA `53249fe280090886c9e9c6803a2c52918a98a666`.
- **ĐÃ KIỂM THỬ — Windows:** Configure PASS; build Core, CLI, Win32 GUI và test executable PASS; CTest PASS. `powerfile_format_tests` hoàn tất trong 189.45 giây; 100% tests passed.
- **ĐÃ KIỂM THỬ — Linux:** Configure PASS; Build PASS; CTest PASS. `powerfile_format_tests` hoàn tất trong 0.24 giây; 100% tests passed.
- Đây là xác nhận CI đầu tiên cho bản sửa heap buffer ở `files_equal()`; lỗi Windows SegFault trước đó không còn tái hiện trong workflow này.
- Workflow: https://github.com/levanbongame01-hub/powerfile_beta/actions/runs/49541737641

### 54.2. Vấn đề hiệu năng cần điều tra tiếp

- **ĐÃ QUAN SÁT:** Thời gian CTest Windows 189.45 giây cao hơn nhiều so với Linux 0.24 giây trong cùng workflow.
- Test hiện có fixture dữ liệu ngẫu nhiên 131,071 byte, ngoài các fixture 2 MiB và solver integration. CTest đang dùng `--output-on-failure`, do đó log thành công không hiển thị marker STAGE/DIAG bên trong test; chưa biết fixture hoặc giai đoạn nào chiếm phần lớn 189 giây.
- Chưa kết luận đây là lỗi hiệu năng của encoder/decoder hay khác biệt môi trường runner. Cần đo thời gian từng fixture và từng pha encode/decode/round-trip trên Windows trước khi tối ưu.
- Không giảm/xóa fixture lớn chỉ để làm CI nhanh khi chưa đánh giá mất độ bao phủ kiểm thử.

### 54.3. Trạng thái

- **ĐÃ KIỂM THỬ:** Windows và Linux Configure/Build/CTest đều PASS trên workflow 82.
- **ĐÃ THỰC HIỆN:** Bản sửa chuyển hai buffer đối chiếu 1 MiB từ stack sang heap đã được xác nhận qua CI.
- **CHƯA KIỂM THỬ:** Benchmark solver 5/10/30 giây, GUI thủ công, installer và cài/gỡ trên Windows sạch.
- **ĐỀ XUẤT / ĐANG ĐIỀU TRA:** Đo và giải thích chênh lệch CTest 189.45 giây Windows so với 0.24 giây Linux; tối ưu sau khi có số liệu.
- PowerFile chưa được tuyên bố hoàn thành Beta.

### 54.4. Đồng bộ

- Ghi nhận kết quả workflow 82 và chênh lệch thời gian vào TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1.
- Xác minh độc lập nội dung sau khi cập nhật.

 
## 55. Bổ sung đo thời gian từng fixture để truy nguyên CTest Windows chậm — 15-12-2026

### 55.1. Quan sát ban đầu

- Workflow 82 đã xác nhận Windows CTest PASS nhưng mất 189.45 giây; Linux CTest PASS trong 0.24 giây.
- Kiểm tra source test cho thấy fixture ngẫu nhiên 131,071 byte được đưa qua encode/decode, có thể tạo hàng trăm nghìn bản ghi theo fallback nhị phân. Đây là một nghi vấn hợp lý về chi phí I/O/bản ghi, **chưa phải nguyên nhân đã được đo xác nhận**.
- Core hiện ghi từng bản ghi qua nhiều lần `ostream::put` và đọc từng bản ghi bằng `istream::read`; chưa được phép kết luận đây là nút thắt nếu chưa có timing phân pha.

### 55.2. Công cụ đo đã thêm

- Commit test: `30942b9d8ab410063e490fdbb9df9373673af8aa`.
- Bổ sung đo `steady_clock` riêng cho encode, decode, byte-compare và tổng thời gian của từng fixture; log gồm index và kích thước dữ liệu.
- Commit workflow: `b3d18caa8cb7128cc4e8c9e51b13a4e656c16d85`.
- Đổi CTest sang `--verbose` để log timing vẫn xuất hiện khi test PASS; giữ nguyên toàn bộ fixture và assertion.
- Không thay đổi thuật toán Core, định dạng archive, dữ liệu fixture hoặc expected result.

### 55.3. Trạng thái

- **ĐÃ THỰC HIỆN:** Thêm instrumentation đo từng pha và cấu hình CI hiển thị log test thành công.
- **CHƯA KIỂM THỬ:** Chờ workflow trên commit `b3d18ca`; chưa có số liệu phân pha Windows mới.
- **CHƯA KẾT LUẬN:** Chưa xác định fixture/pha gây ra 189.45 giây; chưa thực hiện tối ưu hiệu năng Core.
- **BƯỚC TIẾP THEO:** Lấy log Windows và Linux từ cùng workflow, so sánh từng fixture/pha. Chỉ sau đó mới tối ưu có mục tiêu và chạy regression/round-trip đầy đủ.
- PowerFile vẫn là development-only; chưa hoàn thành Beta.


## 56. Kết quả đo phân pha CTest và khoanh vùng nút thắt Solver tích hợp — 15-12-2026

### 56.1. Kết quả CI workflow 90

- Workflow run: 49543997883 (run #90), URL: https://github.com/levanbongame01-hub/powerfile_beta/actions/runs/49543997883.
- **ĐÃ KIỂM THỬ — Windows:** Configure PASS; build Core/CLI/Win32 GUI/test PASS; CTest PASS 1/1 trong **202.61 giây**.
- **ĐÃ KIỂM THỬ — Linux:** Configure PASS; Build PASS; CTest PASS 1/1 trong **0.36 giây**.
- Windows và Linux đều xanh; lỗi SegFault trước đây không tái xuất hiện.

### 56.2. Timing Windows đã xác định được

- Tám fixture round-trip thông thường đều nhanh. Fixture ngẫu nhiên 131,071 byte chỉ mất **212 ms tổng** (encode 177 ms, decode 33 ms, compare 1 ms); không phải nguyên nhân chính của thời gian CTest hơn 200 giây.
- Solver integration dùng nguồn 2 MiB, chỉ đặt giá trị 3^40 + 5 ở 8 byte cuối, và cấu hình ngân sách tìm kiếm **2 giây/block**.
- Giai đoạn từ trước đến sau encode_file() tích hợp mất khoảng **101.13 giây** (12:52:56.410 → 12:54:37.542). Đây là thời gian toàn hàm, gồm encode, solver và bước tự giải mã/đối chiếu nội bộ; chưa thể quy toàn bộ thời gian này cho riêng solver.
- Lời gọi decode_file() bên ngoài mất khoảng **100.89 giây** (12:54:37.542 → 12:56:18.432).
- Hai giai đoạn trên chiếm gần như toàn bộ 202.61 giây của Windows CTest. Linux hoàn tất toàn test trong 0.36 giây.

### 56.3. Kết luận và hướng điều tra

- **ĐÃ XÁC ĐỊNH:** Nút thắt không nằm ở fixture ngẫu nhiên 131 KB; nằm trong đường xử lý Solver integration 2 MiB, đặc biệt encode_file và decode_file.
- **CHƯA XÁC ĐỊNH:** Câu lệnh/hàm nội bộ gây chậm. Không kết luận solver vượt ngân sách 2 giây hay Boost Big Integer là nguyên nhân khi chưa có timing nội bộ.
- Cần bổ sung đo riêng: chuyển block bytes thành Big Integer, optimize_block và thời gian thực tế của solver, ghi residual, decode nội bộ dùng để xác minh encode, từng pha trong decode_file (đọc record, hợp nhất lũy thừa, dựng block, ghi output).
- Giữ nguyên fixture, assertion, định dạng archive và xác minh byte-for-byte. Không giảm dữ liệu test hoặc bỏ xác minh để làm CI nhanh.
- Chỉ tối ưu sau khi timing nội bộ chỉ ra đúng nút thắt; sau tối ưu phải chạy lại Windows/Linux CTest và kiểm chứng round-trip.

### 56.4. Trạng thái phát hành

- **ĐÃ KIỂM THỬ:** Windows/Linux Configure, Build và CTest đều PASS trong workflow 90.
- **ĐANG ĐIỀU TRA:** Chênh lệch hiệu năng Windows/Linux và thời gian bất thường của Solver integration.
- **CHƯA KIỂM THỬ:** Benchmark solver 5/10/30 giây trên dữ liệu đại diện; GUI thủ công; installer và cài/gỡ trên Windows sạch.
- PowerFile vẫn là development build; chưa đủ điều kiện tuyên bố Beta hoàn chỉnh.

### 56.5. Đồng bộ

- Ghi nhận kết quả workflow 90 và hướng điều tra này trong TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1.
- Xác minh độc lập các tệp và comment sau khi cập nhật.

## 57. Kết quả chẩn đoán sâu: Decoder đọc bản ghi trên Windows là nút thắt — 15-12-2026

### 57.1. CI mới nhất — workflow #95

- Workflow run: 49546416998; URL: https://github.com/levanbongame01-hub/powerfile_beta/actions/runs/49546416998.
- Commit được kiểm thử: b3a2ccc51fa00f9404e484e92994393ad2bc04ed.
- **ĐÃ KIỂM THỬ — Windows:** Configure PASS; Build Core/CLI/Win32 GUI/tests PASS; CTest PASS 1/1 trong **218.50 giây**.
- **ĐÃ KIỂM THỬ — Linux:** Configure PASS; Build PASS; CTest PASS 1/1 trong **0.37 giây**.
- Cả hai job workflow #95 đều completed/success. Windows stack-overflow SegFault đã được sửa và tiếp tục không tái hiện.

### 57.2. Đã khoanh vùng nút thắt bằng timing nội bộ

- Fixture solver integration dùng block nguồn **2,097,152 byte (2 MiB)**; archive đầu ra chỉ **48 byte**, có đúng **2 bản ghi**.
- Windows: bytes_to_integer khoảng **5 ms**; optimize_block báo **0 ms**, 180 candidate evaluations, k=2, BEST_FOUND; ghi terms/residual gần như tức thì.
- Decoder nội bộ: từ checkpoint trước đọc records đến sau đọc records mất khoảng **108.93 giây**, dù cuối cùng chỉ đếm được 2 records.
- Decoder bên ngoài: cùng công đoạn đọc records mất khoảng **108.79 giây**, cũng chỉ có 2 records.
- Sau khi đọc xong records, import power2 limbs, integer_to_padded_block và output write đều hoàn tất trong khoảng 1–2 ms mỗi pha.
- Linux thực hiện mỗi lần đọc block/records trong khoảng **11–12 ms**; toàn bộ integration hoàn tất khoảng 31 ms.
- Như vậy, gần như toàn bộ thời gian Windows bị tiêu tốn bên trong đoạn đọc records của Decoder; **không phải Solver hoặc Big Integer conversion** trong fixture này.

### 57.3. Giới hạn kết luận và bước điều tra tiếp theo

- Source hiện tại dùng vòng lặp final-block: in.peek() để kiểm tra EOF, sau đó get_u64(in) gọi in.read(..., 8); vòng lặp lặp lại đến EOF. Timing hiện có bao trùm toàn đoạn này, chưa đo riêng từng lần peek, read, kiểm tra EOF và trạng thái stream.
- **CHƯA XÁC ĐỊNH:** Chính xác lời gọi I/O nào hoặc hành vi runtime/filesystem nào khiến Windows mất khoảng 109 giây. Không được kết luận phần cứng Windows yếu hoặc quy lỗi cho riêng peek/read khi chưa có micro-timing.
- Bước tiếp theo: instrument thời gian từng lần peek và get_u64/read, ghi số lần gọi, gcount, rdstate, vị trí stream và đường dẫn/tính chất stream; sau đó kiểm tra phương án đọc tuần tự buffer lớn hoặc đọc chính xác payload theo kích thước đã biết nếu đo đạc chứng minh có lợi. Giữ nguyên kiểm tra separator, EOF, bản ghi cắt cụt và xác minh byte-for-byte.
- Không thay đổi định dạng archive, không bỏ kiểm chứng round-trip, không giảm fixture để làm CI nhanh.

### 57.4. Trạng thái phát hành

- **ĐÃ KIỂM THỬ:** Windows/Linux Configure, Build và CTest đều PASS ở workflow #95.
- **ĐÃ XÁC ĐỊNH:** Decoder record-reading path là vùng gây chậm trên Windows; Solver và chuyển Big Integer không phải nút thắt của fixture này.
- **CHƯA HOÀN THÀNH:** Chưa xác định lời gọi I/O vi mô gây chậm và chưa có bản sửa hiệu năng.
- **CHƯA KIỂM THỬ:** Benchmark solver 5/10/30 giây trên dữ liệu đại diện, GUI thủ công, installer và cài/gỡ trên Windows sạch.
- PowerFile vẫn là development build; **chưa hoàn thành Beta**.

### 57.5. Đồng bộ

- Nội dung mục 57 được ghi vào NHAT_KY_GPT.md, TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1.
- Sau khi cập nhật, phải đọc lại độc lập cả ba tệp và kiểm tra comment Issue để xác nhận đồng bộ.


## 58. Bổ sung micro-timing từng thao tác I/O của Decoder trên Windows — 15-12-2026

### 58.1. Source inspection và thay đổi điều tra

- Đọc lại SPEC.md và toàn bộ NHAT_KY_GPT.md trước khi tiếp tục.
- Đọc lại source hiện tại của Decoder. Vòng lặp block cuối kiểm tra EOF bằng `in.peek()`, rồi gọi `get_u64(in)`; hàm này thực hiện `in.read(..., 8)` và kiểm tra `gcount()==8`.
- Đã thêm instrumentation chỉ hoạt động khi `Options.diagnostic` được cấu hình; ứng dụng bình thường không bật callback nên không phát sinh log micro-timing.
- Với từng vòng lặp, log riêng thời gian `peek()` và `get_u64()/read()`, giá trị peek, `rdstate()`, `gcount()`, số vòng gọi và tổng thời gian từng loại thao tác.
- Không gọi `tellg()` trong instrumentation để tránh đưa thêm một thao tác định vị stream vào phép đo và làm nhiễu kết quả.
- Commit source: `73bc778e0c0bed5776b92f6d079b163089ec32c2`.

### 58.2. Mục tiêu phân biệt

- Nếu `peek()` chậm: tập trung vào sentry/streambuf/EOF path của MSVC runtime hoặc tương tác filesystem.
- Nếu `read()` chậm: tập trung vào đọc đủ 8 byte, stream buffer và lớp filesystem/filter của Windows.
- Nếu cả hai đều nhanh nhưng tổng vùng vẫn chậm: cần mở rộng đo sang callback/logging hoặc thao tác khác trong vòng lặp; không kết luận trước.
- So sánh số lần gọi dự kiến với số bản ghi thực tế; fixture solver integration có archive 48 byte, Header 32 byte và 2 record, nên final-block loop chỉ cần 3 lần peek (hai record và EOF) cùng 2 lần read.

### 58.3. Giới hạn và trạng thái kiểm thử

- **ĐÃ THỰC HIỆN:** Thêm micro-timing chẩn đoán riêng cho từng peek/read và summary.
- **CHƯA KIỂM THỬ:** Chưa có kết quả Windows/Linux CI trên commit instrumentation tại thời điểm ghi mục này.
- **CHƯA XÁC ĐỊNH:** Chưa biết peek hay read là thao tác gây chậm; không có bản sửa hiệu năng ở commit này.
- Bước kế tiếp: lấy log từng call từ Windows và Linux; dựa trên dữ liệu thực tế mới quyết định dùng buffered read, đọc theo kích thước file hoặc phương án khác. Phải giữ phát hiện separator cuối, EOF, truncated 64-bit record, kiểm tra trailing data và round-trip byte-for-byte.
- Không thay đổi định dạng archive, không giảm fixture, không bỏ xác minh.

### 58.4. Đồng bộ và phát hành

- Nội dung điều tra được đồng bộ vào TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1.
- Trạng thái PowerFile vẫn là development build; chưa tuyên bố Beta hoàn thành.\n\n## 59. Khoanh vùng mới: thời gian mất trong xử lý bản ghi, không phải thao tác đọc I/O — 15-12-2026

### 59.1. Kết quả workflow #102

- Workflow run: 49549314554, run #102; source được kiểm thử có instrumentation tại commit 73bc778e0c0bed5776b92f6d079b163089ec32c2.
- **ĐÃ KIỂM THỬ — Windows:** Configure/Build Core, CLI, Win32 GUI và tests PASS; CTest PASS 1/1 trong **202.33 giây**.
- **ĐÃ KIỂM THỬ — Linux:** Configure/Build/CTest PASS; CTest 1/1 trong **0.60 giây**.
- Windows integration: sau read#0 (0 us), peek#1 mất 2 us, nhưng thời gian tổng tăng từ +8 ms lên +100,882 ms giữa hai thao tác. Lượt decode ngoài cũng mất khoảng 100,715 ms giữa read#0 và peek#1. Tổng thời gian đo riêng peek khoảng 18–22 us; read khoảng 0 us.
- Linux integration: khoảng cách tương ứng khoảng 13 ms; tổng peek 6–7 us, read dưới 1 us mỗi lần.

### 59.2. Kết luận kỹ thuật mới

- **ĐÃ LOẠI TRỪ BẰNG ĐO ĐẠC:** peek() và get_u64()/read() không phải thao tác trực tiếp tiêu tốn khoảng 100 giây trên Windows trong fixture này.
- Khoảng thời gian lớn xảy ra sau khi đọc record đầu tiên và trước lần peek tiếp theo; đoạn code duy nhất nằm giữa hai checkpoint là accept_record(rec).
- Với record không thuộc base 2, accept_record gọi pow_limited(base, exponent, max_block).
- Trong pow_limited, kiểm tra giới hạn hiện dùng biểu thức factor > limit / factor và result > limit / factor, trong đó limit = 2^(2^24)-1 là Big Integer khoảng 2 MiB. Phép chia Big Integer rất lớn cho factor nhỏ là nghi phạm kỹ thuật mạnh, nhưng chưa được tuyên bố là nguyên nhân đã chứng minh trước khi đo riêng từng phép chia.

### 59.3. Instrumentation tiếp theo

- Commit source 8897e336699173e15cf44cc84fbee4db64f502a1 thêm timing riêng quanh từng phép chia kiểm tra giới hạn trong pow_limited, đồng thời ghi base, exponent và tổng thời gian mỗi lần tính lũy thừa.
- Instrumentation chỉ phát log khi callback diagnostic được cấu hình; không đổi định dạng archive hoặc quy tắc toán học.
- **CHƯA KIỂM THỬ:** Chờ workflow Windows/Linux trên source commit mới để xác nhận phép chia nào tiêu tốn thời gian.
- Nếu phép chia limit/factor được xác nhận là nút thắt, hướng sửa là thay phép chia Big Integer khổng lồ bằng kiểm tra ngưỡng tương đương chính xác, dựa trên độ dài bit và phép nhân có giới hạn; phải chứng minh không overflow, không loại sai trường hợp biên và chạy lại toàn bộ round-trip/corrupt-archive tests.

### 59.4. Trạng thái phát hành

- **ĐÃ XÁC ĐỊNH:** Khoảng 100 giây nằm giữa thao tác đọc record và lần đọc kế tiếp, trong xử lý accept_record; không nằm trong chính peek/read.
- **NGHI PHẠM CHÍNH:** Phép chia Big Integer limit/factor trong pow_limited; cần micro-timing mới xác nhận.
- **CHƯA CÓ BẢN SỬA HIỆU NĂNG:** Commit hiện tại chỉ bổ sung phép đo.
- PowerFile vẫn là development build, chưa tuyên bố hoàn thành Beta.

### 59.5. Đồng bộ

- Ghi cùng kết quả vào TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1; xác minh độc lập sau cập nhật.

## 60. Ghi nhận trạng thái tiếp tục điều tra nút thắt Big Integer — 15-12-2026

### 60.1. Kết quả đã được xác nhận từ workflow #102

- Workflow #102 (`49549314554`) đã hoàn tất thành công trên Windows và Linux.
- Micro-timing cho thấy độ trễ khoảng 100 giây nằm trong `accept_record(rec)`, không nằm trong các lệnh `peek()` hoặc `read()`.
- `accept_record` gọi `pow_limited()` để xác minh số hạng của record. Bên trong `pow_limited` có phép chia Big Integer `limit/factor`, với `limit` là số nguyên rất lớn đại diện giới hạn block.
- Đây là **nghi phạm chính cần kiểm tra**, chưa phải nguyên nhân cuối cùng đã được chứng minh.

### 60.2. Công việc đã thực hiện

- **ĐÃ THỰC HIỆN:** Thêm instrumentation đo riêng từng phép chia kiểm tra giới hạn trong `pow_limited()`, gồm thời gian, số mũ còn lại và thời gian tổng tính lũy thừa.
- Source commit chứa instrumentation: `8897e336699173e15cf44cc84fbee4db64f502a1`.
- Đã kiểm tra lại source trên nhánh `main`: các điểm đo `result-bound division`, `square-bound division` và tổng thời gian mỗi lần tính power hiện diện.
- Không thay đổi định dạng archive, điều kiện hợp lệ của record hoặc phép xác minh round-trip.

### 60.3. Trạng thái CI và giới hạn kết luận

- Workflow #103 (`49550726761`), được kích hoạt bởi source commit instrumentation, đã bị **cancelled** do các lần cập nhật tài liệu tiếp theo kích hoạt workflow mới trong cơ chế concurrency.
- Workflow #109 (`49550949271`) đang chạy tại thời điểm ghi mục này nhưng là workflow do commit tài liệu kích hoạt; không được coi là kết quả kiểm thử source instrumentation mới.
- **CHƯA KIỂM THỬ:** Chưa có log Windows/Linux chứa thời gian từng phép chia từ commit `8897e336...`.
- **CHƯA XÁC NHẬN:** Chưa thể kết luận phép chia Big Integer là nguyên nhân cuối cùng cho đến khi có log đo trực tiếp.
- Chưa có bản sửa hiệu năng; chỉ mới bổ sung công cụ đo.

### 60.4. Bước tiếp theo

- Cần chạy CI Windows/Linux trên source commit instrumentation và lấy log chi tiết của CTest.
- Nếu phép chia được xác nhận là nút thắt, nghiên cứu phép kiểm tra ngưỡng tương đương chính xác để tránh chia Big Integer cực lớn; chứng minh các trường hợp biên và kiểm thử archive hợp lệ, archive lỗi, truncated record và round-trip byte-for-byte.
- Không giảm fixture, không bỏ xác minh, không thay đổi format để làm cho bài test nhanh hơn.

### 60.5. Đồng bộ

- Ghi cùng trạng thái vào `TEST_REPORT.md`, `RELEASE_STATUS.md` và GitHub Issue #1.
- Trạng thái phát hành vẫn là development build; chưa hoàn thành Beta.


## 61. Xác nhận nguyên nhân gốc của chậm giải mã Big Integer — 15-12-2026

### 61.1. Bằng chứng từ workflow #112

- Workflow run: 49551238876; Windows và Linux Configure/Build/CTest đều PASS.
- Windows CTest: 1/1 PASS trong 117.65 giây; Linux CTest: 1/1 PASS trong 0.53 giây.
- Micro-timing trực tiếp trong `pow_limited()` xác nhận phép kiểm tra `result > limit / factor` tiêu tốn **58,742,485 µs (~58.74 giây)** cho một record trong decoder nội bộ và **58,409,337 µs (~58.41 giây)** trong decoder ngoài.
- Phép kiểm tra `factor > limit / factor` chỉ khoảng 2.7 ms; I/O, chuyển đổi block và ghi output đều rất nhanh.
- Linux thực hiện các phép chia tương ứng trong khoảng 1.8 ms.

### 61.2. Kết luận

- **ĐÃ XÁC ĐỊNH NGUYÊN NHÂN GỐC:** Phép chia Big Integer rất lớn `limit / factor` trong nhánh kiểm tra `result-bound` gây ra độ trễ cực lớn trên Windows. Đây không còn là giả thuyết.
- Với số nguyên dương, điều kiện `result > limit / factor` tương đương chính xác với `result * factor > limit`; tương tự cho kiểm tra bình phương `factor * factor > limit`.
- Hướng sửa: kiểm tra độ dài bit để loại sớm trường hợp chắc chắn vượt giới hạn; nếu chưa thể kết luận, thực hiện phép nhân Big Integer chính xác rồi so sánh. Không dùng floating point, không cắt cụt và không thay đổi format.

### 61.3. Trạng thái trước khi sửa

- **ĐÃ THỰC HIỆN:** Khoanh vùng và xác nhận nguyên nhân bằng timing trực tiếp trên Windows.
- **CHƯA THỰC HIỆN:** Thay hai phép chia kiểm tra ngưỡng bằng helper nhân-so-sánh có cận bit chính xác.
- **CHƯA KIỂM THỬ:** Hiệu năng và regression sau bản sửa.
- Giữ nguyên tất cả fixture, validation và byte-for-byte round-trip; không giảm độ bao phủ để làm CI nhanh.

### 61.4. Đồng bộ

- Kết quả này phải được đồng bộ cùng nội dung tương ứng vào TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1.
- PowerFile vẫn là development build; chưa hoàn thành Beta.


## 62. Kết quả sửa nút thắt Big Integer — CI Windows/Linux PASS — 15-12-2026

### 62.1. Source đã sửa

- Commit: `650c6a6c39f3724ab5fdb4efb6e25f98d28855a0`.
- Trong `src/core.cpp`, thay hai phép chia Big Integer `limit / factor` của `pow_limited()` bằng helper `product_exceeds_limit(a,b,limit)`.
- Helper dùng `boost::multiprecision::msb` để phát hiện sớm trường hợp chắc chắn tích vượt giới hạn; các trường hợp còn lại đều thực hiện phép nhân Big Integer chính xác rồi so sánh. Không dùng floating point, không cắt cụt, không đổi archive format.
- Cả result-bound và square-bound đều sử dụng helper mới.

### 62.2. Kết quả workflow #116

- Workflow: 49553156629; source commit đúng là `650c6a6c...`; Windows job 152572626041 và Linux job 152572626226 đều completed/success.
- **Windows:** Configure/Build PASS; CTest PASS 1/1, tổng CTest **0.78 giây**.
- **Linux:** Configure/Build PASS; CTest PASS 1/1, tổng CTest **0.43 giây**.
- Trước sửa, workflow #112 CTest Windows mất **117.65 giây**. Sau sửa là **0.78 giây**, nhanh hơn khoảng **151 lần** theo thời gian CTest.
- Windows micro-timing cho record gây lỗi cũ `base=3486784401, exponent=2`: square-bound và result-bound exact-multiply-check đều hiển thị 0 µs ở độ phân giải log; tổng tính power khoảng **11 µs** (trước đây riêng result-bound division khoảng 58.74 giây). Lượt decode ngoài cũng khoảng **12 µs**.
- Windows integration encode + internal decode + byte comparison + external decode hoàn tất trong khoảng **18 ms**; archive 48 byte, 2 records.
- Linux record `base=3, exponent=40` tổng power khoảng **15–19 µs**; integration khoảng 10 ms.
- Toàn bộ format fixtures, solver integration và round-trip byte comparison đều PASS; không bỏ fixture hay assertion.

### 62.3. Kết luận

- **ĐÃ SỬA VÀ ĐÃ KIỂM THỬ:** Nút thắt phép chia Big Integer gây chậm trên Windows đã được loại bỏ trong đường code được kiểm thử.
- **ĐÃ KIỂM THỬ:** Windows và Linux đều Configure/Build/CTest PASS.
- **ĐÃ KIỂM THỬ:** Solver integration archive được encode, internal decode, external decode và so sánh byte chính xác.
- Kết quả này xác nhận hiệu quả rất lớn đối với fixture tái hiện lỗi; không được suy rộng thành benchmark cho mọi kích thước file, mọi loại record hoặc mọi phần cứng.
- Vẫn cần benchmark file lớn và dữ liệu đại diện, kiểm thử archive lỗi/các biên số học, GUI thủ công, installer và cài/gỡ trên Windows sạch. Không đồng nghĩa toàn bộ sản phẩm đã hoàn thành Beta.

### 62.4. Đồng bộ

- Kết quả workflow #116 được ghi vào TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1.
- Xác minh độc lập ba tệp và comment Issue sau cập nhật.


## 63. Ghi nhận nguyên nhân gốc, cách khắc phục và thứ tự ưu tiên hoàn thiện tiếp theo — 15-12-2026

### 63.1. Nguyên nhân gốc đã được chứng minh

- Trong bộ giải mã, `accept_record(rec)` xác minh từng bản ghi lũy thừa bằng `pow_limited(base, exponent, max_block)`.
- `max_block = 2^(2^24)-1`, là Big Integer có 16,777,216 bit (xấp xỉ 2 MiB dữ liệu biểu diễn).
- Mã cũ kiểm tra tích vượt giới hạn bằng phép chia Big Integer, đặc biệt biểu thức `result > limit / factor`.
- Micro-timing trên Windows workflow #112 đo trực tiếp phép chia result-bound này: **58,742,485 µs (~58.74 giây)** ở lượt decode nội bộ và **58,409,337 µs (~58.41 giây)** ở lượt decode ngoài. Phép chia square-bound chỉ khoảng 2.7 ms; I/O và dựng lại block không phải nút thắt.
- Cùng phép chia trên Linux mất khoảng 1.8 ms trong fixture tương ứng. Chênh lệch cho thấy đường thực thi Big Integer division trong môi trường Windows ở trường hợp này đặc biệt đắt; chưa có bằng chứng tách riêng để quy toàn bộ khác biệt cho CPU, compiler hay Boost.
- Kết luận: nguyên nhân trực tiếp đã được xác nhận là phép chia Big Integer khổng lồ dùng trong kiểm tra giới hạn của `pow_limited()`, không phải thao tác đọc file, Solver hay chuyển đổi block.

### 63.2. Cách khắc phục đã triển khai

- Source commit: `650c6a6c39f3724ab5fdb4efb6e25f98d28855a0`, file `src/core.cpp`.
- Thay kiểm tra chia `result > limit/factor` và `factor > limit/factor` bằng helper `product_exceeds_limit(a,b,limit)`.
- Helper kiểm tra độ dài bit trước: nếu tổng chỉ số bit cao nhất chứng minh tích chắc chắn vượt giới hạn thì trả về ngay. Nếu chưa thể kết luận, helper thực hiện phép nhân Big Integer chính xác rồi so sánh với limit.
- Với các toán hạng dương, kiểm tra `a*b > limit` tương đương chính xác với `a > limit/b`; nhánh bit-length chỉ loại sớm trường hợp chắc chắn vượt ngưỡng. Không dùng floating point, không cắt cụt, không đổi archive format, không bỏ validation.
- Workflow #116 (`49553156629`) trên commit trên: Windows và Linux Configure/Build/CTest đều PASS. Windows CTest giảm từ 117.65 giây xuống 0.78 giây (~151 lần nhanh hơn trên bộ test đó); Linux CTest 0.43 giây.
- Record tái hiện lỗi `base=3486784401, exponent=2`: tổng tính lũy thừa khoảng 11 µs trên Windows sau sửa, so với riêng phép chia result-bound khoảng 58.74 giây trước sửa. Integration encode/decode/byte-compare khoảng 18 ms và round-trip byte-for-byte PASS.
- **Giới hạn kết luận:** bản sửa đã được CI xác nhận trên fixture tái hiện và bộ test hiện có; chưa phải benchmark toàn diện cho mọi file, record và phần cứng.

### 63.3. Thứ tự ưu tiên hoàn thiện tiếp theo

Các mục dưới đây là lộ trình thực hiện tuần tự; chỉ chuyển mục sang ĐÃ KIỂM THỬ khi có bằng chứng chạy thực tế và CI phù hợp.

1. **ƯU TIÊN 1 — Kiểm thử tính đúng đắn và độ bền của Decoder:** bổ sung/hoàn thiện test archive hỏng, record 64-bit bị cắt cụt, separator sai/vị trí sai, dữ liệu thừa, base/exponent ở biên miền 32-bit, lũy thừa đúng sát giới hạn block và vượt giới hạn một đơn vị. Xác minh chương trình từ chối dữ liệu lỗi an toàn và vẫn round-trip chính xác với archive hợp lệ.
2. **ƯU TIÊN 2 — Benchmark file lớn và dữ liệu đại diện:** đo nhiều kích thước file (nhỏ hơn block, đúng 2 MiB, nhiều block và file lớn), nhiều mẫu dữ liệu (0, bit dày, bit thưa, ngẫu nhiên, dữ liệu nén được/khó nén). Ghi thời gian encode/decode, throughput, archive size, k từng block, CPU/RAM và so sánh Windows/Linux. Không dùng riêng fixture 48 byte làm đại diện cho file lớn.
3. **ƯU TIÊN 3 — Tìm và xử lý nút thắt hiệu năng tiếp theo:** dùng profiling/timing theo từng pha; chỉ sửa nơi có số đo. Giữ nguyên tính toán Big Integer chính xác, kiểm tra archive và round-trip; chạy lại benchmark trước/sau để chứng minh lợi ích.
4. **ƯU TIÊN 4 — Kiểm thử GUI trên Windows:** thao tác chọn file, encode/decode, thời gian tối ưu mỗi block, tiến trình, hủy tác vụ, thông báo lỗi, file đích và các tình huống người dùng thực tế.
5. **ƯU TIÊN 5 — Đóng gói và kiểm thử cài đặt:** tạo installer/release candidate, thử cài mới, chạy trên máy Windows sạch, nâng cấp, gỡ cài đặt và kiểm tra các phụ thuộc/runtime.

- Thuật toán tìm kiếm k tốt hơn tiếp tục là hạng mục lõi quan trọng theo SPEC; không được coi bộ giải hiện tại là tối ưu toàn cục. Ngân sách thời gian tìm kiếm phải được tôn trọng và kết quả phải được gắn nhãn đúng.
- Tối ưu cấp phần cứng thích ứng vẫn là công việc sau Beta theo quyết định đã ghi trước đó; không chen vào trước các mục kiểm chứng độ đúng và độ ổn định của Beta.
- Không tuyên bố Beta hoàn thành cho đến khi các tiêu chí phát hành bắt buộc được kiểm thử và xác nhận.

### 63.4. Trạng thái và đồng bộ

- **ĐÃ XÁC ĐỊNH:** nguyên nhân gốc là phép chia Big Integer result-bound trong `pow_limited()`.
- **ĐÃ SỬA / ĐÃ KIỂM THỬ:** helper bit-length + exact multiplication/comparison; CI Windows/Linux PASS ở workflow #116.
- **CHƯA HOÀN THÀNH:** benchmark file lớn, kiểm thử archive hỏng/biên số học, profiling các workload đại diện, GUI thủ công và installer.
- Mục 63 được đồng bộ cùng nội dung tương ứng vào `TEST_REPORT.md`, `RELEASE_STATUS.md` và GitHub Issue #1. Sau cập nhật phải xác minh riêng từng nơi.


## 64. Tạo Issue riêng quản lý thứ tự công việc hoàn thiện PowerFile Beta — 15-12-2026

### 64.1. Issue theo dõi mới
- **ĐÃ THỰC HIỆN:** Tạo GitHub Issue #2: “Thứ tự công việc hoàn thiện PowerFile Beta theo mức độ ưu tiên”.
- URL: https://github.com/levanbongame01-hub/powerfile_beta/issues/2
- Issue #2 là bảng công việc chính để theo dõi tiến độ theo thứ tự ưu tiên; giữ Issue #1 làm nhật ký thảo luận/kỹ thuật tổng hợp như quy ước hiện tại.

### 64.2. Danh sách ưu tiên đã đưa vào Issue #2
1. Kiểm thử tính đúng đắn và độ bền của Decoder: archive hỏng, record 64-bit cụt, separator sai/vị trí sai, trailing data, base/exponent biên uint32, lũy thừa sát/vượt giới hạn block; bảo đảm từ chối archive lỗi an toàn và round-trip archive hợp lệ.
2. Benchmark file lớn và dữ liệu đại diện: nhiều kích thước và loại dữ liệu; đo thời gian encode/decode, throughput, archive size, k từng block, CPU/RAM trên Windows/Linux.
3. Profiling và tối ưu nút thắt tiếp theo: chỉ sửa điểm nghẽn đã được đo, so sánh trước/sau và giữ nguyên tính chính xác.
4. Kiểm thử GUI thủ công trên Windows: chọn file, encode/decode, time budget, progress, cancel, lỗi, output và quy trình thực tế.
5. Đóng gói và kiểm thử cài đặt: release candidate/installer, cài mới trên Windows sạch, chạy, nâng cấp, gỡ cài đặt và kiểm tra phụ thuộc.

### 64.3. Quy tắc theo dõi
- Thực hiện tuần tự theo Issue #2; không đánh dấu hoàn thành khi chưa có bằng chứng test/CI phù hợp.
- Đồng bộ các kết quả kỹ thuật vào NHAT_KY_GPT.md, TEST_REPORT.md, RELEASE_STATUS.md và Issue #1 theo quy trình dự án.
- Issue #2 ghi rõ solver chưa chứng minh k tối ưu toàn cục cho mọi N; trạng thái BEST_FOUND/OPTIMAL_PROVEN phải phản ánh đúng bằng chứng. Tối ưu phần cứng thích ứng vẫn sau Beta.
- Việc tạo Issue chỉ thiết lập kế hoạch; **CHƯA THỰC HIỆN** các hạng mục kỹ thuật liệt kê trong Issue.

### 64.4. Trạng thái
- **ĐÃ THỰC HIỆN:** Issue #2 đã được tạo và chứa đủ 5 ưu tiên, tiêu chí hoàn thành và bối cảnh performance fix workflow #116.
- **CHƯA THỰC HIỆN:** Bắt đầu Priority 1 — kiểm thử Decoder.

## 65. Hoàn tất kiểm thử độ bền Decoder — Windows/Linux PASS — 15-12-2026

### 65.1. Phạm vi kiểm tra
- Bắt đầu Priority 1 theo Issue #2; rà soát src/core.cpp và mở rộng tests/format_tests.cpp.
- Commit kiểm thử vòng đầu: dcb87b45bf7c200ad02d7d60d67942f9df737709; commit bổ sung biên và separator: 538aa85db16254df17e7c644240a1a9226c208b6.
- Không cần sửa logic Decoder trong tranche này; công việc là tăng độ bao phủ regression test cho các quy tắc đang có. Không thay đổi Header v1, record 64-bit hay quy tắc archive.

### 65.2. Các trường hợp đã được kiểm thử
- Header: Magic, Version, Flags, Reserved, OriginalBitLength byte-alignment, BlockCount, Padding; header bị cắt cụt.
- Record: record 64-bit bị cắt cụt; base 0, exponent 0, (0,0), số hạng 1 không chuẩn (1,2), cặp chuẩn (1,1), base UINT32_MAX với exponent 1, exponent UINT32_MAX gây vượt giới hạn.
- Biên block: 2^(2^24-1) hợp lệ; 2^(2^24) bị từ chối; tổng hai số hạng ở bit cao nhất gây tràn block bị từ chối.
- Separator/EOF: thiếu separator giữa block, separator ngắn 7 byte, partial record sau separator, separator sau block cuối, dữ liệu thừa sau archive rỗng.
- An toàn đầu ra: các archive lỗi không được publish output; giữ nguyên kiểm tra padding, destination tồn tại và round-trip byte-for-byte. Bộ fixture round-trip hiện có gồm 8 mẫu, trong đó có file 2 MiB, file nhiều block và dữ liệu ngẫu nhiên.

### 65.3. Bằng chứng CI
- Workflow #124 (49555979228): Windows Configure/Build/CTest PASS; Linux Configure/Build/CTest PASS.
- Workflow #125 (49556601286), đúng source commit 538aa85db16254df17e7c644240a1a9226c208b6: cả hai job Windows và Linux đều completed/success; tất cả bước cài phụ thuộc, configure, build và test PASS.
- Windows CTest: 1/1 PASS, 9.14 giây; log có PASS: 8 round-trip cases plus decoder corruption and boundary checks.
- Linux CTest: 1/1 PASS, 4.11 giây; cùng thông báo PASS.
- Không bỏ fixture, không vô hiệu hóa assertion và không nới lỏng validation để làm CI xanh.

### 65.4. Kết luận và giới hạn
- ĐÃ KIỂM THỬ: Priority 1 — kiểm thử tính đúng đắn/độ bền Decoder — hoàn tất theo phạm vi đã liệt kê trong Issue #2; Windows và Linux đều PASS trên commit mới nhất.
- ĐÃ XÁC NHẬN QUA RÀ SOÁT: Decoder hiện từ chối các archive lỗi đã nêu và chỉ publish output sau khi kiểm tra hoàn tất; các archive hợp lệ trong fixture round-trip khôi phục byte-for-byte.
- GIỚI HẠN: Chưa tạo fixture khổng lồ chứa đủ 2^24 record để kiểm tra tổng block toàn bit 1; kiểm tra biên hiện dùng power cao nhất hợp lệ và trường hợp tổng bị tràn ngay tại biên. Decoder v1 không có checksum nên không thể phát hiện mọi thay đổi tạo thành một archive khác nhưng vẫn hợp lệ.
- Không suy rộng kết quả này thành benchmark file lớn hoặc xác nhận toàn bộ Beta. Priority 2 — benchmark đa kích thước/đa mẫu dữ liệu — là bước tiếp theo; các mục profiling, GUI thủ công và installer vẫn còn.

### 65.5. Đồng bộ
- Cập nhật mục này vào NHAT_KY_GPT.md, TEST_REPORT.md và RELEASE_STATUS.md; đăng kết quả tương ứng lên Issue #1 và cập nhật checklist Issue #2.
- Sau khi ghi, đọc lại độc lập các tệp và Issue/comment để xác minh đồng bộ. Việc đồng bộ là thủ công, không phải webhook tự động.

## 66. Bắt đầu tối ưu Solver tìm k và giảm số hạng dự phòng — 15-12-2026

### 66.1. Bằng chứng benchmark trước sửa
- Quick benchmark workflow #127, run `49558590301`, commit harness `6035a6798f7312f18a81696ae2492c5932614b0c`; Windows và Linux Configure/Build/CTest/benchmark đều PASS, round-trip byte-for-byte PASS.
- Với ngân sách cấu hình 1 giây/block, dữ liệu ngẫu nhiên 256 KiB: Linux encode khoảng **114.765 giây**, Windows khoảng **230.114 giây**; cả hai trả `k=1,047,712`, `BEST_FOUND`. Đây là vượt ngân sách nghiêm trọng và kết quả k quá lớn.
- Sparse 64 KiB: Linux khoảng 58.432 giây, Windows 240.918 giây; sparse 2 MiB: Linux 57.450 giây, Windows 241.301 giây. Các khối zero và multiblock sparse kết thúc nhanh do có trường hợp đặc biệt dễ giải.
- Source review xác định Solver `exact_power_limited()` còn dùng phép chia Big Integer `limit / factor` trong kiểm tra giới hạn, tương tự mẫu phép chia rất đắt từng được đo và sửa ở Decoder. Đây là mục tiêu sửa có căn cứ từ source; benchmark hậu sửa mới xác nhận được mức cải thiện.

### 66.2. Thay đổi source đã đẩy lên main — CHƯA KIỂM THỬ
- Commit `3bf4db22b90e8810f789bb99956fc483b5562ca6`: `src/solver.cpp` thay phép chia Big Integer trong `exact_power_limited()` bằng kiểm tra bit-length loại sớm và phép nhân Big Integer chính xác để so sánh ngưỡng. Không dùng floating point để quyết định tính hợp lệ.
- Cùng commit: đổi ước lượng số hạng dự phòng từ popcount từng bit sang đếm các chunk 32-bit khác 0.
- Commit `b618a23ec45efed7df48f434f9257a3c2b0e7d71`: `src/core.cpp` đổi fallback từ một record cho mỗi bit 1 sang tối đa một record `(chunk,1)` cho mỗi chunk 32-bit khác 0. Tổng vẫn chính xác vì các chunk có trọng số vị trí bit riêng khi được ghép lại qua phép cộng các số hạng đã shift đúng vị trí? **CẦN KIỂM CHỨNG:** record hiện chỉ lưu `base^exponent` và không lưu độ dịch; vì vậy fallback theo chunk 32-bit chỉ hợp lệ nếu chunk được nhân với (2^{32j}), điều mà thay đổi hiện tại chưa thể hiện. Không được phát hành/giữ thay đổi này nếu test tổng và round-trip không chứng minh được cách mã hóa đúng.
- Commit `f95ec8f68521a83717435bdf2bf76350ad734baa`: thêm unit test cho count chunk trong trường hợp ngân sách 0. Test này chỉ kiểm tra ước lượng k trong solver; **chưa đủ** để chứng minh cách ghi residual chunk tái tạo đúng số nguyên.

### 66.3. CI và bước bắt buộc tiếp theo
- Workflow #130, run `49566016926`, head `f95ec8f68521a83717435bdf2bf76350ad734baa`, đang pending tại thời điểm ghi nhật ký. Run #129 (`49566009610`) bị cancelled do commit kế tiếp kích hoạt workflow mới; không dùng run bị hủy làm bằng chứng.
- **CHƯA KIỂM THỬ:** build/test Windows/Linux cho ba thay đổi solver/fallback; benchmark lại dữ liệu random/sparse; xác nhận time budget 1 giây; byte-for-byte round-trip; archive size và k.
- **RỦI RO TÍNH ĐÚNG ĐÃ NHẬN DIỆN:** chunk 32-bit có vị trí trong Big Integer; ghi từng chunk trực tiếp dưới dạng `chunk^1` làm mất thông tin vị trí. Phải thiết kế record biểu diễn có thể bảo toàn vị trí (ví dụ chunk × (2^{32j}) nếu exponent/cơ số cho phép và giới hạn block cho phép), hoặc rút thay đổi fallback này trước khi chấp nhận. Không được đánh đổi tính chính xác để giảm k.
- Không đánh dấu Priority 2 hoặc tối ưu k hoàn thành. Giữ nguyên `BEST_FOUND`/ `OPTIMAL_PROVEN` theo bằng chứng; PowerFile vẫn development-only.

### 66.4. Đồng bộ
- Ghi nhận trạng thái hiện tại vào TEST_REPORT.md, RELEASE_STATUS.md và GitHub Issue #1; cập nhật tiếp sau khi CI hoàn tất. Đồng bộ thủ công và xác minh độc lập từng nơi.


## 67. Loại bỏ phương án chunk fallback không bảo toàn vị trí — 15-12-2026

- Rà soát lại phép biểu diễn xác nhận rằng ghi từng chunk 32-bit dưới dạng `(chunk,1)` làm mất vị trí bit của chunk trong số nguyên gốc. Không có trường offset trong record v1; do đó cách này **không bảo toàn N** và không được chấp nhận.
- Đã loại bỏ thay đổi chunk fallback khỏi source và test: `src/core.cpp` trở lại binary residual chính xác theo từng bit 1; `src/solver.cpp` trở lại dùng popcount làm cận fallback/score; test chunk sai giả định đã được gỡ. Không thay đổi archive format.
- Giữ lại duy nhất thay đổi trong `src/solver.cpp` thay hai phép chia Big Integer `limit/factor` trong `exact_power_limited()` bằng kiểm tra bit-length sớm và phép nhân Big Integer chính xác/so sánh.
- Commit sửa source liên tiếp: `579b7aac8388369dd14c50b47790c57b50317238` (solver), `8b5e2f400cc698f34288885bddb8726a6a63de25` (core giữ binary fallback), `4fcc6771e41df3c6f3d4916e0b144019d2f1fd83` (gỡ test không hợp lệ). Ba workflow trung gian 132/133 bị cancelled bởi commit kế tiếp; workflow #134 (`49566312295`) đang pending trên source cuối tại thời điểm ghi.
- **CHƯA KIỂM THỬ:** Chưa có build/CTest Windows/Linux hoặc benchmark hậu sửa. Chưa khẳng định đã khắc phục time overrun hay cải thiện k. Chờ workflow #134.
- Mục tiêu tiếp theo sau khi CI xanh: chạy lại benchmark 1 giây/block; đo encode time, k, archive bytes, round-trip; nếu còn overrun, profile chính xác bước Big Integer đang chặn deadline. Không được tuyên bố k≤25 hoặc tối ưu toàn cục.


## 68. Tạo nhật ký toán học riêng để nghiên cứu hướng thuật toán mới — 15-12-2026

- **ĐÃ THỰC HIỆN:** Tạo tệp `powerfile_standalone_work/NHAT_KY_TOAN_HOC.md` để lưu riêng các phát biểu, định nghĩa, công thức, chứng minh, phản ví dụ, độ phức tạp và kết quả kiểm chứng toán học.
- **Mục đích:** Người dùng sẽ trình bày hướng giải quyết thuật toán mới; nội dung sẽ được ghi lại và phân tích từng bước trước khi quyết định có cập nhật SPEC hoặc source hay không.
- **NGUYÊN TẮC:** Phân biệt phát biểu người dùng, giả thiết, giả thuyết, kết quả đã chứng minh và kết quả thực nghiệm. Không tự biến ý tưởng chưa xác nhận thành quyết định thiết kế.
- **CHƯA THỰC HIỆN:** Chưa có thuật toán mới, chưa sửa SPEC, source, archive format, encoder hoặc decoder.
- **BƯỚC TIẾP THEO:** Chờ người dùng trình bày ý tưởng; ghi nguyên ý vào nhật ký toán học rồi kiểm tra tính đúng đắn, khả năng bảo toàn dữ liệu, độ phức tạp và tác động đến mã hóa/giải mã.
