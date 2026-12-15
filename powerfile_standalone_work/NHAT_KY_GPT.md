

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
