        # Điểm vào của kernel: OpenSBI chuyển điều khiển sang S-mode tại 0x80200000.
        # kernel.ld đặt đoạn mã này tại 0x80200000.
        #
        # Có hai đường vào, mỗi đường dựng ngăn xếp riêng theo hartid (a0):
        #   _entry           : boot hart do OpenSBI chọn (có thể là bất kỳ hart nào); a1 = DTB.
        #   _secondary_entry : hart phụ, được SBI HSM hart_start đánh thức (xem main.c).
        # Mỗi hart dùng 4096 byte của stack0 (start.c); số 8 dưới đây phải bằng NCPU (param.h).
        .section .text
        .global _entry
_entry:
        # OpenSBI: a0 = hartid, a1 = dtb. Chỉ dùng t0..t1, giữ nguyên a0/a1.
        li   t0, 8                  # NCPU
        bgeu a0, t0, spin           # hartid >= 8: không có stack, cho ngủ
        la   sp, stack0
        li   t0, 4096
        addi t1, a0, 1
        mul  t0, t0, t1             # t0 = 4096 * (hartid + 1)
        add  sp, sp, t0             # sp = stack0 + 4096*(hartid+1)
        call start                  # start(hartid, dtb); không quay lại
        # spin: nơi hart thừa (hartid >= NCPU) chờ vĩnh viễn.
spin:
        wfi
        j spin

        .global _secondary_entry
_secondary_entry:
        # OpenSBI HSM: a0 = hartid, a1 = opaque
        li   t0, 8
        bgeu a0, t0, spin

        # Mỗi hart sử dụng một stack 4096 byte riêng.
        la   sp, stack0
        li   t0, 4096
        addi t1, a0, 1
        mul  t0, t0, t1
        add  sp, sp, t0

        # Chuyển sang quy trình khởi tạo hart phụ.
        call secondary_start

        j    spin
