.DEFAULT_GOAL := help

# -----------------------------------------------------------------------------
# Configuration
# -----------------------------------------------------------------------------

CONAN ?= conan
CMAKE ?= cmake
JOBS  ?= 12

BUILD_DIR := build

DEBUG_DIR   := $(BUILD_DIR)/debug
RELEASE_DIR := $(BUILD_DIR)/release

# -----------------------------------------------------------------------------
# Conan dependencies
# -----------------------------------------------------------------------------

.PHONY: conan-debug conan-release

conan-debug:
	$(CONAN) install . \
		-of $(DEBUG_DIR) \
		-s build_type=Debug \
		--build=missing

conan-release:
	$(CONAN) install . \
		-of $(RELEASE_DIR) \
		-s build_type=Release \
		--build=missing

# -----------------------------------------------------------------------------
# CMake configuration
# -----------------------------------------------------------------------------

.PHONY: configure-debug configure-release

configure-debug: conan-debug
	$(CMAKE) -S . -B $(DEBUG_DIR) \
		-DCMAKE_TOOLCHAIN_FILE=$(DEBUG_DIR)/conan_toolchain.cmake \
		-DCMAKE_BUILD_TYPE=Debug

configure-release: conan-release
	$(CMAKE) -S . -B $(RELEASE_DIR) \
		-DCMAKE_TOOLCHAIN_FILE=$(RELEASE_DIR)/conan_toolchain.cmake \
		-DCMAKE_BUILD_TYPE=Release

# -----------------------------------------------------------------------------
# Build
# -----------------------------------------------------------------------------

.PHONY: debug release

debug: configure-debug
	$(CMAKE) --build $(DEBUG_DIR) --parallel $(JOBS)

release: configure-release
	$(CMAKE) --build $(RELEASE_DIR) --parallel $(JOBS)

# -----------------------------------------------------------------------------
# Tests
# -----------------------------------------------------------------------------

.PHONY: test test-debug

test: test-debug

test-debug: debug
	$(CMAKE) --build $(DEBUG_DIR) \
		--target pgtest_tests \
		--parallel $(JOBS)
	ctest --test-dir $(DEBUG_DIR) --output-on-failure

# -----------------------------------------------------------------------------
# Install
# -----------------------------------------------------------------------------

.PHONY: install-debug install-release

install-debug: debug
	$(CMAKE) --install $(DEBUG_DIR)

install-release: release
	$(CMAKE) --install $(RELEASE_DIR)

# -----------------------------------------------------------------------------
# Cleanup
# -----------------------------------------------------------------------------

.PHONY: clean clean-debug clean-release
.PHONY: rebuild-debug rebuild-release

clean:
	rm -rf $(BUILD_DIR)

clean-debug:
	rm -rf $(DEBUG_DIR)

clean-release:
	rm -rf $(RELEASE_DIR)

rebuild-debug: clean-debug
	$(MAKE) debug JOBS=$(JOBS)

rebuild-release: clean-release
	$(MAKE) release JOBS=$(JOBS)

# -----------------------------------------------------------------------------
# Help
# -----------------------------------------------------------------------------

.PHONY: help

help:
	@echo "pgtest build system"
	@echo ""
	@echo "Build:"
	@echo "  make debug              Build Debug"
	@echo "  make release            Build Release"
	@echo "  make test               Build and run tests"
	@echo ""
	@echo "Install:"
	@echo "  make install-debug      Install Debug"
	@echo "  make install-release    Install Release"
	@echo ""
	@echo "Maintenance:"
	@echo "  make clean              Clean all"
	@echo "  make clean-debug        Clean Debug"
	@echo "  make clean-release      Clean Release"
	@echo "  make rebuild-debug      Rebuild Debug"
	@echo "  make rebuild-release   Rebuild Release"
	@echo ""
	@echo "Options:"
	@echo "  JOBS=12                 Parallel build jobs"

