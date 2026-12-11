BUILD_DIR = build
# Tiny3D needs libdragon's preview APIs
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk

# Tiny3D (https://github.com/HailToDodongo/tiny3d), built in place
T3D_DIR ?= $(HOME)/tiny3d
include $(T3D_DIR)/t3d.mk

N64_CFLAGS += -std=gnu2x -O2
# the chapters' worlds, scripts and words run once, or hardly at all: small rather than fast (the
# program takes its memory from the levels)
SMALL = levels levels2 chapters chapters2 game story hud save course arena coop
$(SMALL:%=$(BUILD_DIR)/src/%.o): N64_CFLAGS += -Os
# Dev builds: `make DEV_CHAPTER=3` boots straight into chapter 3 (no story pages)
ifdef DEV_CHAPTER
N64_CFLAGS += -DDEV_CHAPTER=$(DEV_CHAPTER)
endif
# DEV_SPAWN=x,y,z: start there (Unreal centimetres, as the Unreal version's -Spawn=)
ifdef DEV_SPAWN
N64_CFLAGS += -DDEV_SPAWN=$(DEV_SPAWN)
endif
# DEV_AUTO=1: Sparky wanders, jumps and swipes by himself (soak tests, screenshots); 2: welds; 3: climbs
ifdef DEV_AUTO
N64_CFLAGS += -DDEV_AUTO=$(DEV_AUTO)
endif
# DEV_WAVE=n: chapter 2 straight into the cage at round n, chapter 6 at wave n (3: the boss)
ifdef DEV_WAVE
N64_CFLAGS += -DDEV_WAVE=$(DEV_WAVE)
endif
# DEV_KEYS=3 (chapter 8: the Guardian), DEV_BERRIES=3 (chapter 5: the sneaking), DEV_HAT=1, DEV_GOD=1
ifdef DEV_KEYS
N64_CFLAGS += -DDEV_KEYS=$(DEV_KEYS)
endif
ifdef DEV_BERRIES
N64_CFLAGS += -DDEV_BERRIES=$(DEV_BERRIES)
endif
ifdef DEV_HAT
N64_CFLAGS += -DDEV_HAT=1
endif
ifdef DEV_GOD
N64_CFLAGS += -DDEV_GOD=1
endif
# DEV_COOP=1: two players, with Leo played by the computer through pad 2's controls (no pad 2 needed);
# 2: Leo stands still
ifdef DEV_COOP
N64_CFLAGS += -DDEV_COOP=$(DEV_COOP)
endif
# DEV_ZCHECK=1: list the level's faces that share a plane (they flicker)
ifdef DEV_ZCHECK
N64_CFLAGS += -DDEV_ZCHECK=1
endif
# DEV_BOXY=1: models of plain boxes again (to compare the rounded ones' cost)
ifdef DEV_BOXY
N64_CFLAGS += -DDEV_BOXY=1
endif
# DEV_LINEUP=1..6: every character model in a row in front of the camera
ifdef DEV_LINEUP
N64_CFLAGS += -DDEV_LINEUP=$(DEV_LINEUP)
endif
# DEV_CAM=yaw,pitch,dist: hold the camera there (screenshots)
ifdef DEV_CAM
N64_CFLAGS += -DDEV_CAM=$(DEV_CAM)
endif
# DEV_CAMCHECK=1: log how often a camera's view of its character is blocked, or too close
ifdef DEV_CAMCHECK
N64_CFLAGS += -DDEV_CAMCHECK=1
endif
# DEV_SWAP=1 (with DEV_COOP): player 1 is Leo
ifdef DEV_SWAP
N64_CFLAGS += -DDEV_SWAP=1
endif
# DEV_SHOTS=3,6.5,10: screenshots at those seconds, out through the log (tools/shots.py);
# DEV_PRESS=1: press A every 1.2 s (through menus, story pages and dialog)
ifdef DEV_SHOTS
N64_CFLAGS += -DDEV_SHOTS=$(DEV_SHOTS)
endif
ifdef DEV_PRESS
N64_CFLAGS += -DDEV_PRESS=1
endif
# DEV_STORY=1: with DEV_CHAPTER, start at its story pages; DEV_TITLE=1: the title, pressing start by itself
ifdef DEV_STORY
N64_CFLAGS += -DDEV_STORY=1
endif

