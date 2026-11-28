# 05: 부동소수점 코드와 SIMD

> 표시 규칙: 표시가 없는 내용은 수업 자료(9장 과제 강의·README) 내용이고, **[확장]** 표시는 자료 밖에서 덧붙인 설명입니다.

## 1. XMM 레지스터와 스칼라 / SIMD

- XMM은 128비트 레지스터로 float 4개가 들어갑니다. 각 원소 자리를 **레인(lane)** 이라고 합니다.
- **스칼라**(`ss` = scalar single): 한 명령으로 float 하나를 처리합니다. 예: `movss`, `mulss`, `addss`.
- **SIMD**(`ps` = packed single): 같은 연산을 네 레인에 동시에 적용합니다. 예: `vmulps`.
- **[확장]** 접미사 규칙: `s`/`p`는 scalar/packed, 마지막 `s`/`d`는 single(float)/double. 그래서 `ucomiss`는 float, `ucomisd`는 double 비교입니다. 앞의 `v`는 AVX(VEX) 인코딩으로, 목적지와 원본을 따로 쓰는 3-피연산자 형식을 씁니다.

## 2. 스칼라 곱·합 — `scalar_vector_mul_sum.asm`

```nasm
.loop:
    cmp r8d, 4
    jge .done
    movss xmm0, [rdi + r8*4]     ; a[i]: 주소 = 시작 주소 + 4*i
    movss xmm1, [rsi + r8*4]     ; b[i]
    mulss xmm0, xmm1
    movss [rdx + r8*4], xmm0     ; result[i]
    addss xmm3, xmm0             ; sum += 곱
    inc r8d
    jmp .loop
.done:
    movss [rcx], xmm3            ; *sum: 4바이트만
    ret
```

- float는 4바이트라서 인덱스 배율이 4입니다(정수 배열의 `[rdi + rcx*4]`와 같은 모양).
- `movss`를 메모리에 쓰면 하위 float 하나(4바이트)만 저장합니다. 덧셈 순서는 `(((0+p0)+p1)+p2)+p3`입니다.

## 3. SIMD 곱·합 — `simd_vector_mul_sum.asm`

```nasm
    vmovups xmm0, [rdi]          ; a[0..3]
    vmovups xmm1, [rsi]          ; b[0..3]
    vmulps  xmm2, xmm0, xmm1     ; [p0, p1, p2, p3]
    vmovups [rdx], xmm2          ; result[0..3] (16바이트)
    vhaddps xmm3, xmm2, xmm2     ; [p0+p1, p2+p3, p0+p1, p2+p3]
    vhaddps xmm3, xmm3, xmm3     ; [s, s, s, s]
    vmovss  [rcx], xmm3          ; *sum: 하위 float 하나 (4바이트)
```

- `vmovups`는 16바이트 정렬을 요구하지 않습니다. `vmovaps`는 정렬되지 않은 주소에서 예외가 납니다.
- 수평 합은 **같은 레지스터 안의 이웃 원소를 더하는 것**입니다. 두 원본에 같은 레지스터를 주면 두 번 만에 네 레인이 모두 합 s가 됩니다.
- 합은 별도 레지스터(xmm3)에 둬서 result로 저장한 곱(xmm2)을 망가뜨리지 않습니다.
- *sum에 `vmovups`로 16바이트를 쓰면 주변 메모리 12바이트를 덮습니다.
- **[확장]** `vhaddps d, a, b`의 결과는 `[a0+a1, a2+a3, b0+b1, b2+b3]`입니다. 그래서 SIMD 덧셈 순서는 `(p0+p1)+(p2+p3)`가 됩니다.

## 4. 덧셈 순서가 결과를 바꾼다 — `./fp_lab rounding`

입력 a = [2^26, 1, −2^26, 1], b = [1, 1, 1, 1], 기본 반올림(최근접 짝수).

| 방식 | 계산 | 결과 |
|---|---|---|
| 스칼라 | `(((0+2^26)+1)+(−2^26))+1` | 1 |
| SIMD | `(2^26+1)+(−2^26+1)` | 0 |
| 실수 | — | 2 |

