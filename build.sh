# Only for genius: -Wno-unused-variable

echo "Building something wonderful..."

gcc -Iinclude -O0 -g -Wall -Werror -Wno-unused-function src/main.c -o output/main && ./output/main

