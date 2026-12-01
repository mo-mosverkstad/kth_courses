PROJECT_ROOT ?= ..
SRC_DIR      ?= $(PROJECT_ROOT)/src
LIB_DIR      ?= $(PROJECT_ROOT)/lib
OBJ_DIR      ?= ./build
LINKER       ?= $(PROJECT_ROOT)/dtekv-script.lds

SOURCES       = ./bench_main.c \
                ./bench.c \
                $(SRC_DIR)/game_core/game_session.c \
                $(SRC_DIR)/game_core/render.c \
                $(SRC_DIR)/maze/control_ball.c \
                $(SRC_DIR)/maze/gen.c \
                $(SRC_DIR)/maze/maze_bitmap.c \
                $(SRC_DIR)/maze/maze_solver.c \
                $(SRC_DIR)/driver/vga.c \
                $(SRC_DIR)/driver/vga_text.c \
                $(LIB_DIR)/boot.S \
                $(LIB_DIR)/dtekv-lib.c

TOOLCHAIN    ?= riscv32-unknown-elf-
OPT_FLAGS    ?= -O3
BASE_FLAGS    = -Wall -nostdlib -mabi=ilp32 -march=rv32imzicsr -fno-builtin $(OPT_FLAGS)
CFLAGS        = $(BASE_FLAGS) -I. -I$(SRC_DIR) -I$(LIB_DIR) $(DEFINES)
LDFLAGS       = $(BASE_FLAGS) -T $(LINKER) -Wl,--no-warn-rwx-segments,--no-undefined

.PHONY: all build bench-O0 bench-O3 build-bench run-bench-O0 run-bench-O3 clean

all: bench-O3

# Generic compile pattern
compile_bin = \
	rm -rf $(OBJ_DIR) && mkdir -p $(OBJ_DIR); \
	$(TOOLCHAIN)gcc -c $(CFLAGS) $(SOURCES); \
	mv *.o $(OBJ_DIR)/; \
	OBJS=$$(find $(OBJ_DIR) -name '*.o' ! -name 'boot.o'); \
	$(TOOLCHAIN)gcc $(LDFLAGS) -o $(OBJ_DIR)/$(1).elf $$OBJS; \
	$(TOOLCHAIN)objcopy -O binary $(OBJ_DIR)/$(1).elf $(OBJ_DIR)/$(1).bin; \
	$(TOOLCHAIN)objdump -D $(OBJ_DIR)/$(1).elf > $(OBJ_DIR)/$(1).txt

bench-O0:
	$(MAKE) build-bench OPT_FLAGS="-O0" DEFINES="-DOPT_O0" BIN_NAME="bench_O0"

bench-O3:
	$(MAKE) build-bench OPT_FLAGS="-O3" DEFINES="-DOPT_O3" BIN_NAME="bench_O3"

build-bench:
	$(call compile_bin,$(BIN_NAME))

run-bench-O0: bench-O0
	jtagconfig --debug
	dtekv-run $(OBJ_DIR)/bench_O0.bin

run-bench-O3: bench-O3
	jtagconfig --debug
	dtekv-run $(OBJ_DIR)/bench_O3.bin

clean:
	rm -f *.o *.elf *.bin *.txt
	rm -rf $(OBJ_DIR)
