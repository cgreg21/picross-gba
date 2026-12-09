#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment")
endif

include $(DEVKITARM)/gba_rules

TARGET := picross-gba
BUILD := build
SOURCES := source
INCLUDES := include

RUST_TARGET ?= thumbv4t-none-eabi
RUST_DIR ?= $(CURDIR)/rust
RUST_LIB ?= $(RUST_DIR)/target/$(RUST_TARGET)/release/libpicross_core.a

ARCH := -mthumb -mthumb-interwork
CFLAGS := -g -Wall -Wextra -O2 -std=gnu11 -mcpu=arm7tdmi -mtune=arm7tdmi $(ARCH) -I$(DEVKITPRO)/libgba/include
LDFLAGS := -g $(ARCH)
LIBS = -lgba $(RUST_LIB)
LIBDIRS := $(LIBGBA)


ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT := $(CURDIR)/$(TARGET)
export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES := $(filter-out dwarf_ui_assets.c picross.c,$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))) \
          dwarf_ui_assets.c picross_cell_filled.c picross_cell_filled_solved.c \
          picross_cell_cross.c picross_cell_cross_error.c
OFILES_SOURCES := $(CFILES:.c=.o)
export OFILES := $(OFILES_SOURCES)
export RUST_LIB RUST_DIR RUST_TARGET
export LD := $(CC)

export INCLUDE := $(foreach dir,$(INCLUDES),-iquote $(CURDIR)/$(dir)) \
                  $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                  -I$(CURDIR)/$(BUILD)
CFLAGS += $(INCLUDE)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: all $(BUILD) clean

all: $(BUILD)

ASSET_SOURCES := source/picross_cell_filled.c source/picross_cell_filled_solved.c \
                 source/picross_cell_cross.c source/picross_cell_cross_error.c \
                 source/dwarf_ui_assets.c

$(BUILD): $(ASSET_SOURCES)
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $@ -f $(CURDIR)/Makefile

source/picross_cell_filled.c: assets/picross-cell-filled.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_filled -s picross_cell_filled

source/picross_cell_filled_solved.c: assets/picross-cell-filled-solved.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_filled_solved -s picross_cell_filled_solved

source/picross_cell_cross.c: assets/picross-cell-cross.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_cross -s picross_cell_cross

source/picross_cell_cross_error.c: assets/picross-cell-cross-error.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_cross_error -s picross_cell_cross_error

source/dwarf_ui_assets.c: assets/dwarf-stone-panel.png assets/dwarf-bronze-active.png \
                          assets/dwarf-iron-button.png assets/dwarf-gold-button.png \
                          assets/dwarf-forge-banner.png tools/generate_ui_assets.py
	python3 tools/generate_ui_assets.py

clean:
	@rm -rf $(BUILD) $(TARGET).elf $(TARGET).gba $(ASSET_SOURCES) \
	 source/picross_cell_filled.h source/picross_cell_filled_solved.h \
	 source/picross_cell_cross.h source/picross_cell_cross_error.h \
	 source/dwarf_ui_assets.h

else

$(OUTPUT).gba: $(OUTPUT).elf

$(RUST_LIB): $(RUST_DIR)/Cargo.toml $(RUST_DIR)/src/lib.rs
	cd $(RUST_DIR) && cargo +nightly build -Z build-std=core --target $(RUST_TARGET) --release

$(OUTPUT).elf: $(OFILES) $(RUST_LIB)

-include $(DEPSDIR)/*.d

endif
