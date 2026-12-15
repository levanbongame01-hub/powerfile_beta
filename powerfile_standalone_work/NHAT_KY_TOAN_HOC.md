# NHẬT KÝ TOÁN HỌC — POWERFILE

> Mục đích: ghi lại các giả thiết, định nghĩa, phép biến đổi, chứng minh, phản ví dụ, độ phức tạp và kết quả kiểm chứng toán học phục vụ thiết kế thuật toán PowerFile.
>
> **Nguyên tắc:** Đây là sổ ghi chép nghiên cứu. Nội dung người dùng mới nêu được ghi là `CHƯA XÁC NHẬN` cho đến khi làm rõ. Không tự suy diễn thành quyết định kiến trúc hoặc thay đổi SPEC. Phân biệt rõ lập luận đã chứng minh, giả thuyết, ví dụ số và kết quả thực nghiệm.
>
> **Trạng thái ban đầu — 15-12-2026:** Đã tạo sổ. Chưa ghi nhận thuật toán mới; đang chờ người dùng trình bày hướng giải quyết.

## Cấu trúc mỗi ghi chép

Mỗi ý tưởng sẽ được ghi theo các mục phù hợp:

1. **Phát biểu của người dùng** — giữ nguyên ý nghĩa, không tự sửa thành phương pháp khác.
2. **Định nghĩa và ký hiệu** — miền đầu vào, đầu ra, điều kiện và giả thiết.
3. **Lập luận toán học** — biến đổi, công thức và chứng minh; nêu rõ phần nào chưa chứng minh.
4. **Ví dụ / phản ví dụ** — kiểm tra các trường hợp nhỏ, biên và trường hợp bất lợi.
5. **Tính đúng đắn** — điều kiện bảo toàn giá trị và khả năng khôi phục chính xác.
6. **Độ phức tạp** — thời gian, bộ nhớ, số phép toán và các giới hạn.
7. **Đối chiếu thuật toán hiện tại** — khác biệt với cách phân rã tổng lũy thừa đang có, nếu liên quan.
8. **Trạng thái** — `ĐÃ CHỨNG MINH`, `GIẢ THUYẾT`, `CHƯA ĐỦ DỮ KIỆN`, hoặc `BỊ BÁC BỎ`.

## Nhật ký nghiên cứu

### 00. Khởi tạo — 15-12-2026

- **ĐÃ THỰC HIỆN:** Tạo nhật ký toán học độc lập để tiếp nhận và phân tích hướng thuật toán mới do người dùng trình bày.
- **CHƯA CÓ THUẬT TOÁN MỚI:** Chưa xác định công thức biểu diễn, phép toán nền tảng, hàm mục tiêu hoặc quy tắc mã hóa mới.
- **CHƯA THAY ĐỔI SPEC / SOURCE:** Không thay đổi đặc tả, định dạng archive, encoder, decoder hoặc solver hiện tại.
- **Bước tiếp theo:** Ghi lại đầy đủ ý tưởng người dùng cung cấp; phân tích và kiểm tra toán học trước khi đề xuất triển khai.
