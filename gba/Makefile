TARGET := picross-gba
BUILD := build
SOURCES := source
INCLUDES := include

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
OFILES := $(CFILES:.c=.o)
export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFLAGS := -g -Wall -Wextra -O2 -std=gnu11 -mcpu=arm7tdmi -mtune=arm7tdmi
LDFLAGS := -g $(ARCH)
LIBS := -lgba

include $(DEVKITARM)/gba_rules
