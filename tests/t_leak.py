"""T28: số trang vật lý trống (free_pages) và số inode trống (free_inodes) từ
user/kinfotest không đổi sau `usertests -q` (CPUS=4). Đổi định dạng output của
kinfotest thì phải sửa regex ở đây.
"""
import os
import re
import subprocess
import time
from lib import Qemu, check


def fresh_fs():
    """Tạo filesystem sạch, không phụ thuộc test chạy trước."""
    if os.path.exists("fs.img"):
        os.remove("fs.img")
    subprocess.run(["make", "-s", "fs.img"], check=True)


def free_counts(q):
    """Chạy kinfotest, trả về (free_pages, free_inodes) hoặc None. Thử lại tối đa 3 lần."""
    for _ in range(3):
        q.send("kinfotest\n")
        if q.expect(r"\$ ", 30) is None:
            return None
        if "exec kinfotest failed" in q.last:
            time.sleep(1)               # exec thất bại: đợi rồi thử lại
            continue
        mp = re.search(r"free_pages\s*=\s*(\d+)", q.last)
        mi = re.search(r"free_inodes\s*=\s*(\d+)", q.last)
        if mp and mi:
            return int(mp.group(1)), int(mi.group(1))
        return None
    return None


def run():
    name = "T28 free page and inode counts unchanged after usertests -q"
    fresh_fs()
    q = Qemu(4, "leak")
    try:
        if not q.expect(r"\$ ", 60):
            print("  boot không tới dấu $")
            check(name, False)
            return
        time.sleep(1)
        free_counts(q)                  # lần làm nóng, bỏ kết quả
        before = free_counts(q)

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
        # usertests -q (xv6 gốc) cố tình để lại 4 file trên / không unlink.
        # Dọn riêng từng file (user/rm.c dừng ở lỗi đầu tiên) trước khi đo free_inodes.
        for fname in ("stopforking", "x", "bigarg-ok", "junk"):
            q.send(f"rm {fname}\n")
            q.expect(r"\$ ", 15)
        time.sleep(2)                   # cho tiến trình zombie được dọn
        free_counts(q)
        after = free_counts(q)

        if before is None or after is None:
            print(f"  không đọc được số đếm: before={before} after={after}")
            check(name, False)
            return
        bp, bi = before
        ap, ai = after
        print(f"  free pages before={bp} after={ap}; free inodes before={bi} after={ai}")
        if bp != ap:
            print(f"  lệch {bp - ap} trang")
        if bi != ai:
            print(f"  lệch {bi - ai} inode")
        ok = (bp >= 1000 and bi > 0 and bp == ap and bi == ai)
        check(name, ok)
    finally:
        q.close()
