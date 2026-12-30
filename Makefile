# tam-ring: Tamlinux's authorization and credential hub.
# Plain Make; no other build system.
#
#   make            build build/tam-ring and build/tam-ring-polkit
#   make test       unit tests and command-line tests
#   make sanitize   the same tests built with ASan and UBSan
#   make install    install to PREFIX (default $HOME/.local); the user unit
#                   starts tam-ring-polkit from that BINDIR
#   make uninstall  remove what install put there
#   make clean      remove build/

PREFIX ?= $(HOME)/.local
BINDIR ?= $(PREFIX)/bin
DATADIR ?= $(PREFIX)/share
SYSTEMD_USER_DIR ?= $(DATADIR)/systemd/user
LIBTAM_PREFIX ?= $(HOME)/.local
ATOM_PREFIX ?= $(HOME)/.local
TAM_PANE ?= ../tam-pane/build/tam-pane
B ?= build
PKG_CONFIG ?= pkg-config
VERSION := $(shell tr -d '[:space:]' < VERSION)
LUA ?= lua5.5
TIMING ?= 1
export TIMING

# The timer needs Lua 5.5 with the bit and ffi modules that tam-moon installs.
# Without them, or with "make MAKE_TIMER=", the same stages run without
# progress lines, times, stall checks or the block on sudo and pkexec in tests.
ifneq ($(origin MAKE_TIMER),command line)
MAKE_TIMER  := $(LUA) $(CURDIR)/tools/make-timer.lua
ifneq ($(shell TAM_MAKE_STAGE_WAIT_FILE= $(MAKE_TIMER) wait true >/dev/null 2>&1 && echo yes),yes)
MAKE_TIMER  :=
ifeq ($(MAKELEVEL),0)
$(warning no timing, stall checks or root block: $(LUA) cannot load bit and ffi; install tam-moon)
endif
endif
endif
RUN_SESSION  = $(if $(MAKE_TIMER),$(MAKE_TIMER) session,sh -c 'shift; exec "$$@"' _)
RUN_STAGE    = $(if $(MAKE_TIMER),$(MAKE_TIMER) run,sh -c 'shift; exec "$$@"' _)
RUN_EACH     = $(if $(MAKE_TIMER),$(MAKE_TIMER) each,sh -c 'shift; for c; do sh -c "$$c" || exit 1; done' _)
# Build stages use every CPU, or share the jobs of an outer "make -j".
JOBS        ?= $(shell nproc)
PAR          = $(if $(findstring jobserver,$(MAKEFLAGS)),,-j$(JOBS))

# libtam, linked statically (it ships only libtam.a).
LIBTAM_MIN = 0.57.0
export PKG_CONFIG_PATH := $(LIBTAM_PREFIX)/lib/pkgconfig:$(ATOM_PREFIX)/lib/pkgconfig$(if $(PKG_CONFIG_PATH),:$(PKG_CONFIG_PATH))
ifeq ($(filter clean _clean uninstall _uninstall,$(MAKECMDGOALS)),)
LIBTAM_OK := $(shell $(PKG_CONFIG) --atleast-version=$(LIBTAM_MIN) libtam 2>/dev/null && echo yes)
ifeq ($(LIBTAM_OK),)
$(error tam-ring needs libtam $(LIBTAM_MIN) or later; install it, or add its pkg-config directory to PKG_CONFIG_PATH)
endif
LIBTAM_CFLAGS := $(shell $(PKG_CONFIG) --cflags libtam)
LIBTAM_LIBS := $(shell $(PKG_CONFIG) --libs libtam)
LIBTAM_KEYMAP_LIBS := $(shell $(PKG_CONFIG) --libs libtam-keymap)
LIBTAM_DBUS_CFLAGS := $(shell $(PKG_CONFIG) --cflags libtam-dbus)
LIBTAM_DBUS_LIBS := $(shell $(PKG_CONFIG) --libs libtam-dbus)
# Relink when an installed static library changes.
LIBTAM_ARCHIVES := $(shell $(PKG_CONFIG) --variable=archives libtam)
POLKIT_ARCHIVES := $(sort $(LIBTAM_ARCHIVES) $(foreach p,libtam-keymap libtam-dbus,$(shell $(PKG_CONFIG) --variable=archives $(p))))
ATOM_CFLAGS := $(if $(wildcard $(ATOM_PREFIX)/include/atom/atom.h),-I$(ATOM_PREFIX)/include,$(shell $(PKG_CONFIG) --cflags tam-atom))
ATOM_LIBS := $(if $(wildcard $(ATOM_PREFIX)/lib/libatom.a),$(ATOM_PREFIX)/lib/libatom.a,$(shell $(PKG_CONFIG) --libs tam-atom))
POLKIT_ARCHIVES += $(filter %.a,$(ATOM_LIBS))
endif

