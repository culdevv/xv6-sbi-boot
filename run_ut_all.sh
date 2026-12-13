#!/bin/bash
cd ~/xv6-sbi-boot || exit 1
for c in 1 4; do
  echo "START CPUS=$c $(date)" >> test-results/ut-all.out
  USERTESTS_CPUS=$c USERTESTS_REPEAT=10 GRIND_SECONDS=60 \
    python3 tests/run_tests.py --full f_regress >> test-results/ut-cpus$c.out 2>&1
  echo "END CPUS=$c exit=$? $(date)" >> test-results/ut-all.out
done
echo "ALL DONE $(date)" >> test-results/ut-all.out
