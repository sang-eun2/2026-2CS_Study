# 07: 링킹 — 이름을 주소로 바꾸기

링커가 하는 일은 두 가지다: **① 심벌 해석**(이 참조는 어느 정의인가) → **② 재배치**(배치가 끝난 뒤 주소·거리 칸 채우기).
`undefined reference` / `multiple definition`은 ①에서, 컴파일이 아니라 **링크 단계**에서 난다.

## 1. 오브젝트 파일과 심벌 (`main.c`, `sum.c`)

```c
int sum(int *a, int n);      /* 선언 → main.o: U sum */
int array[2] = {1, 2};       /* 초기화된 전역 → D array */
int main(void) { return sum(array, 2); }   /* T main */

static int calls;            /* sum.c: 지역 심벌, .bss → b calls */
int sum(int *a, int n) { int s = 0; /* 스택 → 심벌 아님 */ ... }
```

| nm 기호 | 뜻 | 예 |
|---|---|---|
| `T` / `t` | 코드(.text)에 정의 / 소문자 = 파일 안에서만 (static) | `T main`, `t helper` |
| `D` / `d` | 초기화된 데이터(.data) | `D array` |
| `B` / `b` | .bss (실행 시작 때 0) | `b calls` |
| `U` | 정의 없음 → 링커가 다른 파일에서 찾음 | `U sum` |
| `C` | COMMON (`-fcommon`일 때 초기값 없는 전역) | `C y` |

- **심벌이 되는 것**: 함수, 전역 변수, `static` 변수(지역 static 포함) — 링크 때 `.data/.bss/.text`에 자리가 정해지므로.
- **심벌이 아닌 것**: 비 static 지역 변수(스택), `malloc` 결과(힙) — 실행 중에 생김.
- `readelf -s`의 `Ndx`: 섹션 번호면 이 파일이 정의, `UND`면 외부 심벌.

## 2. 심벌 해석과 링크 오류

| 오류 | 원인 | 고치기 |
|---|---|---|
| `undefined reference to 'sum'` | `U sum`에 짝지을 정의가 없음 (파일 누락, `-lsum` 누락, 철자, C++에서 `extern "C"` 누락) | 정의가 든 `.o`/라이브러리 추가 |
| `multiple definition of 'x'` | 강한 정의가 둘 (헤더에 `int x = 0;`) | 헤더엔 `extern int x;`, 정의는 `.c` 한 곳 |
| 정적 라이브러리 순서 | 링커는 명령줄을 **왼쪽부터** 읽으며 U 목록을 유지 → `-lsum`이 `main.o`보다 앞이면 아직 찾을 이름이 없어 `sum.o`를 안 꺼냄 | 라이브러리는 **참조하는 파일 뒤에** |

**강한/약한 심벌 (교재 7.6.1)**: 강한 = 함수, 초기화된 전역. 약한 = 초기값 없는 전역(`-fcommon`일 때 COMMON).
규칙 ① 강한 것 둘 → 오류 ② 강한 하나 + 약한 것들 → 강한 것 ③ COMMON 여럿 → 하나로 합침.
`gcc 9.4`(학부 서버)는 기본 `-fcommon`이라 `common/`이 조용히 링크되지만, **GCC 10부터 기본 `-fno-common`**이라 `multiple definition of 'y'`.
ELF weak(`__attribute__((weak))`, nm `W/V`)와는 다른 개념.

### static · 전역 · extern (`symbols/`)

| 파일 맨 위 | nm | 링커가 보기에 | 다른 파일의 같은 이름과 |
|---|---|---|---|
| `static int x = 1;` | `d` | 맞춰 보지 않음 (내부 연결) | 충돌 안 함 |
| `int x = 2;` | `D` | 정의 (외부 연결) | 정의가 둘이면 오류 |
| `extern int x;` | `U` | 참조 | 그 정의에 연결 |

- `a.c`(static) + `b.c` → **33** (`from_a` = 1 + 10, main이 2 + 20 더함)
- `a_extern.c` + `b.c` → **44** (`from_a`도 b.c의 2 + 20)
- `a_global.c` + `b.c` → `multiple definition of 'x'`
- `static`의 두 쓰임: 함수 **안** 변수 = 값 유지(수명), 함수 **밖** 변수·함수 = 이름을 파일 안에 가둠(연결 범위).

## 3. 재배치: call의 거리 칸

```text
main.o   17: e8 00 00 00 00      call ...        ← 거리 칸 4바이트가 0
         objdump -r: 0x18 R_X86_64_PLT32 sum-0x4  ← "이 칸을 sum으로 채워라"
prog   1140: e8 02 00 00 00      call 1147 <sum>
       1145: ...                                  ← 다음 명령 (복귀 주소)
       1147: <sum>
```

