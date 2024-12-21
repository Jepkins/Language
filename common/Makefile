CURRENT_DIR = $(curr)
CC = $(comp)
CFLAGS = $(flags)
BUILD_DIR = $(build)/$(CURRENT_DIR)

SUBDIRS = $(wildcard */)

SOURCES = $(wildcard $(addsuffix *.cpp, $(SUBDIRS)))
LIBS =    $(wildcard $(addsuffix *.a,   $(SUBDIRS)))
OBJECTS = $(addprefix $(BUILD_DIR)/, $(SOURCES:.cpp=.o))
DEPS = $(addprefix ../, $(addsuffix .d, $(basename $(OBJECTS))))

LIB_INCS += -L ./$(CURRENT_DIR) $(addprefix -l:, $(LIBS))

LOCAL_INCLUDES = $(addprefix -I, $(SUBDIRS))
GLOBAL_INCLUDES = $(addprefix $(CURRENT_DIR)/, $(SUBDIRS))
CFLAGS += $(LOCAL_INCLUDES)

all: $(addprefix ../, $(OBJECTS))
	@echo "\e[0;32m$(CURRENT_DIR): done\e[0m"

-include $(DEPS)

../$(BUILD_DIR)/%.o: %.cpp
	@echo --making $(@:../%=%)--
	@mkdir -p $(@D)
	@$(CC) $(CFLAGS) $< -o $@

echo_objects:
	@echo $(OBJECTS)

echo_includes:
	@echo $(GLOBAL_INCLUDES)

echo_libs:
	@echo $(LIB_INCS)
