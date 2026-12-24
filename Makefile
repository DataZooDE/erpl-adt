.PHONY: release debug test test-integration-py test-integration-py-smoke webui clean submodules

BUILD_DIR := build

# Ensure vendored deps (third_party/posthog-telemetry) are present. Best-effort:
# if there's no .git (tarball checkout) or no network, the build falls back to
# telemetry-compiled-out via the CMake guard.
submodules:
	@git submodule update --init --recursive 2>/dev/null || true
VERSION ?= $(or $(shell git describe --tags --always 2>/dev/null | sed 's/^v//'),dev)
JOBS ?= $(shell nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

NINJA := $(shell command -v ninja 2>/dev/null)
ifdef NINJA
    CMAKE_GENERATOR := -G Ninja
else
    BUILD_PARALLEL := --parallel $(JOBS)
endif

release: submodules
	cmake -B $(BUILD_DIR) $(CMAKE_GENERATOR) \
		-DCMAKE_BUILD_TYPE=Release \
		-DERPL_ADT_VERSION=$(VERSION) \
		-DCMAKE_TOOLCHAIN_FILE=$(VCPKG_ROOT)/scripts/buildsystems/vcpkg.cmake
	cmake --build $(BUILD_DIR) $(BUILD_PARALLEL)

debug: submodules
	cmake -B $(BUILD_DIR) $(CMAKE_GENERATOR) \
		-DCMAKE_BUILD_TYPE=Debug \
		-DERPL_ADT_VERSION=$(VERSION) \
		-DCMAKE_TOOLCHAIN_FILE=$(VCPKG_ROOT)/scripts/buildsystems/vcpkg.cmake
	cmake --build $(BUILD_DIR) $(BUILD_PARALLEL)

test: release
	cd $(BUILD_DIR) && ctest --output-on-failure -j $(JOBS)

test-integration-py:
	cd test/integration_py && uv run pytest -v --tb=short

test-integration-py-smoke:
	cd test/integration_py && uv run pytest -v -m smoke

# Build the Flutter web client so CMake can embed it into the erpl-adt
# binary (see CMakeLists.txt's ERPL_ADT_HAVE_WEBUI guard). Requires the
# Flutter SDK; run this once before `make release`/`make debug` if you want
# `erpl-adt catalog webui` to serve the real app instead of the
# instructional fallback message. Re-run after any flutter/erpl_catalog_kit
# change, then re-run `make release` to pick up the new build output.
webui:
	cd flutter/erpl_catalog_kit/example && flutter build web

clean:
	rm -rf $(BUILD_DIR)

# Check the Claude Code plugin (plugins/erpl-adt/): every `erpl-adt …` line must name a real
# command and only flags its --help lists; every skill/command reference must exist.
.PHONY: check-plugin
check-plugin:
	python3 scripts/check_plugin_docs.py --binary $(BUILD_DIR)/erpl-adt

# SQL DoD harness of the catalog UI and MCP apps (scripts/ci/ui_dod): what a
# screen or app shows must equal SQL against a fixture catalog. Needs the built
# binary (ERPL_ADT_BINARY, default build/erpl-adt), the duckdb CLI and pytest.
.PHONY: ui-dod ui-dod-fixtures

ui-dod:
	python3 -m pytest scripts/ci/ui_dod

# Regenerate the checked-in payloads and expected values from the fixture.
ui-dod-fixtures:
	python3 scripts/ci/ui_dod/export_fixtures.py

# The same tests in /usr/bin/chromium against dist/web (needs `npm ci` in
# packages/erpl-adt-ui).
.PHONY: ui-dod-browser

ui-dod-browser:
	UI_DOD_BROWSER=1 python3 -m pytest scripts/ci/ui_dod -m browser
