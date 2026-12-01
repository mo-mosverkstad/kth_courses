SRC_DIR ?= ./src
LIB_DIR ?= ./lib
OBJ_DIR ?= ./build
TOOL_DIR ?= ./tools

SOURCES ?= $(shell find $(SRC_DIR) $(LIB_DIR) -name '*.c' -or -name '*.S')
OBJECTS ?= $(addprefix $(OBJ_DIR)/,$(addsuffix .o,$(basename $(notdir $(SOURCES)))))

TOOLCHAIN ?= riscv32-unknown-elf-
CCFLAGS ?= -Wall -nostdlib -O3 -mabi=ilp32 -march=rv32imzicsr -fno-builtin -flto
LDFLAGS ?= $(CCFLAGS) -T dtekv-script.lds -Wl,--no-warn-rwx-segments,--no-undefined

DEFINES ?=
CCFLAGS += $(DEFINES)

build: clean main.bin

main.elf:
	mkdir -p $(OBJ_DIR)
	$(TOOLCHAIN)gcc -c $(CCFLAGS) -I$(LIB_DIR) -I$(SRC_DIR) $(SOURCES)
	mv *.o $(OBJ_DIR)/
	$(TOOLCHAIN)gcc $(LDFLAGS) -o $(OBJ_DIR)/$@ $(filter-out $(OBJ_DIR)/boot.o,$(OBJECTS))

main.bin: main.elf
	$(TOOLCHAIN)objcopy --output-target binary $(OBJ_DIR)/$< $(OBJ_DIR)/$@
	$(TOOLCHAIN)objdump -D $(OBJ_DIR)/$< > $(OBJ_DIR)/$<.txt

clean:
	rm -f *.o *.elf *.bin *.txt
	rm -rf $(OBJ_DIR)

run: main.bin
	jtagconfig --debug
	dtekv-run $(OBJ_DIR)/main.bin
#	make -C $(TOOL_DIR) "FILE_TO_RUN=$(CURDIR)/$(OBJ_DIR)/$<"

format:
	find . -iname '*.h' -o -iname '*.c' | xargs clang-format -i
