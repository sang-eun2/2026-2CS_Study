#!/bin/sh
# 07_Linking 실습을 순서대로 실행한다. 빌드 결과물은 ./out 아래에만 만든다.
# 사용: sh build.sh        (x86-64 Linux, gcc, binutils)
set -u
SRC=$(cd "$(dirname "$0")" && pwd)
OUT="$SRC/out"; rm -rf "$OUT"; mkdir -p "$OUT/static" "$OUT/shared"
cd "$OUT"
step() { printf '\n===== %s =====\n' "$1"; }

step "1. 오브젝트 파일의 심벌 (nm: T D B U, 소문자 = 지역)"
gcc -c "$SRC/main.c" "$SRC/sum.c" "$SRC/max.c"
nm main.o; echo '--- sum.o'; nm sum.o
echo '--- readelf -s main.o (Ndx: 섹션 번호 / UND = 정의 없음)'
readelf -s main.o | grep -E ' (array|main|sum)$'

step "2. 링크 오류 ①: 정의가 없다 (sum.o 빠뜨림)"
gcc -o prog main.o 2>&1 | grep -E 'undefined reference|ld returned'

step "3. 재배치: call의 거리 칸 (링크 전 0, 링크 후 sum - 다음 명령)"
objdump -d main.o | grep -E 'call'
objdump -r main.o | grep -E 'sum|array'
gcc -o prog main.o sum.o
objdump -d prog | grep -E 'call.*<sum>'
nm prog | grep -w sum
./prog; echo "exit=$?"

step "4. 직접 호출(e8) vs 간접 호출(ff ..) - 함수 포인터"
gcc -O1 -o fp "$SRC/funcptr.c" sum.o
objdump -d fp | sed -n '/<main>:/,/ret/p' | grep -E 'call'

step "5. 정적 라이브러리 libsum.a (필요한 sum.o만 복사)"
cd static
ar rcs libsum.a ../sum.o ../max.o
ar t libsum.a
gcc -o prog ../main.o -L. -lsum
nm prog | grep -E ' (sum|max)$'
ldd prog | grep -c libsum | sed 's/^/libsum in ldd: /'
./prog; echo "exit=$?"
echo '--- 순서를 바꾸면 (-lsum을 main.o 앞에)'
gcc -o prog2 -L. -lsum ../main.o 2>&1 | grep -E 'undefined reference'
cd ..

step "6. 공유 라이브러리 libsum.so (실행할 때 연결)"
cd shared
gcc -shared -fPIC -o libsum.so "$SRC/sum.c"
gcc -o prog ../main.o -L. -lsum
nm prog | grep -w sum
./prog 2>&1 | grep -o 'cannot open shared object file'
LD_LIBRARY_PATH=. ldd prog | grep libsum | sed 's/ (0x.*)//'
LD_LIBRARY_PATH=. ./prog; echo "exit=$?"
echo '--- sum@plt를 거치는 호출'
objdump -d prog | grep -E 'call.*<sum@plt>'
cd ..

step "7. PIE와 ASLR: 배치 주소 vs 실행 주소"
readelf -h prog | grep Type
gcc -o where "$SRC/where.c" "$SRC/sum.c"
nm where | grep -w sum
./where; ./where

step "8. static과 전역 심벌 (같은 이름이 두 파일에)"
gcc -c "$SRC/symbols/a.c" "$SRC/symbols/b.c" "$SRC/symbols/a_extern.c" "$SRC/symbols/a_global.c"
nm a.o; echo '--- b.o'; nm b.o
gcc -o s1 a.o b.o && ./s1; echo "static 판 exit=$?   (11 + 2 + 20)"
gcc -o s2 a_extern.o b.o && ./s2; echo "extern 판 exit=$?   (22 + 2 + 20)"
gcc -o s3 a_global.o b.o 2>&1 | grep -E 'multiple definition'

step "9. 헤더에 정의를 두면 / 선언만 두면"
gcc -DUSE_BAD_HEADER -o h_bad "$SRC/header/a.c" "$SRC/header/b.c" 2>&1 | grep -E 'multiple definition'
gcc -o h_ok "$SRC/header/a.c" "$SRC/header/b.c" && ./h_ok; echo "선언/정의 분리 exit=$?"

step "10. 초기값 없는 전역 변수: -fcommon vs -fno-common (GCC 10부터 기본)"
gcc -fcommon -c "$SRC/common/c1.c" -o c1.o && nm c1.o | grep -w y
gcc -fcommon -o cm "$SRC/common/c1.c" "$SRC/common/c2.c" && ./cm; echo "-fcommon exit=$?"
gcc -fno-common -o cm2 "$SRC/common/c1.c" "$SRC/common/c2.c" 2>&1 | grep -E 'multiple definition'

step "11. .data와 .bss"
gcc -c "$SRC/sections/bss.c" -o bss.o
nm bss.o | grep -E ' (x|y|z|big)$'
size bss.o
ls -l bss.o | awk '{print "bss.o 파일 크기:", $5, "bytes"}'
