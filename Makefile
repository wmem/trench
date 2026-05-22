#-------------------------------------------------------------------------------
# Build configure
#-------------------------------------------------------------------------------
GCC       ?= gcc
BUILD_DIR ?= build
TARGET    ?= trench.run

#-------------------------------------------------------------------------------
# C source file compile configure
#-------------------------------------------------------------------------------

# Include directory
C_INCLUDE += ./src

# Define
C_DEFINE +=

# Compile flags
C_FLAGS := \
	-c \
	-O0 \
	-g3 \
	-std=gnu99 \
	-Wall -Wextra \
	-ffunction-sections \
	-fdata-sections

# Source directory
C_SRC_DIR += ./src

# Source files
# C_SRC += ./src/cmlib/device/net_dev/tcp_server_dev.c

# Special source files not join to compile
C_SRC_EXCLUDE +=

#-------------------------------------------------------------------------------
# ASM source file compile configure
#-------------------------------------------------------------------------------

# Include directory
ASM_INCLUDE +=

# Define
ASM_DEFINE +=

ASM_FLAGS += -std=gnu99

# Source files
ASM_SRC +=

#-------------------------------------------------------------------------------
# Link configure
#-------------------------------------------------------------------------------

# Library directory
LIB_DIR += .

# Library
LIB += pthread m dl

LD_FLAGS := \
	-Wl,--sort-section=name \
	-Wl,--gc-sections \
	-Wl,--gc-keep-exported

#-------------------------------------------------------------------------------
# Build previous operation
#-------------------------------------------------------------------------------
define build_pre
	@echo build_pre...
endef

#-------------------------------------------------------------------------------
# Build after operation
#-------------------------------------------------------------------------------
define build_after
	@echo build_after...
	$(Q)$(CROSS_COMPILE)size $(BUILD_DIR)/$(TARGET)
endef

################################################################################
# Project configure up (Not changed down)
################################################################################
# make V = 1 or V = 0(Default)
Q = @
ifeq ("$(origin V)", "command line")
  	KBUILD_VERBOSE = $(V)
	ifeq ($(V),1)
		Q =
	else
		Q = @
	endif
endif

ifeq ("$Q", "@")
MAKEFLAGS += --no-print-directory
endif

CROSS_COMPILE := $(subst gcc,,$(GCC))

.PHONY:all
all :
	$(call build_pre)
	$(Q)$(MAKE) $(BUILD_DIR)/$(TARGET)

.PHONY:clean
clean:
	$(info Clean ...)
	$(Q)rm -rf $(BUILD_DIR) 2>/dev/null

.PHONY:test
test:
	$(Q)mkdir -p $(BUILD_DIR)/tests
	$(Q)$(GCC) -std=gnu99 -Wall -Wextra -g3 -O0 \
		-I./src \
		-o $(BUILD_DIR)/tests/test_msg_queue \
		tests/test_msg_queue.c src/cm_msg_queue.c src/cm_ringbuf.c
	$(Q)$(BUILD_DIR)/tests/test_msg_queue
	$(Q)$(GCC) -std=gnu99 -Wall -Wextra -g3 -O0 \
		-I./src \
		-o $(BUILD_DIR)/tests/test_terminal_history \
		tests/test_terminal_history.c src/cm_terminal.c src/cm_msg_queue.c src/cm_ringbuf.c
	$(Q)$(BUILD_DIR)/tests/test_terminal_history

#-------------------------------------------------------------------------------
# C Auto
#-------------------------------------------------------------------------------

# Source handle
SRC_DIR_FILES := $(foreach dir, $(C_SRC_DIR), $(wildcard $(dir)/*.c))
SRC_DIR_FILES := $(abspath $(SRC_DIR_FILES))
C_SRC_EXCLUDE_FILES := $(abspath $(C_SRC_EXCLUDE))
SRC_DIR_FILES := $(filter-out $(C_SRC_EXCLUDE_FILES),$(SRC_DIR_FILES))
C_SRC += $(SRC_DIR_FILES)

# Define handle
ifdef C_DEFINE
C_DEFINE_FLAGS := $(addprefix -D, $(C_DEFINE))
endif

# Include handle
C_INCLUDE := $(abspath $(C_INCLUDE))
C_INCLUDE_FLAGS := $(addprefix -I, $(C_INCLUDE))

C_SRC := $(abspath $(C_SRC))
C_OBJ  = $(patsubst %.c, $(BUILD_DIR)%.o, $(C_SRC))
C_OBJD = $(C_OBJ:.o=.d)

$(C_OBJ):$(BUILD_DIR)%.o:%.c
	@printf "\033[32mCC\033[0m   $<\n"
	$(Q)$(shell if [ ! -d $(dir $@) ]; then mkdir -p $(dir $@); fi;)
	$(Q)$(GCC) -MMD -MF $(@:.o=.d) -MT $@ -o $@ -c $< $(C_FLAGS) $(C_DEFINE_FLAGS) $(C_INCLUDE_FLAGS)

ifneq ($(MAKECMDGOALS),clean)
-include $(C_OBJD)
endif

#-------------------------------------------------------------------------------
# ASM Auto
#-------------------------------------------------------------------------------

# Define handle
ASM_DEFINE_FLAGS := $(addprefix -D, $(ASM_DEFINE))

# Include handle
ASM_INCLUDE := $(abspath $(ASM_INCLUDE))
ASM_INCLUDE_FLAGS := $(addprefix -I, $(ASM_INCLUDE))

ASM_SRC := $(abspath $(ASM_SRC))
ASM_OBJ  = $(patsubst %.s, $(BUILD_DIR)%.o, $(ASM_SRC))
ASM_OBJD = $(ASM_OBJ:.o=.d)

$(ASM_OBJ):$(BUILD_DIR)%.o:%.s
	@printf "\033[32mCC\033[0m   $<\n"
	$(Q)$(shell if [ ! -d $(dir $@) ]; then mkdir -p $(dir $@); fi;)
	$(Q)$(GCC) -MMD -MF $(@:.o=.d) -MT $@ -o $@ -c $< $(ASM_FLAGS) $(ASM_DEFINE_FLAGS) $(ASM_INCLUDE_FLAGS)

#-------------------------------------------------------------------------------
# Link Auto
#-------------------------------------------------------------------------------

# Libray directory handle
ifdef LIB_DIR
LIB_DIR := $(abspath $(LIB_DIR))
LIB_DIR_FLAGS := $(addprefix -L, $(LIB_DIR))
endif

# Libray handle
ifdef LIB
LIB_FLAGS := $(addprefix -l, $(LIB))
endif

#-------------------------------------------------------------------------------
# Target auto
#-------------------------------------------------------------------------------
$(BUILD_DIR)/$(TARGET): $(C_OBJ) $(ASM_OBJ)
	@printf "\033[32mLink\033[0m $@ ...\n"
	$(Q)$(GCC) -o $@ $(C_OBJ) $(ASM_OBJ) $(LD_FLAGS) $(LIB_DIR_FLAGS) $(LIB_FLAGS) -Wl,--Map=$(BUILD_DIR)/$(TARGET).map
	$(call build_after)
