# When KDIR is not manually set, use the MODULE_DIRECTORY for the pre-existent
# kmod, not the one being built, to figure out how to get to the kernel
# sources/headers of the currently running kernel for building our own dummy
# kernel modules. The final location of the modules may change later by
# scripts/setup-rootfs.sh that assembles a per-test-rootfs.
#
# KDIR=any can also be used to use any installed headers, not necessarily the
# currently running one. This makes it easier to handle distros that
# install modules in a different dir even for minor updates.

MODULE_DIRECTORY := $(shell pkg-config --variable module_directory kmod)
ifeq ($(MODULE_DIRECTORY),)
  MODULE_DIRECTORY := /lib/modules
endif

ifndef KDIR
  KDIR := $(MODULE_DIRECTORY)/$$(uname -r)/build
else ifeq ($(KDIR),any)
  # Only consider versions that have a (non-dangling) build dir/symlink
  KDIR := $(shell find -L $(MODULE_DIRECTORY) -maxdepth 2 -mindepth 2 -name build -type d | sort -V | tail -n1)
endif

KERNEL_MAKE_ARGS := M=$$PWD
ifeq ($(origin LLVM), undefined)
  KERNEL_MAKE_ARGS += $(shell grep -qs "^CONFIG_CC_IS_CLANG=y" "$(KDIR)/include/config/auto.conf" && printf 'LLVM=1')
endif

# External modules built with potentially different tooling from what was
# used for the kernel - since BTF sections are not used, disable it.
KERNEL_MAKE_ARGS += CONFIG_DEBUG_INFO_BTF_MODULES=

HOSTCC ?= $(filter-out -m32,$(CC))

ARCH_SPECIFIC_MODULES := mod-simple-x86_64.ko mod-simple-i386.ko mod-simple-sparc64.ko

default: modules

mod-simple-%.ko: mod-simple-%.c Makefile.arch
	$(eval arch=$(patsubst mod-simple-%.ko,%,$@))
	$(MAKE) KDIR=$(KDIR_$(arch)) ARCH=$(arch) CROSS_COMPILE=$(CROSS_COMPILE_$(arch)) -f Makefile.arch

# Workaround for objtool having a too small sigaltstack
# TODO: fix to the kernel side is on its way. After it propagates to most distro kernels, this can be removed.
# See https://git.kernel.org/pub/scm/linux/kernel/git/tip/tip.git/commit/?id=244c6190fc44547c5bd8e5a9d927aa354bbf8737
sigaltstack.so: sigaltstack.c
	$(HOSTCC) -shared -fPIC -O2 -o $@ $< -ldl

modules: sigaltstack.so
	LD_PRELOAD=$(abspath sigaltstack.so)$${LD_PRELOAD:+:$$LD_PRELOAD} $(MAKE) -C $(KDIR) $(KERNEL_MAKE_ARGS) modules

arch-modules: $(ARCH_SPECIFIC_MODULES)

clean:
	$(MAKE) -C $(KDIR) $(KERNEL_MAKE_ARGS) clean
	rm -f sigaltstack.so
