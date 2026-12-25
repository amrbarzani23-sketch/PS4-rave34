LIB_MODULES := -lc -lSceLibcInternal -lSceVideoOut -lSceUserService -lSceCommonDialog -lSceWebBrowserDialog -lSceSysmodule

TARGET      := drive_on_snow
TITLE_ID    := SNOW00001
TITLE       := Drive on Snow
CONTENT_ID  := IV0000-SNOW00001_00-DRIVEONSNOW00001

CC      := clang
CXX     := clang++
LD      := ld.lld
TOOLCHAIN := $(OO_PS4_TOOLCHAIN)

CFLAGS   := -target x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -I$(TOOLCHAIN)/include
CXXFLAGS := $(CFLAGS) -std=c++17
LDFLAGS  := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x -L$(TOOLCHAIN)/lib --eh-frame-hdr

.PHONY: all clean

all: $(TARGET).pkg

eboot.elf: src/main.cpp
	$(CXX) $(CXXFLAGS) -c src/main.cpp -o main.o
	$(LD) $(LDFLAGS) $(TOOLCHAIN)/lib/crt1.o main.o $(LIB_MODULES) -o eboot.elf

eboot.bin: eboot.elf
	$(TOOLCHAIN)/bin/linux/create-fself -in=eboot.elf -out=eboot.bin --paid 0x3800000000000011

sce_sys/param.sfo:
	mkdir -p sce_sys
	$(TOOLCHAIN)/bin/linux/PkgTool.Core sfo_new sce_sys/param.sfo
	$(TOOLCHAIN)/bin/linux/PkgTool.Core sfo_setentry sce_sys/param.sfo APP_TYPE --type Integer --maxsize 4 --value 1
	$(TOOLCHAIN)/bin/linux/PkgTool.Core sfo_setentry sce_sys/param.sfo APP_VER --type Utf8 --maxsize 8 --value "01.00"
	$(TOOLCHAIN)/bin/linux/PkgTool.Core sfo_setentry sce_sys/param.sfo ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(TOOLCHAIN)/bin/linux/PkgTool.Core sfo_setentry sce_sys/param.sfo CATEGORY --type Utf8 --maxsize 4 --value "gd"
	$(TOOLCHAIN)/bin/linux/PkgTool.Core sfo_setentry sce_sys/param.sfo CONTENT_ID --type Utf8 --maxsize 48 --value "$(CONTENT_ID)"
	$(TOOLCHAIN)/bin/linux/PkgTool.Core sfo_setentry sce_sys/param.sfo TITLE --type Utf8 --maxsize 128 --value "$(TITLE)"
	$(TOOLCHAIN)/bin/linux/PkgTool.Core sfo_setentry sce_sys/param.sfo TITLE_ID --type Utf8 --maxsize 12 --value "$(TITLE_ID)"
	$(TOOLCHAIN)/bin/linux/PkgTool.Core sfo_setentry sce_sys/param.sfo VERSION --type Utf8 --maxsize 8 --value "01.00"

$(TARGET).pkg: eboot.bin sce_sys/param.sfo
	mkdir -p pkg_layout/sce_sys
	cp eboot.bin pkg_layout/
	cp sce_sys/param.sfo pkg_layout/sce_sys/
	if [ -f sce_sys/icon0.png ]; then cp sce_sys/icon0.png pkg_layout/sce_sys/; fi
	$(TOOLCHAIN)/bin/linux/PkgTool.Core pkg_build pkg_layout/ $(TARGET).pkg

clean:
	rm -rf main.o eboot.elf eboot.bin pkg_layout $(TARGET).pkg
