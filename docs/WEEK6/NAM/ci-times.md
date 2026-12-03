# Thời gian CI (ngân sách: dưới 10 phút)

Nguồn: GitHub → Actions → workflow `test`. Giờ theo GMT+7.
Cột "Thời gian" là thời lượng của lần chạy hiển thị trên trang Actions.

| Run | Ngày giờ | Sự kiện / nhánh | Nội dung | Thời gian | Kết quả |
|---|---|---|---|---|---|
| #286 | 01/12 14:10 | push, `main` | Merge PR #59 (DTB parser) | 56s | xanh |
| #285 | 01/12 14:05 | push, `main` | Merge PR #58 (kinfo) | 46s | xanh |
| #284 | 01/12 04:19 | PR #59 | T6-C2: DTB/FDT parser | 49s | xanh |
| #283 | 01/12 04:17 | push, `feat/PROJ-C2-dtb-parser` | PROJ-C2: DTB parser | 1m 18s | xanh |
| #282 | 30/11 20:37 | PR #58 (synchronize) | T6-C1: kinfo | 46s | xanh |
| #281 | 30/11 20:37 | push, `feat/PROJ-C1-kinfo` | Refactor install step | 1m 43s | xanh |
| #280 | 30/11 20:34 | push, `feat/PROJ-C1-kinfo` | Enhance installation steps | không hiển thị | đỏ |
| #279 | 30/11 20:22 | PR #58 (opened) | T6-C1: kinfo | 1m 12s | xanh |
| #278 | 30/11 20:21 | push, `feat/PROJ-C1-kinfo` | PROJ-C1: kinfo | 3m 33s | đỏ |
| #277 | 30/11 20:02 | push, `main` | Merge PR #57 (T6-B1) | 2m 59s | đỏ |
| #276 | 28/11 16:29 | PR #57 | T6-B1: stock xv6 baseline | 57s | xanh |
| #275 | 28/11 16:29 | push, `docs/T6-B1-stock-xv6` | T6-B1 | 1m 01s | xanh |
| #274 | 28/11 16:26 | push, `docs/T6-B1-stock-xv6` | Midterm test logs | 45s | xanh |
| #273 | 27/11 23:05 | push, `midterm` | Midterm test logs | 45s | xanh |

## Tổng kết (14 lần gần nhất)

- Lần xanh: 11. Thời gian từ 45s đến 1m 43s, trung bình khoảng 1 phút.
- Lần đỏ: 3 (#277, #278, #280). Lần lâu nhất là #278, 3m 33s.
- Mọi lần chạy đều **dưới 10 phút**, đạt ngân sách.
- Lần đỏ #278 và #280 xảy ra ở bước cài đặt của workflow (nhìn theo commit sửa
  ngay sau đó: "Enhance installation steps", "Refactor install step"), đã xanh lại từ #281.
- Lần đỏ #277 trên `main` (merge PR #57) đã được các lần chạy xanh trên `main` (#285, #286) thay thế.

## Ghi chú

- Số test mà CI chạy tại #286: <điền từ log, ví dụ 18/18>.
- Sau khi merge PR L4 và đủ 28 mã test, thêm hàng mới và so sánh với bảng này.
- Quy tắc giữ CI dưới 10 phút: test nhanh nằm trong `t_*.py`; test lâu (`usertests`,
  `grind`, leak, 50 lần boot) nằm trong `f_*.py` và chỉ chạy bằng `make test-full`;
  trên CI dùng `quick()` để giảm cấu hình và số lần lặp.
