# Picross GBA built with Butano and the Rust puzzle core.
TARGET := picross-gba
BUILD := build

ifneq ($(BUILD),$(notdir $(CURDIR)))
.DEFAULT_GOAL := all
else
.DEFAULT_GOAL := $(abspath $(CURDIR)/../$(TARGET).gba)
endif
LIBBUTANO := ../butano/butano
PYTHON := python3
SOURCES := source
INCLUDES := include
DATA :=
GRAPHICS := graphics
AUDIO :=
AUDIOBACKEND := null
AUDIOTOOL :=
DMGAUDIO :=
DMGAUDIOBACKEND := null
ROMTITLE := PICROSS GBA
ROMCODE := PCRS
USERFLAGS :=
USERCXXFLAGS :=
USERASFLAGS :=
USERLDFLAGS :=
USERLIBDIRS := $(DEVKITPRO)/libgba
USERLIBS = $(RUST_LIB) -lgba
DEFAULTLIBS :=
STACKTRACE :=
USERBUILD :=
EXTTOOL :=

RUST_TARGET ?= thumbv4t-none-eabi
RUST_DIR ?= $(CURDIR)/rust
RUST_LIB ?= $(RUST_DIR)/target/$(RUST_TARGET)/release/libpicross_core.a
export RUST_DIR RUST_LIB RUST_TARGET

ifndef LIBBUTANOABS
export LIBBUTANOABS := $(realpath $(LIBBUTANO))
endif

ifeq ($(BUILD),$(notdir $(CURDIR)))
OFILES_SOURCES += picross_banner_bn_gfx.o picross_panel_stone_bn_gfx.o picross_panel_bronze_bn_gfx.o picross_panel_iron_bn_gfx.o picross_panel_gold_bn_gfx.o
OFILES += picross_banner_bn_gfx.o picross_panel_stone_bn_gfx.o picross_panel_bronze_bn_gfx.o picross_panel_iron_bn_gfx.o picross_panel_gold_bn_gfx.o
endif

ASSET_SOURCES := source/picross_cell_filled.c source/picross_cell_filled_solved.c \
                 source/picross_cell_cross.c source/picross_cell_cross_error.c

$(BUILD): $(ASSET_SOURCES) graphics/picross_banner.bmp graphics/picross_panel_stone.bmp graphics/picross_panel_bronze.bmp graphics/picross_panel_iron.bmp graphics/picross_panel_gold.bmp

graphics/picross_banner.bmp: assets/dwarf-forge-banner.png assets/dwarf-stone-panel.png \
                                assets/dwarf-bronze-active.png assets/dwarf-iron-button.png \
                                assets/dwarf-gold-button.png tools/generate_butano_graphics.py
	python3 tools/generate_butano_graphics.py

graphics/picross_panel_stone.bmp graphics/picross_panel_bronze.bmp graphics/picross_panel_iron.bmp graphics/picross_panel_gold.bmp: graphics/picross_banner.bmp
	@test -f $@

source/picross_cell_filled.c: assets/picross-cell-filled.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_filled -s picross_cell_filled

source/picross_cell_filled_solved.c: assets/picross-cell-filled-solved.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_filled_solved -s picross_cell_filled_solved

source/picross_cell_cross.c: assets/picross-cell-cross.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_cross -s picross_cell_cross

source/picross_cell_cross_error.c: assets/picross-cell-cross-error.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_cross_error -s picross_cell_cross_error

include $(LIBBUTANOABS)/butano.mak

ifneq ($(BUILD),$(notdir $(CURDIR)))
GENERATED_OBJECTS := $(notdir $(ASSET_SOURCES:.c=.o))
OFILES_SOURCES += $(GENERATED_OBJECTS)
OFILES += $(GENERATED_OBJECTS)
export OFILES_SOURCES OFILES
endif

ifeq ($(BUILD),$(notdir $(CURDIR)))
$(RUST_LIB): $(RUST_DIR)/Cargo.toml $(RUST_DIR)/src/lib.rs
	cd $(RUST_DIR) && cargo +nightly build -Z build-std=core --target $(RUST_TARGET) --release

$(OUTPUT).elf: $(RUST_LIB)
endif