CFLAGS ?= -O2 -g
override CFLAGS += -std=c17 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wvla \
	-D_DEFAULT_SOURCE -D_POSIX_C_SOURCE=200809L -DTAM_RING_VERSION='"$(VERSION)"' \
	-Isrc $(LIBTAM_CFLAGS) -ffile-prefix-map=$(CURDIR)=. -MMD -MP

POLKIT_CFLAGS = $(ATOM_CFLAGS) $(LIBTAM_DBUS_CFLAGS)
POLKIT_LIBS = $(ATOM_LIBS) $(LIBTAM_KEYMAP_LIBS) $(LIBTAM_DBUS_LIBS) $(LIBTAM_LIBS) -lm

CORE_SRCS = src/access.c src/authorize.c src/config.c src/crypt.c src/http.c src/json.c \
	src/listen.c src/password.c src/pkce.c src/printenv.c src/record.c src/secret.c \
	src/store.c
CORE_OBJS = $(patsubst src/%.c,$(B)/%.o,$(CORE_SRCS))
MAIN_OBJ = $(B)/main.o

POLKIT_SRCS = src/polkit_helper.c src/polkit_dbus.c src/polkit_ui.c \
	src/polkit_main.c
POLKIT_OBJS = $(patsubst src/%.c,$(B)/%.o,$(POLKIT_SRCS))

TEST_NAMES = test_access test_config test_json test_record test_store test_http test_gpg \
	test_pkce test_listen test_authorize test_polkit_helper
TEST_BINS = $(addprefix $(B)/tests/,$(TEST_NAMES))
# Runs on a private bus, with this directory in place of logind's.
SESSION_TEST = $(B)/tests/test_polkit_session
# Run by tests/password.sh, on a pseudo-terminal.
TTY_TEST = $(B)/tests/test_password_tty
SESSION_USERS_DIR = $(abspath $(B))/tests/logind-users

.PHONY: all _all check _check test _test sanitize _sanitize install _install uninstall _uninstall clean _clean

all:
	+@$(RUN_SESSION) "tam-ring: all" $(MAKE) --no-print-directory _all

_all:
	@$(RUN_STAGE) "Build tam-ring and tam-ring-polkit" $(MAKE) $(PAR) --no-print-directory $(B)/tam-ring $(B)/tam-ring-polkit

# These two print the version.
$(B)/main.o $(B)/polkit_main.o: VERSION

$(B)/polkit_%.o: src/polkit_%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(POLKIT_CFLAGS) -c -o $@ $<

$(B)/%.o: src/%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(B)/tam-ring: $(MAIN_OBJ) $(CORE_OBJS) $(LIBTAM_ARCHIVES)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(MAIN_OBJ) $(CORE_OBJS) $(LIBTAM_LIBS)

$(B)/tam-ring-polkit: $(POLKIT_OBJS) $(B)/secret.o $(POLKIT_ARCHIVES)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(POLKIT_OBJS) $(B)/secret.o $(POLKIT_LIBS)

$(B)/tests/test_polkit_helper: tests/test_polkit_helper.c $(B)/polkit_helper.o $(B)/secret.o $(LIBTAM_ARCHIVES)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(B)/polkit_helper.o $(B)/secret.o $(LIBTAM_LIBS)

$(SESSION_TEST): tests/test_polkit_session.c src/polkit_dbus.c src/polkit_dbus.h Makefile $(POLKIT_ARCHIVES)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LIBTAM_DBUS_CFLAGS) -DRING_LOGIND_USERS_DIR='"$(SESSION_USERS_DIR)"' $(LDFLAGS) \
		-o $@ tests/test_polkit_session.c src/polkit_dbus.c $(LIBTAM_DBUS_LIBS) $(LIBTAM_LIBS)

$(B)/tests/%: tests/%.c $(CORE_OBJS) $(LIBTAM_ARCHIVES)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(CORE_OBJS) $(LIBTAM_LIBS)