- 거리 = **sum − 다음 명령 주소** = 0x1147 − 0x1145 = **+2** (슬라이드: 0x1144 − 0x1142).
- 공식 **S + A − P**: P = 칸의 주소, A = −4. CPU는 칸 끝(P + 4 = 다음 명령)에서 더하므로 S − (P + 4) = S + (−4) − P.
- `02 00 00 00`인 이유: 칸은 4바이트, x86은 **리틀 엔디안**(작은 자리가 낮은 주소). 뒤로 가는 호출은 음수(2의 보수), 예: `eb fe ff ff` = −0x115.
- objdump가 보여 주는 `call 1147 <sum>`의 1147은 objdump가 **계산해서** 보여 준 목적지. 명령에 든 값은 +2.
- 간접 호출 `call *%rax`(`ff d0`, `funcptr.c`)는 명령에 거리도 주소도 없다 → 실행 중 레지스터 값이 목적지.
- `array`도 같은 방식: `lea array(%rip)`가 `R_X86_64_PC32`로 %rip 기준 거리를 받는다.

## 4. ELF와 .data / .bss (`sections/bss.c`)

재배치 가능 ELF: ELF 헤더 · `.text` · `.rodata` · `.data` · `.bss` · `.symtab` · `.rel.text` · `.debug` · 섹션 헤더 테이블.

| 선언 | 섹션 | 파일에 저장되는 것 |
|---|---|---|
| `int x = 7;` | .data (D) | 초기값 7 |
| `int y = 0;` | .bss (B) | 크기만 — 그래도 **강한 정의** |
| `int z;` | .bss (B) / `-fcommon`이면 .o에서 C | 크기만 |
| `int big[262144];` | .bss (B) | 크기만 → `size`: bss ≈ 1 MB, `.o` 파일은 약 1.5 KB |

세 가지 오브젝트 파일: 재배치 가능(`.o`) / 실행 가능 / 공유(`.so`). 로더가 섹션을 메모리에 올리고 `.bss`를 0으로 채운다. 힙·스택은 파일에 없다.

## 5. 정적 vs 동적 라이브러리

| | `libsum.a` (정적) | `libsum.so` (동적) |
|---|---|---|
| 만들기 | `ar rcs libsum.a sum.o max.o` | `gcc -shared -fPIC -o libsum.so sum.c` |
| `nm prog` | `T sum` (코드 복사, `max`는 안 들어옴) | `U sum` (NEEDED: libsum.so) |
| 실행 때 | 라이브러리 파일 불필요 | 찾아야 함 → 없으면 `cannot open shared object file` (`LD_LIBRARY_PATH`) |
| 장점 | 실행 환경 의존 적음 | 파일 작음, 메모리 공유, **교체만으로 패치** |
| 단점 | 파일 큼, 고치면 다시 링크 | 연결 비용, "내 컴퓨터에서는 되는데" |

- `-static`: libc까지 복사 → 슬라이드 기준 16,560 B → 871,856 B(약 50배), `ldd`: not a dynamic executable.
- **PLT/GOT**: `call sum@plt` → `jmp *GOT[sum]`. 동적 링커는 코드가 아니라 **GOT의 데이터 칸 하나**만 고치므로 `.so`가 어디에 적재돼도 연결된다(교재 7.12).

## 6. PIE와 ASLR (`where.c`)

- `readelf -h prog` → `Type: DYN` = PIE. nm의 `0x1179`는 **배치 주소**, 실행하면 기준 주소가 더해져 `0x5fb45f7d7179`, `0x60eb6e35d179`…(실행마다 다름 = ASLR).
- 끝 세 자리 `179`는 그대로: 페이지(4 KB) 단위로 옮겨지므로.
- `call`이 **상대 거리**라서 기준 주소가 바뀌어도 `e8 02 00 00 00`을 고칠 필요가 없다.

## 확인 문제

1. `nm main.o`의 `T`와 `U`의 차이는? → T: 이 파일의 코드 영역에 정의, U: 정의가 없어 링커가 다른 파일에서 찾아야 함.
2. 링크 후 call의 거리 칸에 드는 값은? → 대상 함수 주소 − call 다음 명령 주소(리틀 엔디안 4바이트).
3. `libsum.a`/`libsum.so`로 링크한 prog의 `nm prog | grep sum`? → `T sum` / `U sum`.
4. 공유 라이브러리를 보안 패치판으로 바꾸면 다시 링크하지 않아도 적용되는 이유? → 실행 파일엔 라이브러리 이름과 심벌 연결 정보만 있고, 실행할 때마다 동적 링커가 그 `.so`를 읽어 GOT를 채우기 때문.
