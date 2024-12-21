CC = g++
CFLAGS = -c -D _DEBUG -Wall -std=c++2a -O0 -MP -MMD #-fsanitize=address
LDFLAGS = #-fsanitize=address

BUILD_DIR = build
DUMPS_DIR = dumps

COMP_DIR = compiler
COMMON_DIR = common

COMMON_OBJECTS = $(shell $(MAKE) -s -C $(COMMON_DIR) curr=$(COMMON_DIR) build='$(BUILD_DIR)' echo_objects)
COMMON_INCLUDES = $(shell $(MAKE) -s -C $(COMMON_DIR) curr=$(COMMON_DIR) echo_includes)
COMP_OBJECTS = $(shell $(MAKE) -s -C $(COMP_DIR) curr=$(COMP_DIR) build='$(BUILD_DIR)' echo_objects)

LDFLAGS += $(shell $(MAKE) -s -C $(COMMON_DIR) curr=$(COMMON_DIR) echo_libs)

EXECUTABLE_DIR = $(BUILD_DIR)/executable

COMP_EXEC = $(EXECUTABLE_DIR)/compiler.exe
ASM_EXEC =  proccessor/asm.exe
PROC_EXEC = proccessor/proc.exe

.PHONY: all tree diff common run

all: help

comp: $(COMP_EXEC)
	@echo "\e[0;32mSuccessfully remade $< \e[0m"

common: compl_common

$(COMP_EXEC): common compl_comp
	@echo --making $@--
	@mkdir -p $(@D)
	@$(CC) $(COMMON_OBJECTS) $(COMP_OBJECTS) -o $@ $(LDFLAGS)

compl_common:
	@$(MAKE) -s -C $(COMMON_DIR) curr=$(COMMON_DIR) comp='$(CC)' flags='$(CFLAGS)' build='$(BUILD_DIR)' 1>&1

compl_comp:
	@$(MAKE) -s -C $(COMP_DIR) curr=$(COMP_DIR) comp='$(CC)' flags='$(CFLAGS)' build='$(BUILD_DIR)' common_incs='$(COMMON_INCLUDES)' 1>&1

run_comp:
	@echo "\e[0;32mStarting compiler... $< \e[0m"
	@./$(COMP_EXEC)
	@echo "\e[0;32mStarting assembler... $< \e[0m"
	@./$(ASM_EXEC) -i data/comp.asm -o data/run.bin

run:
	@./$(PROC_EXEC) -i data/run.bin

clean:
	@rm -rf -d $(BUILD_DIR)
	@rm -rf -d $(DUMPS_DIR)
help:
	@echo Use:
	@echo \>make comp\<     to assemble compiler executable
	@echo \>make run_comp\< to run compiler
	@echo \>make run\<      to run proccessor
