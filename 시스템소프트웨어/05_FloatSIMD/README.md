# 부동소수점 코드와 SIMD 실습 파일 (9장)

같은 네 원소의 곱과 합을 **스칼라**와 **SIMD** 두 방식으로 구현하고, float·double **비교**를 구현합니다. 학부 Linux 서버(x86-64, AVX 지원)를 기준으로 합니다. 개념과 코드 해설은 [NOTES.md](./NOTES.md)에 있습니다.

## 파일 구성 (기능별 분리)

| 파일 | 맡는 기능 |
|---|---|
| `scalar_vector_mul_sum.asm` | 문제 1: 한 원소씩 곱하고 더하기 (`movss`·`mulss`·`addss`) |
| `simd_vector_mul_sum.asm` | 문제 2: 네 원소를 함께 곱하고 수평 합 (`vmulps`·`vhaddps`) |
| `compare.asm` | 문제 3: `compare_floats`(`ucomiss`), `compare_doubles`(`ucomisd`) |
| `main.c` | 단계별 검사 (수업 제공, 수정하지 않음) |
| `build.sh` | 빌드 (수업 제공, 수정하지 않음) |

## 함수 규약

| 함수 | 입력 | 출력 |
|---|---|---|
| `scalar_vector_mul_sum`, `simd_vector_mul_sum` | rdi = a, rsi = b, rdx = result, rcx = sum | result[0..3] 16바이트, *sum 4바이트 (누적 아님) |
| `compare_floats` | xmm0 하위 32비트 = a, xmm1 하위 32비트 = b | eax: 1(a>b), -1(a<b), 0(같음), -2(NaN) |
| `compare_doubles` | xmm0 하위 64비트 = a, xmm1 하위 64비트 = b | 위와 같음 |

## 빌드와 실행

```sh
sh build.sh
./fp_lab env        # sizeof(float)=4 sizeof(double)=8, AVX available: yes
./fp_lab scalar     # PASS scalar (27 checks)
./fp_lab simd       # PASS simd (27 checks)
./fp_lab rounding   # scalar sum = 1, SIMD sum = 0, exact real sum = 2
./fp_lab float      # PASS float (14 checks)
./fp_lab double     # PASS double (16 checks)
./fp_lab all        # PASS all (84 checks)
```

검사 배열은 일부러 16바이트 경계에서 4바이트 어긋나게 놓여 있어 `vmovaps`를 쓰면 `Segmentation fault`가 납니다. 실패하면 `got`은 내 함수의 결과, `want`는 기대 결과입니다.
