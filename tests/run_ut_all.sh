#!/bin/bash
# Chạy usertests (--full f_regress) lặp 10 lần, lần lượt CPUS=1 rồi CPUS=4.
# Kết quả: test-results/ut-cpus<N>.out; mốc thời gian: test-results/ut-all.out
# (có dòng "ALL DONE" khi xong). Mỗi lượt mất khoảng 30 phút; chạy nền, cắm sạc,
# không gập nắp máy:
#   nohup systemd-inhibit --what=sleep:idle --why="usertests" tests/run_ut_all.sh \
#     > /dev/null 2>&1 &
cd "$(dirname "$0")/.." || exit 1
mkdir -p test-results
for c in 1 4; do
  echo "START CPUS=$c $(date)" >> test-results/ut-all.out
  USERTESTS_CPUS=$c USERTESTS_REPEAT=10 GRIND_SECONDS=60 \
    python3 tests/run_tests.py --full f_regress >> test-results/ut-cpus$c.out 2>&1
  echo "END CPUS=$c exit=$? $(date)" >> test-results/ut-all.out
done
echo "ALL DONE $(date)" >> test-results/ut-all.out
