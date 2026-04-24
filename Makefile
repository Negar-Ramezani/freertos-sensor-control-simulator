CC                    := gcc
BIN                   := posix_demo

BUILD_DIR             := ./build
BUILD_DIR_ABS         := $(abspath $(BUILD_DIR))

FREERTOS_DIR_REL      := /home/neg/FreeRTOS/FreeRTOS
FREERTOS_DIR          := $(abspath $(FREERTOS_DIR_REL))

KERNEL_DIR            := $(FREERTOS_DIR)/Source

INCLUDE_DIRS          := -I.
INCLUDE_DIRS          += -I$(KERNEL_DIR)/include
INCLUDE_DIRS          += -I$(KERNEL_DIR)/portable/ThirdParty/GCC/Posix
INCLUDE_DIRS          += -I$(KERNEL_DIR)/portable/ThirdParty/GCC/Posix/utils

CPPFLAGS              := $(INCLUDE_DIRS)
CPPFLAGS              += -DBUILD_DIR=\"$(BUILD_DIR_ABS)\"
CPPFLAGS              += -DTRACE_ON_ENTER=0
CPPFLAGS              += -DprojENABLE_TRACING=0
CPPFLAGS              += -DprojCOVERAGE_TEST=0
CPPFLAGS              += -D_WINDOWS_

CFLAGS                := -ggdb3 -O3
LDFLAGS               := -ggdb3 -O3 -pthread

SOURCE_FILES          := main.c
SOURCE_FILES          += app_tasks.c
SOURCE_FILES          += app_logging.c
SOURCE_FILES          += app_state.c
SOURCE_FILES          += hooks.c
SOURCE_FILES          += $(KERNEL_DIR)/tasks.c
SOURCE_FILES          += $(KERNEL_DIR)/queue.c
SOURCE_FILES          += $(KERNEL_DIR)/list.c
SOURCE_FILES          += $(KERNEL_DIR)/timers.c
SOURCE_FILES          += $(KERNEL_DIR)/portable/MemMang/heap_3.c
SOURCE_FILES          += $(KERNEL_DIR)/portable/ThirdParty/GCC/Posix/port.c
SOURCE_FILES          += $(KERNEL_DIR)/portable/ThirdParty/GCC/Posix/utils/wait_for_event.c

OBJ_FILES             := $(SOURCE_FILES:%.c=$(BUILD_DIR)/%.o)
DEP_FILES             := $(OBJ_FILES:%.o=%.d)

$(BIN): $(BUILD_DIR)/$(BIN)

$(BUILD_DIR)/$(BIN): $(OBJ_FILES)
	@mkdir -p $(@D)
	$(CC) $^ $(LDFLAGS) -o $@

-include $(DEP_FILES)

$(BUILD_DIR)/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -c $< -o $@

.PHONY: clean

clean:
	rm -rf $(BUILD_DIR)
