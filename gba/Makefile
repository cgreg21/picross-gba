# Picross GBA built with C++ and Butano.
TARGET := picross-gba
BUILD := build

ifneq ($(BUILD),$(notdir $(CURDIR)))
.DEFAULT_GOAL := all
else
.DEFAULT_GOAL := $(abspath $(CURDIR)/../$(TARGET).gba)
endif
LIBBUTANO := ../butano/butano
PYTHON := python3
SOURCES := source source/core source/butano source/game source/game/ui source/game/screens source/game/play source/game/persist source/game/run
INCLUDES := include source source/core source/butano source/game source/game/ui source/game/screens source/game/play source/game/persist source/game/run ../butano/common/include
DATA :=
GRAPHICS := graphics ../butano/common/graphics
AUDIO := audio
AUDIOBACKEND := maxmod
AUDIOTOOL :=
DMGAUDIO :=
DMGAUDIOBACKEND := null
ROMTITLE := PICROSS GBA
ROMCODE := PCRS
# Butano links without libc: keep GCC from turning loops into strlen calls.
USERFLAGS := -fno-tree-loop-distribute-patterns
USERCXXFLAGS :=
USERASFLAGS :=
USERLDFLAGS :=
USERLIBDIRS := $(DEVKITPRO)/libgba
USERLIBS = -lgba
DEFAULTLIBS :=
STACKTRACE :=
USERBUILD :=
EXTTOOL :=

ifndef LIBBUTANOABS
export LIBBUTANOABS := $(realpath $(LIBBUTANO))
endif

ifeq ($(BUILD),$(notdir $(CURDIR)))
OFILES_SOURCES += picross_banner_bn_gfx.o picross_panel_stone_bn_gfx.o picross_panel_bronze_bn_gfx.o picross_panel_iron_bn_gfx.o picross_panel_gold_bn_gfx.o picross_cursor_bn_gfx.o
OFILES += picross_banner_bn_gfx.o picross_panel_stone_bn_gfx.o picross_panel_bronze_bn_gfx.o picross_panel_iron_bn_gfx.o picross_panel_gold_bn_gfx.o picross_cursor_bn_gfx.o
endif

ASSET_SOURCES := source/picross_cell_filled.cpp source/picross_cell_filled_solved.cpp \
                 source/picross_cell_cross.cpp source/picross_cell_cross_error.cpp

$(BUILD): $(ASSET_SOURCES) source/picross_title_background.h source/picross_skin_data.h audio/picross_theme.mod graphics/picross_banner.bmp graphics/picross_panel_stone.bmp graphics/picross_panel_bronze.bmp graphics/picross_panel_iron.bmp graphics/picross_panel_gold.bmp graphics/picross_cursor.bmp

source/picross_title_background.h: assets/dwarf-forge-banner.png tools/generate_butano_graphics.py
	python3 tools/generate_butano_graphics.py

audio/picross_theme.mod: tools/generate_audio.py tools/audio_music.py tools/audio_mod.py tools/audio_sfx.py
	python3 tools/generate_audio.py

source/picross_skin_data.h: assets/dwarf-picross-sheet.png tools/generate_skin.py
	python3 tools/generate_skin.py

graphics/picross_banner.bmp: assets/dwarf-forge-banner.png assets/dwarf-stone-panel.png \
                                assets/dwarf-bronze-active.png assets/dwarf-iron-button.png \
                                assets/dwarf-gold-button.png tools/generate_butano_graphics.py
	python3 tools/generate_butano_graphics.py

graphics/picross_panel_stone.bmp graphics/picross_panel_bronze.bmp graphics/picross_panel_iron.bmp graphics/picross_panel_gold.bmp graphics/picross_cursor.bmp: graphics/picross_banner.bmp
	@test -f $@

source/picross_cell_filled.cpp: assets/picross-cell-filled.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_filled -s picross_cell_filled
	sed -i 's/^const unsigned short /extern const unsigned short /' source/picross_cell_filled.c
	mv source/picross_cell_filled.c source/picross_cell_filled.cpp

source/picross_cell_filled_solved.cpp: assets/picross-cell-filled-solved.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_filled_solved -s picross_cell_filled_solved
	sed -i 's/^const unsigned short /extern const unsigned short /' source/picross_cell_filled_solved.c
	mv source/picross_cell_filled_solved.c source/picross_cell_filled_solved.cpp

source/picross_cell_cross.cpp: assets/picross-cell-cross.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_cross -s picross_cell_cross
	sed -i 's/^const unsigned short /extern const unsigned short /' source/picross_cell_cross.c
	mv source/picross_cell_cross.c source/picross_cell_cross.cpp

source/picross_cell_cross_error.cpp: assets/picross-cell-cross-error.png
	grit $< -gb -gB16 -gu16 -gT FF00FF -ftc -o source/picross_cell_cross_error -s picross_cell_cross_error
	sed -i 's/^const unsigned short /extern const unsigned short /' source/picross_cell_cross_error.c
	mv source/picross_cell_cross_error.c source/picross_cell_cross_error.cpp

include $(LIBBUTANOABS)/butano.mak

ifneq ($(BUILD),$(notdir $(CURDIR)))
GENERATED_OBJECTS := $(notdir $(ASSET_SOURCES:.cpp=.o))
OFILES_SOURCES += $(GENERATED_OBJECTS)
OFILES += $(GENERATED_OBJECTS)
export OFILES_SOURCES OFILES
endif
