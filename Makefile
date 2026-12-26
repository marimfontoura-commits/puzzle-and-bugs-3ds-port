# Puzzle and Bugs para Nintendo 3DS. Precisa do devkitPro com o grupo 3ds-dev e 3ds-libvorbisidec.
#   make         gera puzzle-and-bugs.3dsx
#   make cia     gera puzzle-and-bugs.cia, para instalar (precisa também do bannertool e do makerom)
#   make clean   apaga o que foi gerado
# Veja BUILDING.md.
ifeq ($(strip $(DEVKITARM)),)
$(error Defina DEVKITARM, por exemplo: export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM)
endif
include $(DEVKITARM)/3ds_rules

NAME    := puzzle-and-bugs
ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
FLAGS   := -g -Wall -Wextra -Wno-missing-field-initializers -Wno-psabi -O2 -std=gnu++20 -fno-rtti -fno-exceptions -ffunction-sections -mword-relocations $(ARCH) \
           -D__3DS__ -I$(CTRULIB)/include -I$(PORTLIBS)/include
LIBS    := -L$(CTRULIB)/lib -L$(PORTLIBS)/lib -lcitro2d -lcitro3d -lvorbisidec -logg -lctru -lm
OBJECTS := $(patsubst source/%.cpp,build/%.o,$(wildcard source/*.cpp))
ATLASES := $(patsubst gfx/%.t3s,romfs/gfx/%.t3x,$(wildcard gfx/*.t3s))
FONTS   := romfs/fonts/small.bcfnt romfs/fonts/text.bcfnt romfs/fonts/big.bcfnt

export APP_TITLE := Puzzle and Bugs
export APP_DESCRIPTION := Leve as joaninhas ao jardim
export APP_AUTHOR := Myriall (Mari Fontoura)

all: $(NAME).3dsx

$(NAME).3dsx: build/$(NAME).elf build/$(NAME).smdh $(ATLASES) $(FONTS) $(wildcard romfs/sound/*)
	3dsxtool $< $@ --smdh=build/$(NAME).smdh --romfs=romfs
	@echo pronto: $@
cia: $(NAME).cia
build/$(NAME).bnr: banner/banner.png banner/banner.wav | build
	bannertool makebanner -i banner/banner.png -a banner/banner.wav -o $@
$(NAME).cia: $(NAME).3dsx build/$(NAME).bnr cia.rsf
	makerom -f cia -target t -exefslogo -elf build/$(NAME).elf -rsf cia.rsf -icon build/$(NAME).smdh -banner build/$(NAME).bnr -o $@
	@echo pronto: $@
build/$(NAME).smdh: icon.png | build
	smdhtool --create "$(APP_TITLE)" "$(APP_DESCRIPTION)" "$(APP_AUTHOR)" $< $@
build/$(NAME).elf: $(OBJECTS)
	$(CXX) -specs=3dsx.specs -g $(ARCH) -Wl,--gc-sections $^ $(LIBS) -o $@
build/%.o: source/%.cpp | build
	$(CXX) -MMD -MP $(FLAGS) -c $< -o $@
romfs/gfx/%.t3x: gfx/%.t3s $(wildcard gfx/*/*.png) | romfs/gfx
	cd gfx && tex3ds -i $*.t3s -o ../$@
romfs/fonts/small.bcfnt: SIZE = 10
romfs/fonts/text.bcfnt: SIZE = 12
romfs/fonts/big.bcfnt: SIZE = 18
romfs/fonts/%.bcfnt: fonts/Vroom-Bold.ttf fonts.txt | romfs/fonts
	mkbcfnt -w fonts.txt -s $(SIZE) -o $@ $<
build romfs/gfx romfs/fonts:
	mkdir -p $@
clean:
	rm -rf build romfs/gfx romfs/fonts $(NAME).3dsx $(NAME).cia
.PHONY: all cia clean
-include $(OBJECTS:.o=.d)
