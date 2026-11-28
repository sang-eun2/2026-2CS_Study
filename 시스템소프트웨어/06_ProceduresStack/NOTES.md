# 06: 함수 호출과 스택

함수 하나를 세 방향에서 본다: **받기**(인자가 어디 있나) → **부르기**(호출 동안 값을 어떻게 지키나) → **넘기기**(지역 변수의 주소를 넘기려면).

## 1. 인자 위치 — `SumValsI32_b` (System V AMD64 ABI)

| 인자 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| x86-64 | edi | esi | edx | ecx | r8d | r9d | `[rbp+16]` | `[rbp+24]` |
| i386 | `[ebp+8]` | `+12` | `+16` | `+20` | `+24` | `+28` | `+32` | `+36` |

```nasm
SumValsI32_b:
    push rbp                    ; rbp는 피호출자 저장 → 쓰기 전에 보관
    mov rbp, rsp                ; [rbp]=이전 rbp, [rbp+8]=복귀 주소, [rbp+16]=a7, [rbp+24]=a8
    mov eax, edi
    add eax, esi                ; … edx ecx r8d r9d
    add eax, dword [rbp+16]     ; 값은 4바이트(dword), 칸 간격은 8바이트
    add eax, dword [rbp+24]
    pop rbp
    ret
```

- 진입 직후엔 `[rsp]`=복귀 주소, a7=`[rsp+8]`, a8=`[rsp+16]`. `push rbp`로 기준이 8 내려가 `+16`/`+24`가 된다.
- 흔한 실수: `[rbp+8]`(복귀 주소)을 읽으면 크래시 없이 **합만 틀림**.
- x86-64 스택 인자는 int32여도 8바이트 칸, i386은 int 크기 4바이트 간격.

GDB(입력 1…8): 진입 직후 `x/wd $rsp+8`=7, `$rsp+16`=8 → `si` 2번 뒤 rsp가 8 감소, rbp=rsp, `x/wd $rbp+16`=7 → `ret` 직전 eax=36, rbp 복원.

## 2. 호출 동안 값 지키기 — `pcount_r` (재귀)

```nasm
pcount_r:
    test rdi, rdi       ; 64비트 전체 (edi만 보면 상위 비트 놓침)
    je .zero
    push rbx            ; ① 호출자의 rbx 보관  ② rsp≡8 → 0 (mod 16), 바로 call 가능
    mov rbx, rdi
    and ebx, 1          ; x & 1: 재귀 call 뒤에도 필요한 값
    shr rdi, 1          ; unsigned → shr (sar이면 0x8000…에서 무한 재귀)
    call pcount_r
    add rax, rbx
    pop rbx
    ret
.zero:
    xor eax, eax
    ret
```

- **왜 rbx?** 호출자 저장 레지스터(rcx 등)는 다음 호출이 덮어써도 된다 → `pcount_r(2)`가 2를 반환. 피호출자 저장 레지스터는 모든 함수가 `push/pop`으로 되돌려 주므로 call 뒤에도 그대로.
- x=0 진입 시점 `x/9xg $rsp`: **복귀 주소 5개와 저장한 rbx 4개가 번갈아** 쌓인다. 맨 아래 rbx는 호출자(검사기)의 값.
- 복귀 직후 (rax, rbx): `pcount_r(11)` → (0,1) → (1,0) → (1,1) → (2,1), 최종 3. 복귀마다 rsp +16.

## 3. 주소 넘기기 — `call_incr`

```nasm
call_incr:
    sub rsp, 24         ; 24 + 복귀 주소 8 = 32 → call 직전 rsp 16의 배수
    mov [rsp+8], rdi    ; v1 = v (주소가 필요하면 레지스터가 아니라 메모리에)
    lea rdi, [rsp+8]    ; rdi = &v1 (lea는 주소만 계산)
    call incr           ; rax = v2 (= 이전 v1), *(&v1) += d
    add rax, [rsp+8]    ; v1은 call 뒤 메모리에서 다시 읽음
    add rsp, 24
    ret
```

| 틀린 구현 | 결과 |
|---|---|
| `sub rsp, 16` | 정렬 깨짐 (나머지 8) |
| v1을 레지스터에서 다시 씀 | incr가 호출자 저장 레지스터를 바꿔 값이 틀림 |
| `add rsp, 24` 누락 | `ret`이 엉뚱한 칸을 꺼내 Segmentation fault |

## 4. 컴파일러와 비교 (`-Og` / `-O1`, gcc 9.5·13.3 동일)

| 항목 | 직접 작성 | -Og | -O1 |
|---|---|---|---|
| 남겨 둘 값의 레지스터 | rbx | rbx | rbx |
| `and`가 call 앞/뒤 | 앞 (x&1 보관) | 앞 | 뒤 (x 원본 보관 후 `and ebx,1`) |
| `call_incr` 확보 바이트 / v1 자리 | 24 / `[rsp+8]` | 24 / `[rsp+8]` | 24 / `[rsp+8]` |

> **[자료 밖 확장]** v1 하나뿐이므로 `sub rsp, 8`도 정렬 조건(16k+8)을 만족한다. 정렬 규칙은 "함수 진입 시 rsp ≡ 8 (mod 16)"이므로, 프레임에서 확보하는 바이트 수 + push 횟수×8 이 16k+8이 되면 된다(`pcount_r`은 push 한 번 = 8).

## 시험 대비 체크

- 인자 7번째의 위치: x86-64 `[rbp+16]`, i386 `[ebp+32]`
- 피호출자 저장: `rbx rbp r12–r15` / 호출자 저장: `rax rcx rdx rsi rdi r8–r11`
- `call` = push 복귀 주소 + jmp, `ret` = pop → rip
- `call` 직전 rsp는 16의 배수 (진입 직후는 16k+8)
