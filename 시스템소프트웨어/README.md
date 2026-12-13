# 시스템소프트웨어

C 코드가 기계 수준에서 어떻게 표현·번역·실행되는지 배웁니다. 기준 환경: x86-64 Linux, gcc 9.4, nasm 2.14, gdb 9.2.

| 폴더 | 핵심 개념 |
|---|---|
| [01_DataRepresentation](./01_DataRepresentation) | 비트 연산, 바이트 순서, 부호 있는/없는 정수 변환, 오버플로 검사 |
| [02_CompileDebug](./02_CompileDebug) | 전처리 → 컴파일 → 어셈블 → 링크, 정적 라이브러리, gdb |
| [03_IntegerAssembly](./03_IntegerAssembly) | NASM 문법, 레지스터, 정수 산술·비트 연산 명령, C/C++에서 어셈블리 함수 호출 |
| [04_LoopsArrays](./04_LoopsArrays) | 반복문의 어셈블리 패턴(jump-to-middle, guarded-do), 배열 인덱싱 |
| [05_FloatSIMD](./05_FloatSIMD) | XMM 스칼라·SIMD 연산, 수평 합, 덧셈 순서와 반올림, ucomiss/ucomisd 비교와 NaN |
| [06_ProceduresStack](./06_ProceduresStack) | 호출 규약(인자 위치), 피호출자 저장 레지스터와 재귀, 지역 변수 주소와 16바이트 정렬 |
| [07_Linking](./07_Linking) | 심벌(nm T D B U), 심벌 해석과 링크 오류, 재배치(call 거리 칸), .data/.bss, 정적·동적 라이브러리, PLT/GOT, PIE/ASLR |

각 폴더의 `README.md`는 실습 안내(빌드 명령 포함), `NOTES.md`는 개념 정리입니다.
