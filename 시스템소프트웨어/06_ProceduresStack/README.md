# 함수호출과스택 실습 파일

학부 Linux 서버(x86-64) 기준: Ubuntu 20.04, gcc 9.4, binutils 2.34, nasm 2.14, gdb 9.2.

## 파일

| 파일 | 역할 |
|---|---|
| `SumValsI32_b.asm` | Part 1 · `SumValsI32_b`: 인자 8개(레지스터 6 + 스택 2)의 합 |
| `procs.asm` | Part 2 · `pcount_r`(재귀, rbx 보관) / Part 3 · `call_incr`(지역 변수 주소 넘기기) |
| `SumValsI32_c.asm` | 선택 · 32비트 i386 `SumValsI32_c`: 인자 8개가 모두 스택 |
| `test_sum_vals.c`, `test_sum_vals32.c`, `test_procs.c`, `test_helpers.asm` | 테스트 (수정하지 않음) |
| `reference.c`, `reference_Og.s`, `reference_O1.s` | 컴파일러 결과 비교용 C 함수와 그 출력 |

## 빌드와 실행

```sh
# Part 1
nasm -f elf64 -g -F dwarf SumValsI32_b.asm -o sum.o
gcc -std=c11 -Wall -Wextra -g test_sum_vals.c sum.o -o sum
./sum                       # PASS SumValsI32_b (23 checks)

# Part 2 · 3
nasm -f elf64 -g -F dwarf procs.asm -o procs.o
nasm -f elf64 test_helpers.asm -o test_helpers.o
gcc -std=c11 -Wall -Wextra -g test_procs.c procs.o test_helpers.o -o procs
./procs rec                 # PASS rec (40 checks)
./procs incr                # PASS incr (25 checks)
./procs                     # PASS all (65 checks)

# 선택: 32비트 (gcc-multilib 필요)
nasm -f elf32 SumValsI32_c.asm -o sum32.o
gcc -m32 -g test_sum_vals32.c sum32.o -o sum32
./sum32                     # PASS SumValsI32_c (23 checks)
```

## 컴파일러와 비교

```sh
gcc -Og -S -masm=intel -fno-stack-protector -fno-asynchronous-unwind-tables reference.c -o reference_Og.s
gcc -O1 -S -masm=intel -fno-stack-protector -fno-asynchronous-unwind-tables reference.c -o reference_O1.s
```

검사기가 보는 것: 피호출자 저장 레지스터(`rbx rbp r12-r15`) 보존, 재귀 깊이만큼 스택이 쌓였는지, `call` 직전 `rsp`가 16의 배수인지, `&v1`이 `call_incr`의 스택 프레임 안인지. 개념 정리는 [NOTES.md](./NOTES.md).
