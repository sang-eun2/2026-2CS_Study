# 링킹 실습 파일 (11장)

`main.c`와 `sum.c` 두 파일에서 시작해 **심벌 해석 → 재배치 → 정적·동적 라이브러리 → PIE/ASLR**까지 한 번에 따라간다.
수업 슬라이드는 학부 서버(Ubuntu 20.04, gcc 9.4) 출력이고, `build_output.txt`는 gcc 15 / binutils 2.46 출력이다. 주소·오프셋 숫자는 컴파일러 버전마다 다르지만 **계산 방법은 같다**.

## 파일

| 파일 | 보여 주는 것 |
|---|---|
| `main.c`, `sum.c`, `max.c` | 관통 예제: `U sum` ↔ `T sum`, `static int calls` → `b`, 라이브러리에 묶이지만 안 쓰이는 `max` |
| `funcptr.c` | 직접 호출 `e8 rel32` vs 함수 포인터 호출 `ff d0` (`call *%rax`) |
| `where.c` | PIE 실행 파일: 배치 주소(nm) vs 실행 주소(실행마다 바뀜, ASLR) |
| `symbols/a.c`, `b.c`, `a_extern.c`, `a_global.c` | 같은 이름 `x`, `f`가 두 파일에: static이면 공존(33), extern이면 연결(44), 둘 다 전역이면 `multiple definition` |
| `header/g_bad.h`, `g.h`, `a.c`, `b.c` | 헤더에 정의를 두면 중복 정의, 선언(`extern`)만 두면 해결 |
| `common/c1.c`, `c2.c` | 초기값 없는 전역 `int y;`: `-fcommon`이면 COMMON(C)으로 합침, `-fno-common`(GCC 10+ 기본)이면 오류 |
| `sections/bss.c` | `.data`(초기값 저장) vs `.bss`(크기만 기록): 1 MB 배열이어도 `.o`는 약 1.5 KB |
| `build.sh` | 위 실습 11단계를 순서대로 실행 (결과물은 `out/` 아래, 저장소에는 올리지 않음) |
| `build_output.txt` | `build.sh` 실행 결과 예시 |

## 실행

```sh
sh build.sh            # x86-64 Linux, gcc, binutils(nm objdump readelf ar size), ldd
```

단계별로 직접 해 보려면:

```sh
gcc -c main.c sum.c max.c
nm main.o                         # D array / T main / U sum
gcc -o prog main.o                # undefined reference to `sum' (링크 단계 오류)
objdump -d main.o | grep call     # e8 00 00 00 00 : 거리 칸이 비어 있음
objdump -r main.o                 # R_X86_64_PLT32 sum-0x4 : 링커에게 남긴 메모
gcc -o prog main.o sum.o
objdump -d prog | grep '<sum>'    # e8 02 00 00 00 : sum − 다음 명령 = +2

ar rcs libsum.a sum.o max.o && gcc -o prog main.o -L. -lsum   # 정적: nm prog → T sum (max 없음)
gcc -shared -fPIC -o libsum.so sum.c && gcc -o prog main.o -L. -lsum
LD_LIBRARY_PATH=. ./prog; echo $?                              # 동적: nm prog → U sum, 결과 3
```

> `libsum.a`와 `libsum.so`가 같은 디렉터리에 있으면 `-lsum`은 `.so`를 고른다. 그래서 `build.sh`는 `out/static`, `out/shared`로 나눈다.

개념 정리는 [NOTES.md](./NOTES.md).