SRC = $(sort $(wildcard src/*.c))

TEXTURES = T_Asphalt T_Awning T_Bark T_Blanket T_Bog T_Brick T_Cage T_Carpet T_Computer T_Crate T_Crystal \
           T_Dumpster T_Energy T_Fungus T_Glass T_Grass T_Grate T_Hazard T_Hull T_Island T_Jelly T_JungleGrass \
           T_Leaves T_Lily T_Marble T_Mat T_Pad T_Panel T_Planks T_Plasma T_Rock T_Rune T_Stucco T_Styro T_Thatch \
           T_Tile T_Velcro T_Water T_White $(TEXTURES_MORE)
# chapter 10's (tools/make_textures_more.py), and part two's (tools/make_textures_part2.py)
TEXTURES_MORE = T_Station T_Circuit T_Prison T_Chrome T_Checker T_Dirt T_Ice T_Void T_Rust T_Curb
SOUNDS = Jump DoubleJump Land Footstep1 Footstep2 Swipe Pounce GroundPound Hit Poof Hurt Meow1 Meow2 Meow3 Purr Hiss \
         Catnip Pickup Styro Velcro Talk MenuMove MenuSelect Pause Objective Checkpoint Bark Growl LaserWarn \
         LaserBlast Explosion Alarm Weld Zap Steam Hyperspace Cheer Boing Splash HatCraft ChapterStart \
         ChapterComplete Death Clang Gun OneUp Chirp1 Chirp2 Roar Portal Correct Wrong
MUSIC = MusicTitle MusicCranberry MusicChinatown MusicPirates MusicCrisis MusicJungle MusicLabyrinth MusicDimension
# chapter 10's (tools/make_audio_more.py)
SOUNDS_MORE = RobotStep RobotHurt Beep ForceField Drone
MUSIC_MORE = MusicStation MusicWhiskertron
# part two's (tools/make_audio_part2.py)
SOUNDS_PART2 = Engine Bazooka Boost Go Ring Crush
MUSIC_PART2 = MusicRace MusicEmergency MusicTruck MusicRocket MusicSingularity MusicFinale
# Leo's voice (tools/make_audio_leo.py)
SOUNDS_LEO = LeoHurt1 LeoHurt2 LeoFall LeoDown

ROM_ASSETS = $(TEXTURES:%=filesystem/textures/%.sprite) \
             $(SOUNDS:%=filesystem/sfx/%.wav64) $(SOUNDS_MORE:%=filesystem/sfx/%.wav64) \
             $(MUSIC:%=filesystem/music/%.wav64) $(MUSIC_MORE:%=filesystem/music/%.wav64) \
             $(SOUNDS_PART2:%=filesystem/sfx/%.wav64) $(MUSIC_PART2:%=filesystem/music/%.wav64) \
             $(SOUNDS_LEO:%=filesystem/sfx/%.wav64)

all: sparkyleo.z64

# ---- textures: painted by tools/make_textures*.py at 128x128, shrunk to 64x64 in 16 colours (CI4)
$(BUILD_DIR)/textures/.stamp: tools/make_textures.py tools/make_textures_more.py tools/make_textures_part2.py tools/shrink_textures.py
	@echo "    [GEN] textures"
	@python3 tools/make_textures.py $(BUILD_DIR)/textures/full > /dev/null
	@python3 tools/make_textures_more.py $(BUILD_DIR)/textures/full > /dev/null
	@python3 tools/make_textures_part2.py $(BUILD_DIR)/textures/full > /dev/null
	@python3 tools/shrink_textures.py $(BUILD_DIR)/textures/full $(BUILD_DIR)/textures
	@touch $@

$(BUILD_DIR)/textures/%.png: $(BUILD_DIR)/textures/.stamp ;
.PRECIOUS: $(BUILD_DIR)/textures/%.png

filesystem/textures/T_White.sprite: $(BUILD_DIR)/textures/T_White.png
	@mkdir -p $(dir $@)
	@echo "    [SPRITE] $@"
	@$(N64_MKSPRITE) -f I4 -o $(dir $@) $<

filesystem/textures/%.sprite: $(BUILD_DIR)/textures/%.png
	@mkdir -p $(dir $@)
	@echo "    [SPRITE] $@"
	@$(N64_MKSPRITE) -f CI4 -o $(dir $@) $<

# ---- sounds and music: synthesized by tools/make_audio.py (the Unreal version's), and
# tools/make_audio_more.py (chapter 10's)
$(BUILD_DIR)/audio/.stamp: tools/make_audio.py
	@echo "    [GEN] audio (takes a few minutes)"
	@mkdir -p $(BUILD_DIR)/audio
	@AUDIO_OUT=$(BUILD_DIR)/audio python3 tools/make_audio.py > /dev/null
	@touch $@

$(BUILD_DIR)/audiomore/.stamp: tools/make_audio_more.py tools/make_audio.py
	@echo "    [GEN] chapter 10 audio"
	@mkdir -p $(BUILD_DIR)/audiomore
	@AUDIO_OUT=$(BUILD_DIR)/audiomore python3 tools/make_audio_more.py > /dev/null
	@touch $@

$(BUILD_DIR)/audiopart2/.stamp: tools/make_audio_part2.py tools/make_audio.py
	@echo "    [GEN] part two audio"
	@mkdir -p $(BUILD_DIR)/audiopart2
	@AUDIO_OUT=$(BUILD_DIR)/audiopart2 python3 tools/make_audio_part2.py > /dev/null
	@touch $@

$(BUILD_DIR)/audioleo/.stamp: tools/make_audio_leo.py tools/make_audio.py
	@echo "    [GEN] Leo's voice"
	@mkdir -p $(BUILD_DIR)/audioleo
	@AUDIO_OUT=$(BUILD_DIR)/audioleo python3 tools/make_audio_leo.py > /dev/null
	@touch $@

$(BUILD_DIR)/audio/%.wav: $(BUILD_DIR)/audio/.stamp ;
$(BUILD_DIR)/audiomore/%.wav: $(BUILD_DIR)/audiomore/.stamp ;
$(BUILD_DIR)/audiopart2/%.wav: $(BUILD_DIR)/audiopart2/.stamp ;
$(BUILD_DIR)/audioleo/%.wav: $(BUILD_DIR)/audioleo/.stamp ;
.PRECIOUS: $(BUILD_DIR)/audio/%.wav $(BUILD_DIR)/audiomore/%.wav $(BUILD_DIR)/audiopart2/%.wav $(BUILD_DIR)/audioleo/%.wav

$(SOUNDS:%=filesystem/sfx/%.wav64): filesystem/sfx/%.wav64: $(BUILD_DIR)/audio/%.wav
	@mkdir -p $(dir $@)
	@echo "    [SFX] $@"
	@$(N64_AUDIOCONV) --wav-mono --wav-resample 22050 --wav-compress 1 -o $(dir $@) $<

$(SOUNDS_MORE:%=filesystem/sfx/%.wav64): filesystem/sfx/%.wav64: $(BUILD_DIR)/audiomore/%.wav
	@mkdir -p $(dir $@)
	@echo "    [SFX] $@"
	@$(N64_AUDIOCONV) --wav-mono --wav-resample 22050 --wav-compress 1 -o $(dir $@) $<

$(MUSIC:%=filesystem/music/%.wav64): filesystem/music/%.wav64: $(BUILD_DIR)/audio/%.wav
	@mkdir -p $(dir $@)
	@echo "    [MUSIC] $@"
	@$(N64_AUDIOCONV) --wav-resample 22050 --wav-compress 1 -o $(dir $@) $<

$(MUSIC_MORE:%=filesystem/music/%.wav64): filesystem/music/%.wav64: $(BUILD_DIR)/audiomore/%.wav
	@mkdir -p $(dir $@)
	@echo "    [MUSIC] $@"
	@$(N64_AUDIOCONV) --wav-resample 22050 --wav-compress 1 -o $(dir $@) $<

$(SOUNDS_PART2:%=filesystem/sfx/%.wav64): filesystem/sfx/%.wav64: $(BUILD_DIR)/audiopart2/%.wav
	@mkdir -p $(dir $@)
	@echo "    [SFX] $@"
	@$(N64_AUDIOCONV) --wav-mono --wav-resample 22050 --wav-compress 1 -o $(dir $@) $<

$(SOUNDS_LEO:%=filesystem/sfx/%.wav64): filesystem/sfx/%.wav64: $(BUILD_DIR)/audioleo/%.wav
	@mkdir -p $(dir $@)
	@echo "    [SFX] $@"
	@$(N64_AUDIOCONV) --wav-mono --wav-resample 22050 --wav-compress 1 -o $(dir $@) $<

$(MUSIC_PART2:%=filesystem/music/%.wav64): filesystem/music/%.wav64: $(BUILD_DIR)/audiopart2/%.wav
	@mkdir -p $(dir $@)
	@echo "    [MUSIC] $@"
	@$(N64_AUDIOCONV) --wav-resample 22050 --wav-compress 1 -o $(dir $@) $<

$(BUILD_DIR)/sparkyleo.dfs: $(ROM_ASSETS)
$(BUILD_DIR)/sparkyleo.elf: $(SRC:%.c=$(BUILD_DIR)/%.o)

sparkyleo.z64: N64_ROM_TITLE = "Sparky and Leo"
sparkyleo.z64: N64_ROM_SAVETYPE = eeprom4k
sparkyleo.z64: $(BUILD_DIR)/sparkyleo.dfs

run: sparkyleo.z64
	$(HOME)/ares/build/rundir/bin/ares $(CURDIR)/sparkyleo.z64

# SummerCart64 over USB (needs sc64deployer on the PATH; N64 off). `make upload` copies the ROM to
# the SD card next to the others; `make upload-run` boots straight into it from the cart's RAM,
# for testing with the USB log (`sc64deployer debug`)
SD_ROM ?= /N64 ROMS/sparkyleo.z64
upload: sparkyleo.z64
	sc64deployer reset
	sc64deployer sd upload sparkyleo.z64 "$(SD_ROM)"

upload-run: sparkyleo.z64
	sc64deployer upload --save-type eeprom4k sparkyleo.z64

clean:
	rm -rf $(BUILD_DIR) filesystem sparkyleo.z64

-include $(wildcard $(BUILD_DIR)/src/*.d)

.PHONY: all run upload upload-run clean