# Run every test against the build in $(B).
check:
	+@$(RUN_SESSION) "tam-ring: check" $(MAKE) --no-print-directory _check

_check:
	@$(RUN_STAGE) "Build tam-ring, polkit agent, and tests" $(MAKE) $(PAR) --no-print-directory $(B)/tam-ring $(B)/tam-ring-polkit $(TEST_BINS) $(SESSION_TEST) $(TTY_TEST)
	@$(RUN_EACH) "Unit tests" $(TEST_BINS)
	@$(RUN_STAGE) "Polkit session test" sh tests/polkit_session.sh "$(SESSION_TEST)" "$(SESSION_USERS_DIR)"
	@$(RUN_STAGE) "CLI tests" env TAM_RING_SANITIZE="$(TAM_RING_SANITIZE)" sh tests/cli.sh "$(B)/tam-ring" "$(VERSION)"
	@$(RUN_STAGE) "App password tests" sh tests/password.sh "$(B)/tam-ring" "$(TTY_TEST)"
	@$(RUN_STAGE) "Polkit CLI tests" env TAM_RING_SANITIZE="$(TAM_RING_SANITIZE)" TAM_PANE="$(TAM_PANE)" sh tests/polkit_cli.sh "$(B)/tam-ring-polkit" "$(VERSION)"
ifneq ($(TAM_RING_SANITIZE),1)
	@$(RUN_STAGE) "readelf regression" sh tests/readelf_regression.sh "$(B)/tam-ring" "$(B)/tam-ring-polkit" "$(VERSION)"
endif
	@$(RUN_STAGE) "Install check" sh -c 'rm -rf "$$1/install-check" && $(MAKE) --no-print-directory -s TIMING=0 install B="$$1" PREFIX="$$2" DESTDIR="$$3/install-check" >/dev/null && sh tests/install.sh "$$1/install-check" "$$2/bin"' _ "$(B)" "$(CHECK_PREFIX)" "$(CURDIR)/$(B)"

test:
	+@$(RUN_SESSION) "tam-ring: test" $(MAKE) --no-print-directory _test

_test: _check

# The prefix the product build uses; tests/install.sh checks the unit
# installed there starts the agent from that prefix's bin.
CHECK_PREFIX = /usr/lib/tamlinux/current

SAN = $(B)/sanitize
sanitize:
	+@$(RUN_SESSION) "tam-ring: sanitize" $(MAKE) --no-print-directory _sanitize

_sanitize:
	+@$(MAKE) --no-print-directory B=$(SAN) \
		CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" \
		LDFLAGS="-fsanitize=address,undefined" \
		TAM_RING_SANITIZE=1 _check

install:
	+@$(RUN_SESSION) "tam-ring: install" $(MAKE) --no-print-directory _install

_install:
	@$(RUN_STAGE) "Build tam-ring and tam-ring-polkit" $(MAKE) $(PAR) --no-print-directory $(B)/tam-ring $(B)/tam-ring-polkit
	@$(RUN_STAGE) "Install tam-ring" sh -c 'install -Dm755 "$$1" "$$2/tam-ring" && install -Dm755 "$$3" "$$2/tam-ring-polkit" && install -d "$$4" && sed "s|@BINDIR@|$$5|g" systemd/tam-ring-polkit.service.in > "$$4/tam-ring-polkit.service" && chmod 644 "$$4/tam-ring-polkit.service"' _ \
		"$(B)/tam-ring" "$(DESTDIR)$(BINDIR)" "$(B)/tam-ring-polkit" "$(DESTDIR)$(SYSTEMD_USER_DIR)" "$(BINDIR)"

uninstall:
	+@$(RUN_SESSION) "tam-ring: uninstall" $(MAKE) --no-print-directory _uninstall

_uninstall:
	@$(RUN_STAGE) "Uninstall tam-ring" rm -f \
		"$(DESTDIR)$(BINDIR)/tam-ring" \
		"$(DESTDIR)$(BINDIR)/tam-ring-polkit" \
		"$(DESTDIR)$(SYSTEMD_USER_DIR)/tam-ring-polkit.service"

clean:
	+@$(RUN_SESSION) "tam-ring: clean" $(MAKE) --no-print-directory _clean

_clean:
	@$(RUN_STAGE) "Remove build output" rm -rf build

-include $(MAIN_OBJ:.o=.d) $(CORE_OBJS:.o=.d) $(POLKIT_OBJS:.o=.d)
