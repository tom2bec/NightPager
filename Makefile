# Headless FlyThings build for NightPager.
# Adapted from references/tc002-community/device/flythings-build/Makefile
# Produces the /tmp sideload bundle:
#   dist/libzkgui.so
#   dist/ui/main.ftu
#   dist/ui/audio/ding.mp3
#   dist/ui/audio/alarm.mp3
#   dist/EasyUI.cfg
# Community sideload (tc002-os/sideload/os, lyrics-player) then moves
# those same three names onto /tmp so zkswe can open resPath+getAppName().

TOOLCHAIN := toolchain/toolchain
CXX       := $(TOOLCHAIN)/bin/arm-linux-gnueabihf-g++
APP       := device
PKG       := packages
DIST      := dist
OUT       := $(DIST)/libzkgui.so
DIST_FTU  := $(DIST)/ui/main.ftu
DIST_DING := $(DIST)/ui/audio/ding.mp3
DIST_ALARM := $(DIST)/ui/audio/alarm.mp3
DIST_CFG  := $(DIST)/EasyUI.cfg
BUILD_DIR := build

DEP_INC := easyui base-utility log zkhardware transfer-protocols audio-utility base-json ffmpeg z
BOOST_INC ?= /opt/boost
# Extra packages are opt-in, matching the community Makefile. NightPager does
# not add zknet (radio power path).
EXTRA_PKGS ?=
EXTRA_LIBS ?=
ALL_PKGS := $(DEP_INC) $(EXTRA_PKGS)
INCLUDES := -I$(APP)/src -I$(APP)/src/uart -I$(APP)/src/utils -I$(APP)/src/managers \
            $(foreach d,$(ALL_PKGS),-I$(PKG)/$(d)/include) -I$(BOOST_INC)

# IDE-injected globals required for Z21 load-time symbol compatibility.
PLATFORM ?= __PLATFORM_Z21__
CXXFLAGS := -c -MMD -MP -fmessage-length=0 -pipe -Wformat -Werror=format-security \
            -fstack-protector -fno-caller-saves -fexceptions -fPIC \
            -std=gnu++11 -O3 -DLOG_TAG='"zkgui"' -D$(PLATFORM) $(INCLUDES)

# App resolves framework symbols at load time; do not use -z,defs.
# Do not use --unresolved-symbols=ignore-all: MI_AO_* must be bound via DT_NEEDED.
LDFLAGS := -shared -Wl,-z,now -Wl,-z,relro -Wl,--warn-common \
           -Wl,-z,combreloc -Wl,--warn-once
# Community layout: registry packages under packages/<pkg>/lib, plus the
# SigmaStar/media .so set in packages/device-audio/lib (libmi_ao, libmi_sys,
# libmi_common, libcam_os_wrapper, libzkmedia). Linking those shared objects
# is what writes DT_NEEDED so the device loader pulls libmi_ao.so before
# initLib. libcam_os_wrapper.so resolves CamOsRwsem* used by libmi_ao.
LIBDIRS := $(foreach d,$(ALL_PKGS),-L$(PKG)/$(d)/lib) -L$(PKG)/device-audio/lib
# Same group and order as references/tc002-community/device/flythings-build.
# -lmi_ao -lmi_sys -lmi_common -lcam_os_wrapper -lzkmedia must be real .so
# files: that is what writes DT_NEEDED. audio-utility.a only references
# MI_AO_*; without -lmi_ao those symbols stay UND and the loader never
# opens libmi_ao.so. Official Z21 audio-utility lists cam_os_wrapper.
DEVICE_AUDIO_LIBS := -lmi_ao -lmi_sys -lmi_common -lcam_os_wrapper
ifneq ($(wildcard $(PKG)/device-audio/lib/libzkmedia.so),)
DEVICE_AUDIO_LIBS += -lzkmedia
endif
LIBS    := -Wl,--start-group -leasyui -lzkhardware -llog -lbase-utility -ltransfer-protocols \
           -laudio-utility -lbase-json -lpthread \
           -lavformat -lavcodec -lavfilter -lavdevice -lswscale -lswresample -lavutil -lz \
           $(DEVICE_AUDIO_LIBS) $(EXTRA_LIBS) -Wl,--end-group

