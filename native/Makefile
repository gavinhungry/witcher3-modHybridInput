# Override TOOLCHAIN to point at a specific mingw-w64 bin dir (with trailing /)
TOOLCHAIN ?=
CC := $(TOOLCHAIN)x86_64-w64-mingw32-gcc
CXX := $(TOOLCHAIN)x86_64-w64-mingw32-g++

BUILD := build
VERSION ?= dev
STAGE := $(BUILD)/package
SCRIPTS := mods/modHybridInput/content/scripts/local
MH_REV := 8af6b4acae5a9388fd742b56fa79ece89d96f823
MH_SHA256 := 6c0334d09607da1c4a34a68b5febf0cf24c5810cae842eda13c9c24ea4196adb
MINHOOK := $(BUILD)/deps/minhook
MH_READY := $(MINHOOK)/.ready-$(MH_REV)

CFLAGS := -O2 -Wall -I$(MINHOOK)/include
CXXFLAGS := $(CFLAGS) -std=c++17
LDFLAGS := -shared -static -static-libgcc -static-libstdc++ -s -Wl,--no-insert-timestamp

SRCS := $(wildcard src/*.cpp)
MH_SRCS := buffer.c hook.c trampoline.c hde/hde64.c

OBJS := $(SRCS:%.cpp=$(BUILD)/%.o) $(MH_SRCS:%.c=$(BUILD)/minhook/%.o)

all: $(BUILD)/dinput8.dll $(BUILD)/MinHook-LICENSE.txt

$(MH_READY):
	mkdir -p $(BUILD)/deps
	curl -fsSL https://codeload.github.com/TsudaKageyu/minhook/tar.gz/$(MH_REV) -o $(MINHOOK).tar.gz
	echo "$(MH_SHA256)  $(MINHOOK).tar.gz" | sha256sum -c -
	rm -rf $(MINHOOK)
	mkdir -p $(MINHOOK)
	tar -xzf $(MINHOOK).tar.gz --strip-components=1 -C $(MINHOOK)
	rm $(MINHOOK).tar.gz
	touch $@

$(BUILD)/MinHook-LICENSE.txt: $(MH_READY)
	cp $(MINHOOK)/LICENSE.txt $@

$(BUILD)/dinput8.dll: $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $^

$(BUILD)/%.o: %.cpp $(MH_READY)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD)/minhook/%.o: $(MH_READY)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $(MINHOOK)/src/$*.c

dist: all
	rm -rf $(STAGE)
	mkdir -p $(STAGE)/bin/x64_dx12 $(STAGE)/$(SCRIPTS) ../dist
	cp $(BUILD)/dinput8.dll hybridinput.ini $(STAGE)/bin/x64_dx12/
	cp ../$(SCRIPTS)/*.ws $(STAGE)/$(SCRIPTS)/
	cp $(BUILD)/MinHook-LICENSE.txt $(STAGE)/
	cd $(STAGE) && zip -qrX HybridInput.zip bin mods MinHook-LICENSE.txt
	mv $(STAGE)/HybridInput.zip "../dist/HybridInput-$(VERSION).zip"

clean:
	rm -rf $(STAGE) $(BUILD)/src $(BUILD)/minhook $(BUILD)/third_party
	rm -f $(BUILD)/dinput8.dll $(BUILD)/MinHook-LICENSE.txt

distclean:
	rm -rf $(BUILD)

.PHONY: all dist clean distclean
