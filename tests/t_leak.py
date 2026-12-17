"""T28: số trang vật lý trống (user/kinfotest, dòng \"free_pages = N\") không đổi sau
`usertests -q` (CPUS=4). Đổi định dạng output của kinfotest thì phải sửa regex ở đây.
"""
import os
import subprocess
import time
from lib import Qemu, check


def fresh_fs():
    """Tạo filesystem sạch, không phụ thuộc test chạy trước."""
    if os.path.exists("fs.img"):
        os.remove("fs.img")
    subprocess.run(["make", "-s", "fs.img"], check=True)


def free_pages(q):
    """Chạy kinfotest, trả về số trang trống (int) hoặc None. Thử lại tối đa 3 lần."""
    for _ in range(3):
        q.send("kinfotest\n")
        m = q.expect(r"free_pages\s*=\s*(\d+)\r?\n|exec kinfotest failed", 30)
        if m is None:
            return None
        q.expect(r"\$ ", 30)            # chờ dấu nhắc trước lệnh kế tiếp
        if m.group(1) is not None:
            return int(m.group(1))
        time.sleep(1)                   # exec thất bại: đợi rồi thử lại
    return None


def run():
    name = "T28 free page count unchanged after usertests -q"
    fresh_fs()
    q = Qemu(4, "leak")
    try:
        if not q.expect(r"\$ ", 60):
            print("  boot không tới dấu $")
            check(name, False)
            return
        time.sleep(1)
        free_pages(q)                   # lần làm nóng, bỏ kết quả
        before = free_pages(q)

        q.send("usertests -q\n")
        result = q.expect(r"ALL TESTS PASSED|SOME TESTS FAILED", 1200)
        if result is None or result.group(0) != "ALL TESTS PASSED":
            print("  usertests -q thất bại hoặc không kết thúc đúng hạn")
            lines = q.transcript.replace("\r", "").splitlines()
            for line in lines[-15:]:
                print(" ", line)
            check(name, False)
            return
        q.expect(r"\$ ", 30)
        time.sleep(2)                   # cho tiến trình zombie được dọn
        free_pages(q)
        after = free_pages(q)

        print(f"  free pages before={before} after={after}")
        if before is not None and after is not None and before != after:
            print(f"  lệch {before - after} trang")
        if before is None or after is None or before < 1000:
            print("  số trang đọc được không hợp lý (kỳ vọng hàng chục nghìn)")
            check(name, False)
            return
        check(name, before is not None and before == after)
    finally:
        q.close()
