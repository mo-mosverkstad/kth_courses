SRC_DIR ?= ./
OBJ_DIR ?= ./
SOURCES := $(shell find $(SRC_DIR) -name '*.c' -o -name '*.S')
OBJECTS := $(addprefix $(OBJ_DIR)/, $(addsuffix .o, $(basename $(notdir $(SOURCES)))))

LINKER ?= $(SRC_DIR)/dtekv-script.lds

TOOLCHAIN ?= riscv32-unknown-elf-

CFLAGS ?= -Wall -nostdlib -O3 -mabi=ilp32 -march=rv32imzicsr -fno-builtin -I$(SRC_DIR)

.PHONY: all build clean rebuild run

all: build

build: main.bin

rebuild:
	$(MAKE) clean
	$(MAKE) build

main.elf: $(OBJECTS)
	$(TOOLCHAIN)ld -o $@ -T $(LINKER) $(filter-out $(OBJ_DIR)/boot.o, $(OBJECTS))

main.bin: main.elf
	$(TOOLCHAIN)objcopy --output-target binary $< $@
	$(TOOLCHAIN)objdump -D $< > $<.txt

$(OBJ_DIR)/%.o: %.c
	$(TOOLCHAIN)gcc -c $(CFLAGS) $< -o $@

$(OBJ_DIR)/%.o: game/%.c
	$(TOOLCHAIN)gcc -c $(CFLAGS) $< -o $@

$(OBJ_DIR)/%.o: %.S
	$(TOOLCHAIN)gcc -c $(CFLAGS) $< -o $@

clean:
	rm -f *.o *.elf *.bin *.txt

run: main.bin
	jtagconfig --debug
	dtekv-run ./main.bin

o0:
	$(MAKE) clean
	$(MAKE) build CFLAGS="-Wall -nostdlib -O0 -mabi=ilp32 -march=rv32imzicsr -fno-builtin -I$(SRC_DIR)"

run-o0: o0
	jtagconfig --debug
	dtekv-run ./main.bin
