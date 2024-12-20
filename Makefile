CC = clang++
CFLAGS = -c -D _DEBUG -std=c++2a -O0 -fsanitize=address -MP -MMD
LDFLAGS = -fsanitize=address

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

.PHONY: all tree diff common run

all: help

comp: $(COMP_EXEC)
	@echo Successfully remade $<

common: compl_common

$(COMP_EXEC): common compl_comp
	@echo --making $@--
	@mkdir -p $(@D)
	@$(CC) $(COMMON_OBJECTS) $(COMP_OBJECTS) -o $@ $(LDFLAGS)

compl_common:
	@echo $(shell $(MAKE) -s -C $(COMMON_DIR) curr=$(COMMON_DIR) comp='$(CC)' flags='$(CFLAGS)' build='$(BUILD_DIR)')

compl_comp:
	@echo $(shell $(MAKE) -s -C $(COMP_DIR) curr=$(COMP_DIR) comp='$(CC)' flags='$(CFLAGS)' build='$(BUILD_DIR)' common_incs='$(COMMON_INCLUDES)')

run_comp:
	./$(COMP_EXEC)

clean:
	@rm -rf -d $(BUILD_DIR)
	@rm -rf -d $(DUMPS_DIR)
help:
	@echo Use:
	@echo \>make comp\<     to assemble compiler executable
	@echo \>make run_comp\<     to run compiler
