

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
