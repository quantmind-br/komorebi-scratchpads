BUILD_DIR   := build
INSTALL_DIR := $(HOME)/.local/bin
CONFIG_DIR  := $(HOME)/.config/kspad

.PHONY: all build install uninstall clean test

all: build

build:
	cmake -B $(BUILD_DIR) -G "MinGW Makefiles" -DCMAKE_MAKE_PROGRAM=make
	cmake --build $(BUILD_DIR)

test: build
	ctest --test-dir $(BUILD_DIR) -V

install: build
	@mkdir -p "$(INSTALL_DIR)"
	cp $(BUILD_DIR)/kspad.exe  "$(INSTALL_DIR)/kspad.exe"
	cp $(BUILD_DIR)/kspadc.exe "$(INSTALL_DIR)/kspadc.exe"
	@if ! echo "$$PATH" | tr ';' '\n' | grep -qi "$(subst /,.,$(INSTALL_DIR))"; then \
		echo "WARNING: $(INSTALL_DIR) is not in PATH. Add it manually:"; \
		echo '  [Environment]::SetEnvironmentVariable("Path", $$env:Path + ";$(INSTALL_DIR)", "User")'; \
	fi
	@if [ ! -f "$(CONFIG_DIR)/config.json" ]; then \
		mkdir -p "$(CONFIG_DIR)"; \
		cp config.example.json "$(CONFIG_DIR)/config.json"; \
		echo "Created default config at $(CONFIG_DIR)/config.json"; \
	else \
		echo "Config already exists at $(CONFIG_DIR)/config.json, skipping."; \
	fi
	@echo ""
	@echo "=== Installation complete ==="
	@echo "  kspad.exe  -> $(INSTALL_DIR)/kspad.exe"
	@echo "  kspadc.exe -> $(INSTALL_DIR)/kspadc.exe"

uninstall:
	rm -f "$(INSTALL_DIR)/kspad.exe" "$(INSTALL_DIR)/kspadc.exe"
	@echo "Removed kspad and kspadc from $(INSTALL_DIR)"

clean:
	rm -rf $(BUILD_DIR)
