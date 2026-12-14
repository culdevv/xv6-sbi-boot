# BÁO CÁO ĐỒ ÁN XV6-SBI-BOOT

## THÔNG TIN NHÓM

- Tên đề tài: Xây dựng và mở rộng cơ chế khởi động xv6 trên RISC-V sử dụng SBI
- Thành viên: A, B, C
- Người thực hiện vai trò C: Trương Đình Thanh
- Thời gian thực hiện: [Bổ sung]
- Giảng viên hướng dẫn: [Bổ sung]

---

# MỤC LỤC

1. Giới thiệu và mục tiêu
2. Nền tảng lý thuyết
3. Thiết kế hệ thống
4. Cài đặt các yêu cầu R1-R7
5. Kiểm thử
6. Đo lường và đánh giá
7. Hạn chế và hướng phát triển
8. Quản lý dự án
9. Đóng góp của các thành viên
10. Tài liệu tham khảo

---

# CHƯƠNG 1. GIỚI THIỆU VÀ MỤC TIÊU

Người viết: C
Số trang dự kiến: 1

## 1.1. Giới thiệu đề tài

[Trình bày tổng quan xv6, kiến trúc RISC-V và vấn đề khởi động hệ điều hành.]

## 1.2. Vấn đề cần giải quyết

[Trình bày các hạn chế của cơ chế boot ban đầu và nhu cầu mở rộng.]

## 1.3. Mục tiêu

[Trình bày mục tiêu kỹ thuật của dự án.]

## 1.4. Phạm vi thực hiện

[Trình bày phạm vi các yêu cầu R1-R7.]

# CHƯƠNG 2. NỀN TẢNG LÝ THUYẾT

Người viết: A (khởi động), B (SBI)
Số trang dự kiến: 2

## 2.1. Kiến trúc xv6 gốc

## 2.2. Kiến trúc RISC-V và các privilege modes

### 2.2.1. Machine mode
### 2.2.2. Supervisor mode
### 2.2.3. User mode

## 2.3. Supervisor Binary Interface (SBI)

## 2.4. OpenSBI

## 2.5. Cơ chế chuyển quyền điều khiển khi khởi động

# CHƯƠNG 3. THIẾT KẾ HỆ THỐNG

Người điều phối: C
Người đóng góp sơ đồ: A, B, C
Số trang dự kiến: 2

## 3.1. Kiến trúc tổng thể

![Kiến trúc tổng thể](img/fig-test-architecture.png)

## 3.2. Boot sequence

![Boot sequence](img/fig-boot-sequence.png)

## 3.3. Memory map

![Memory map](img/fig-memory-map.png)

## 3.4. Hart state machine

![Hart state machine](img/fig-hart-state-machine.png)

## 3.5. Luồng gọi SBI

![SBI call flow](img/fig-sbi-call-flow.png)

## 3.6. Luồng ngắt đồng hồ

![Timer interrupt flow](img/fig-timer-interrupt.png)

## 3.7. Luồng halt

![Halt flow](img/fig-halt-flow.png)

## 3.8. Luồng phân tích DTB

![DTB parse flow](img/fig-dtb-parse-flow.png)

## 3.9. Kiến trúc kiểm thử

[Mô tả cách tổ chức test và luồng kiểm thử.]

# CHƯƠNG 4. CÀI ĐẶT CÁC YÊU CẦU R1-R7

Người viết:
- A: R1, R2, R7
- B: R3, R4, R6
- C: R5 và DTB

Số trang dự kiến: 4

## 4.1. Yêu cầu R1

[Mục tiêu, file, hàm, cách triển khai, kết quả.]

## 4.2. Yêu cầu R2

[Mục tiêu, file, hàm, cách triển khai, kết quả.]

## 4.3. Yêu cầu R3

[Mục tiêu, file, hàm, cách triển khai, kết quả.]

## 4.4. Yêu cầu R4

[Mục tiêu, file, hàm, cách triển khai, kết quả.]

## 4.5. Yêu cầu R5 và Device Tree Blob

[Mục tiêu, cấu trúc DTB, parser, các hàm triển khai.]

## 4.6. Yêu cầu R6

[Mục tiêu, file, hàm, cách triển khai, kết quả.]

## 4.7. Yêu cầu R7

[Mục tiêu, file, hàm, cách triển khai, kết quả.]

## 4.8. Invariant và cơ chế đồng bộ

[Mô tả các bất biến về boot, hart, DTB, bộ nhớ và spinlock.]

# CHƯƠNG 5. KIỂM THỬ

Người viết: A
Số trang dự kiến: 3

## 5.1. Môi trường kiểm thử

## 5.2. Danh sách test case

## 5.3. Ma trận kiểm thử CPUS

## 5.4. Kiểm thử với các cấu hình bộ nhớ

## 5.5. Stress test

## 5.6. Kiểm tra memory leak

## 5.7. Tổng hợp kết quả PASS/FAIL

# CHƯƠNG 6. ĐO LƯỜNG VÀ ĐÁNH GIÁ

Người viết: B
Số trang dự kiến: 3

## 6.1. Phương pháp đo lường

## 6.2. Các chỉ số đo

## 6.3. Kết quả benchmark

## 6.4. Biểu đồ kết quả

## 6.5. So sánh với xv6 gốc

## 6.6. Phân tích và nhận xét

# CHƯƠNG 7. HẠN CHẾ VÀ HƯỚNG PHÁT TRIỂN

Người viết: C
Số trang dự kiến: 1

## 7.1. Hạn chế hiện tại

## 7.2. Hướng phát triển

# CHƯƠNG 8. QUẢN LÝ DỰ ÁN

Người viết: C
Số trang dự kiến: 1,5

## 8.1. Phương pháp Scrum

## 8.2. Phân chia công việc và Sprint

## 8.3. Quản lý công việc bằng Jira

## 8.4. Burndown chart

## 8.5. Tổng kết các tuần thực hiện

# CHƯƠNG 9. ĐÓNG GÓP CỦA CÁC THÀNH VIÊN

Người viết: Cả nhóm
Người tổng hợp: C
Số trang dự kiến: 1

## 9.1. Thống kê commit

## 9.2. Thống kê dòng code

## 9.3. Danh sách Pull Request và Jira

## 9.4. Các file và chức năng chính

## 9.5. Hoạt động review và hỗ trợ thành viên

# CHƯƠNG 10. TÀI LIỆU THAM KHẢO

Người viết: C
Số trang dự kiến: 0,5

## 10.1. Tài liệu kỹ thuật

## 10.2. Tài liệu RISC-V và SBI

## 10.3. Nguồn mã nguồn được tái sử dụng

---

# PHỤ LỤC

- Log kiểm thử.
- Bảng số liệu benchmark.
- Danh sách commit.
- Các bằng chứng triển khai.
