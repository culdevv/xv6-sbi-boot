"""Tiện ích dùng chung cho các bài kiểm thử: chạy QEMU, đọc output, ghi kết quả."""
import datetime
import os
import queue
import re
import signal
import subprocess
import threading
import time

RESULTS = []             # kết quả PASS/FAIL của mọi check(); run_tests.py dùng để tính mã thoát
LOGDIR = "test-results"  # mỗi phiên QEMU ghi log vào thư mục này


def check(name, ok):
    """In PASS/FAIL cho một phép kiểm tra và ghi lại kết quả."""
    print(("PASS: " if ok else "FAIL: ") + name, flush=True)
    RESULTS.append(bool(ok))


def quick():
    """GitHub Actions đặt sẵn biến CI; dùng để giảm cấu hình và số lần lặp."""
    return bool(os.environ.get("CI"))


class Qemu:
    """Một phiên `make qemu` chạy nền; một luồng riêng đọc output.

    - expect(pattern, timeout): chờ regex trong output chưa xử lý (buf). Khi khớp, last là
      phần buf tính đến chỗ khớp; trả về None nếu hết giờ.
    - transcript: toàn bộ output từ đầu phiên.
    - Luôn gọi close() (try/finally) để dừng QEMU và đóng log.
    """

    def __init__(self, cpus, tag="run", mem="128M", cwd=None, extra=None):
        os.makedirs(LOGDIR, exist_ok=True)
        stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S-%f")
        self.log = open(f"{LOGDIR}/{tag}-cpus{cpus}-{stamp}.log", "w")
        cmd = ["make", "-s", "qemu", f"CPUS={cpus}", f"MEM={mem}"] + (extra or [])
        self.t0 = time.perf_counter()
        self.p = subprocess.Popen(
            cmd, cwd=cwd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, start_new_session=True)
        self.q = queue.Queue()
        self.buf = ""
        self.last = ""
        self.transcript = ""
        self.reader = threading.Thread(target=self._read, daemon=True)
        self.reader.start()

    def _read(self):
        for chunk in iter(lambda: self.p.stdout.read1(4096), b""):
            text = chunk.decode(errors="replace")
            self.transcript += text
            try:
                self.log.write(text)
                self.log.flush()
            except ValueError:      # log đã đóng: bỏ qua, không làm chết luồng
                pass
            self.q.put(text)

    def expect(self, pattern, timeout):
        end = time.time() + timeout
        while True:
            m = re.search(pattern, self.buf)
            if m:
                self.last = self.buf[:m.end()]
                self.buf = self.buf[m.end():]
                return m
            left = end - time.time()
            if left <= 0:
                return None
            try:
                self.buf += self.q.get(timeout=left)
            except queue.Empty:
                return None

    def unique(self, pattern):
        return set(re.findall(pattern, self.transcript))

    def wait_unique(self, pattern, n, timeout):
        end = time.time() + timeout
        while time.time() < end:
            if len(self.unique(pattern)) >= n:
                return True
            time.sleep(0.5)
        return len(self.unique(pattern)) >= n

    def send(self, s):
        self.p.stdin.write(s.encode())
        self.p.stdin.flush()

    def wait_exit(self, timeout):
        try:
            return self.p.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            return None

    def close(self):
        try:
            os.killpg(self.p.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        self.p.wait()
        self.reader.join(timeout=5)   # chờ luồng đọc xử lý hết dữ liệu còn lại
        self.log.close()
