include $(DEVKITARM)/3ds_rules
CTRULIB := $(DEVKITPRO)/libctru
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
all: owldefense.3dsx
romfs/sprites.t3x: gfx/sprites.t3s $(wildcard gfx/*.png)
	mkdir -p romfs
	tex3ds -i $< -o $@
owldefense.elf: source/main.c source/path.h
	$(CC) -O2 -Wall $(ARCH) -D__3DS__ -I$(CTRULIB)/include $< -specs=3dsx.specs $(ARCH) -L$(CTRULIB)/lib -lcitro2d -lcitro3d -lctru -lm -o $@
owldefense.smdh:
	smdhtool --create "Owl Defense" "Test build" "homebrew" $(CTRULIB)/default_icon.png $@
owldefense.3dsx: owldefense.elf owldefense.smdh romfs/sprites.t3x
	3dsxtool $< $@ --smdh=owldefense.smdh --romfs=romfs
