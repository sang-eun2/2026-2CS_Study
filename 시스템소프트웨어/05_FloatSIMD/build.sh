#!/bin/sh
# 매번 소스를 다시 빌드한다. 실패하면 즉시 멈추고 실행하지 않는다.
set -eu
cd "$(dirname "$0")"
if [ "$(uname -s)" != Linux ] || [ "$(uname -m)" != x86_64 ]; then
    echo '환경 확인: 학부 Linux x86-64 서버에서 실행하십시오.' >&2
    exit 2
fi
for tool in nasm gcc; do
    command -v "$tool" >/dev/null 2>&1 || {
        echo "환경 확인: $tool 명령이 없습니다. 서버 안내를 확인하십시오." >&2
        exit 2
    }
done
nasm -f elf64 -g -F dwarf scalar_vector_mul_sum.asm -o scalar.o
nasm -f elf64 -g -F dwarf simd_vector_mul_sum.asm -o simd.o
nasm -f elf64 -g -F dwarf compare.asm -o compare.o
gcc -std=c11 -Wall -Wextra -g main.c scalar.o simd.o compare.o -o fp_lab
echo 'BUILD OK: ./fp_lab env 로 환경부터 확인하십시오.'