- 스칼라: `2^26 + 1`에서 1이 반올림으로 사라지고(→ 2^26), 마지막 `0 + 1`만 남습니다.
- SIMD: `p0+p1 = 2^26 + 1`과 `p2+p3 = −2^26 + 1` 두 덧셈에서 1이 모두 사라져 0이 됩니다.
- **[확장]** 왜 사라지나: float 가수는 23비트라서 [2^26, 2^27) 구간의 인접 값 간격은 2^(26−23) = 8, [2^25, 2^26) 구간은 4입니다. 1은 간격의 절반보다 작아 가장 가까운 값(±2^26)으로 반올림됩니다.
- **[확장]** 부동소수점 덧셈은 결합법칙이 성립하지 않습니다. 그래서 gcc는 `-ffast-math` 같은 옵션 없이는 반복 합을 SIMD 수평 합으로 바꾸지 않습니다(9-1 최적화 강의의 "반올림 순서가 결과를 바꿈"과 연결).

## 5. 부동소수점 비교 — `compare.asm`

`ucomiss`/`ucomisd`는 결과를 ZF·PF·CF에 남깁니다.

| 관계 | ZF | PF | CF | 반환값 |
|---|---|---|---|---|
| a > b | 0 | 0 | 0 | 1 |
| a < b | 0 | 0 | 1 | -1 |
| a = b | 1 | 0 | 0 | 0 |
| unordered (NaN) | 1 | 1 | 1 | -2 |

```nasm
compare_floats:
    ucomiss xmm0, xmm1           ; compare_doubles는 ucomisd
    jp .unordered                ; PF=1 → NaN, 가장 먼저
    jb .less                     ; CF=1 → a < b
    ja .greater                  ; CF=0, ZF=0 → a > b
    mov eax, 0                   ; 남은 경우 ZF=1 → 같음
    ret
.unordered:
    mov eax, -2
    ret
.less:
    mov eax, -1
    ret
.greater:
    mov eax, 1
    ret
```

- **NaN을 먼저 거르는 이유:** NaN이면 ZF·PF·CF가 모두 1이라, PF를 먼저 보지 않으면 `jb`는 "작음", `je`는 "같음"으로 잘못 판정합니다.
- 비교와 분기 사이에 `xor eax, eax`처럼 플래그를 바꾸는 명령을 넣지 않습니다. `mov`는 플래그를 바꾸지 않습니다.
- double을 float로 바꾸면 1과 1 + 2^−40이 같아지므로 `compare_doubles`는 반드시 `ucomisd`를 씁니다.
- +0과 −0은 같다고 판정되고(ZF=1), ±무한대는 보통 수처럼 대소가 정해집니다.
- **[확장]** 왜 `jl/jg`가 아니라 `jb/ja`인가: `ucomis*`는 OF·SF를 0으로 만들기 때문에 SF≠OF를 보는 `jl`은 절대 뛰지 않고, `jg`는 "같지 않음"이면 항상 뜁니다. 부동소수점 비교 결과는 CF로 나오므로 unsigned 계열(`jb`/`ja`/`jbe`/`jae`)을 씁니다.
- **[확장]** `.unordered`처럼 점(.)으로 시작하는 NASM 지역 레이블은 바로 앞 전역 레이블에 속합니다. 그래서 두 함수에 같은 이름을 써도 `compare_floats.unordered`, `compare_doubles.unordered`로 구분됩니다.
- **[확장]** `ucomis*`와 `comis*`의 차이: quiet NaN을 만나면 `ucomis*`는 예외(invalid)를 올리지 않고 `comis*`는 올립니다. C의 `<`, `>` 비교는 보통 `comis*`나 `ucomis*`로 번역됩니다.

## 6. 증상별 확인

| 증상 | 먼저 볼 것 |
|---|---|
| `Illegal instruction` | `ud2`가 남음, 또는 AVX 없음 |
| `Segmentation fault` | `vmovaps` 사용, 주소 계산, 쓰기 크기 |
| `*sum` 실패 | 0 초기화, 네 원소 모두 합산, 기존 *sum에 누적했는가 |
| `untouched` 실패 | result·sum 앞뒤까지 덮어썼는가 |
| NaN만 실패 | PF를 가장 먼저 검사하는가 |