DEVICE_AUDIO_REQUIRED := \
	$(PKG)/device-audio/lib/libmi_ao.so \
	$(PKG)/device-audio/lib/libmi_sys.so \
	$(PKG)/device-audio/lib/libmi_common.so \
	$(PKG)/device-audio/lib/libcam_os_wrapper.so

# logic/*.cc are included by activity/*.cpp, not compiled as TUs.
SRCS := $(shell find $(APP)/src \( -name '*.cpp' -o -name '*.c' \) -not -path '*/logic/*')
OBJS := $(patsubst $(APP)/%,$(BUILD_DIR)/%.o,$(SRCS))
LOGIC := $(shell find $(APP)/src/logic -name '*.cc' 2>/dev/null)

SRCLIST := $(BUILD_DIR)/.srclist
$(shell mkdir -p $(BUILD_DIR) && printf '%s\n' $(sort $(SRCS)) > $(SRCLIST).new && \
        (cmp -s $(SRCLIST).new $(SRCLIST) || mv $(SRCLIST).new $(SRCLIST)) && rm -f $(SRCLIST).new)

all: $(OUT) $(DIST_FTU) $(DIST_DING) $(DIST_ALARM) $(DIST_CFG)

$(BUILD_DIR)/%.o: $(APP)/% $(LOGIC)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $< -o $@

-include $(shell find $(BUILD_DIR) -name '*.d' 2>/dev/null)

$(OUT): $(OBJS) $(SRCLIST) $(DEVICE_AUDIO_REQUIRED)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $(LIBDIRS) -o $@ $(OBJS) $(LIBS)
	$(TOOLCHAIN)/bin/arm-linux-gnueabihf-strip --strip-unneeded $@
	@echo "=== built $(OUT) ==="
	@$(TOOLCHAIN)/bin/arm-linux-gnueabihf-readelf -h $@ | grep -E 'Class|Machine|Type'
	@$(TOOLCHAIN)/bin/arm-linux-gnueabihf-readelf -d $@ | grep NEEDED
	@$(TOOLCHAIN)/bin/arm-linux-gnueabihf-readelf -d $@ | grep -q 'libmi_ao\.so' || \
		(echo "error: $(OUT) is missing DT_NEEDED libmi_ao.so" >&2; exit 1)
	@$(TOOLCHAIN)/bin/arm-linux-gnueabihf-readelf -d $@ | grep -q 'libmi_sys\.so' || \
		(echo "error: $(OUT) is missing DT_NEEDED libmi_sys.so" >&2; exit 1)
	@$(TOOLCHAIN)/bin/arm-linux-gnueabihf-readelf -d $@ | grep -q 'libmi_common\.so' || \
		(echo "error: $(OUT) is missing DT_NEEDED libmi_common.so" >&2; exit 1)
	@$(TOOLCHAIN)/bin/arm-linux-gnueabihf-readelf -d $@ | grep -q 'libcam_os_wrapper\.so' || \
		(echo "error: $(OUT) is missing DT_NEEDED libcam_os_wrapper.so" >&2; exit 1)

# EasyUI opens resPath + getAppName() before onCreate. NightPager returns
# "main.ftu"; the file is the official empty-window stub (no LED widgets).
$(DIST_FTU): $(APP)/ui/main.ftu
	@mkdir -p $(dir $@)
	cp $< $@

$(DIST_DING): $(APP)/resources/audio/ding.mp3
	@mkdir -p $(dir $@)
	cp $< $@

$(DIST_ALARM): $(APP)/resources/audio/alarm.mp3
	@mkdir -p $(dir $@)
	cp $< $@

$(DIST_CFG): $(APP)/EasyUI.cfg
	@mkdir -p $(dir $@)
	cp $< $@

clean:
	rm -rf $(BUILD_DIR) $(DIST)

.PHONY: all clean
