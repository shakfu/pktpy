ROOTDIR := $(shell pwd)
SRCDIR := $(ROOTDIR)/source
PROJECTS := $(SRCDIR)/projects
PYDIR := $(PROJECTS)/py
PKG_NAME = pktpy
MAX_VERSIONS := 8 9

.phony: all build clean setup update-submodules link snap test sync-check sync

all: build


build: clean
	@mkdir -p build && cd build && \
		cmake .. && \
		cmake --build . --config Release


test:
	@cmake -S . -B build && \
		cmake --build build --config Release --target pktpy_code_tests pktpy_object_module_test pktpy_repl_test pktpy_convert_test pktpy_preset_test pktpy_deferred_test pktpy_api_test pktpy_ext_call_test pktpy_timeout_test pktpy_modules_test pktpy_modules_diff_test -j 6 && \
		cd build && ctest -C Release --output-on-failure && \
		cd .. && PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=source/projects/pktpy/modules uv run --no-project --with pytest -- \
			python -m pytest -q -p no:cacheprovider source/scripts/tests source/projects/pktpy/tests

clean:
	@rm -rf externals build

# Merge upstream commits into pktpy_code, pktpy_repl and their deps.
# Reads ../mx-code-adapters and ../py; see source/scripts/sync_upstream.json.
sync-check:
	@cd source/scripts && python3 sync_upstream.py check

sync:
	@cd source/scripts && python3 sync_upstream.py sync


setup: update-submodules link
	$(call section,"setup complete")

update-submodules:
	$(call section,"updating git submodules")
	@git submodule init && git submodule update

link:
	$(call section,"symlink to Max 'Packages' Directories")
	@for MAX_VERSION in $(MAX_VERSIONS); do \
		MAX_DIR="Max $${MAX_VERSION}" ; \
		PACKAGES="$(HOME)/Documents/$${MAX_DIR}/Packages" ; \
		PY_PACKAGE="$${PACKAGES}/$(PKG_NAME)" ; \
		if [ -d "$${PACKAGES}" ]; then \
			echo "symlinking to $${PY_PACKAGE}" ; \
			if ! [ -L "$${PY_PACKAGE}" ]; then \
				ln -s "$(ROOTDIR)" "$${PY_PACKAGE}" ; \
				echo "... symlink created" ; \
			else \
				echo "... symlink already exists" ; \
			fi \
		fi \
	done

snap:
	@git add --all . && git commit -m 'snap' && git push

