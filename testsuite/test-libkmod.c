// SPDX-License-Identifier: LGPL-2.1-or-later
/*
 * Copyright 2024 Red Hat
 * Copyright (C) 2011-2013 ProFUSION embedded systems
 * Copyright (C) 2015 Intel Corporation. All rights reserved.
 * Copyright © 2025 Intel Corporation
 */

#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/stat.h>

#include <shared/macro.h>
#include <shared/util.h>

#include <libkmod/libkmod.h>

/* good luck building a kmod_list outside of the library... makes the blacklist
 * function rather pointless */
/* FIXME: convert the test so we don't need the internal header */
#include <libkmod/libkmod-internal.h>

#include "testsuite.h"

static const char *null_config;

#define MAX_NAMES 3

static int list_contains_modnames(const char *const *modnames,
				  const struct kmod_list *mod_list)
{
	const struct kmod_list *itr;
	bool found[MAX_NAMES] = {};
	int mod_index;

	kmod_list_foreach(itr, mod_list) {
		struct kmod_module *mod = kmod_module_get_module(itr);
		const char *modname = kmod_module_get_name(mod);

		for (mod_index = 0; mod_index < MAX_NAMES; mod_index++) {
			if (!modnames[mod_index])
				break;
			if (streq(modname, modnames[mod_index]))
				found[mod_index] = true;
		}
		kmod_module_unref(mod);
	}

	for (mod_index = 0; mod_index < MAX_NAMES; mod_index++) {
		if (!modnames[mod_index])
			break;
		if (!found[mod_index])
			return -1;
	}
	return 0;
}

static int test_load_resources(void)
{
	struct kmod_ctx *ctx;
	int err;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	kmod_set_log_priority(ctx, 7);

	err = kmod_load_resources(ctx);
	TS_ASSERT(err == 0);

	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST_WITH_FUNC(
	test_load_resource1, test_load_resources,
	.description =
		"test if kmod_load_resources works (recent modprobe on kernel without modules.builtin.modinfo)",
	.config = {
		[TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/init-load-resources/",
		[TC_UNAME_R] = "5.6.0",
	});

DEFINE_TEST_WITH_FUNC(
	test_load_resource2, test_load_resources,
	.description =
		"test if kmod_load_resources works with empty modules.builtin.aliases.bin (recent depmod on kernel without modules.builtin.modinfo)",
	.config = {
		[TC_ROOTFS] = TESTSUITE_ROOTFS
		"test-libkmod/init-load-resources-empty-builtin-aliases-bin/",
		[TC_UNAME_R] = "5.6.0",
	});

static int test_initlib(void)
{
	struct kmod_ctx *ctx;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(test_initlib, .description = "test if libkmod's init function work");

static int test_insert(void)
{
	struct kmod_ctx *ctx;
	struct kmod_module *mod;
	int err;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	err = kmod_module_new_from_path(ctx, "/mod-simple.ko", &mod);
	TS_ASSERT(err == 0);

	err = kmod_module_insert_module(mod, 0, NULL);
	TS_ASSERT(err == 0);

	kmod_module_unref(mod);
	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(test_insert,
	.description = "test if libkmod's insert_module returns ok",
	.config = {
		[TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/init/",
		[TC_INIT_MODULE_RETCODES] = "bla:1:20",
	},
	.modules_loaded = "mod_simple");

static int test_remove(void)
{
	struct kmod_ctx *ctx;
	struct kmod_module *mod_simple, *mod_bla;
	int err;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	err = kmod_module_new_from_name(ctx, "mod-simple", &mod_simple);
	TS_ASSERT(err == 0);

	err = kmod_module_new_from_name(ctx, "bla", &mod_bla);
	TS_ASSERT(err == 0);

	err = kmod_module_remove_module(mod_simple, 0);
	TS_ASSERT(err == 0);

	err = kmod_module_remove_module(mod_bla, 0);
	TS_ASSERT(err == -ENOENT);

	kmod_module_unref(mod_bla);
	kmod_module_unref(mod_simple);
	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(
	test_remove, .description = "test if libkmod's remove_module returns ok",
	.config = {
		[TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/remove/",
		[TC_DELETE_MODULE_RETCODES] = "mod-simple:0:0:bla:-1:" STRINGIFY(ENOENT),
	});

static int test_remove2(void)
{
	struct kmod_ctx *ctx;
	struct kmod_module *mod;
	int err;
	struct stat st;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	err = kmod_module_new_from_path(ctx, "/mod-simple.ko", &mod);
	TS_ASSERT(err == 0);

	err = kmod_module_insert_module(mod, 0, NULL);
	TS_ASSERT(err == 0);

	err = kmod_module_remove_module(mod, 0);
	TS_ASSERT(err == 0);

	TS_ASSERT(stat("/sys/module/mod_simple", &st) != 0 || !S_ISDIR(st.st_mode));

	kmod_module_unref(mod);
	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(test_remove2,
	    .description = "test if libkmod's delete_module removes module directory",
	    .config = {
		    [TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/remove2/",
		    [TC_INIT_MODULE_RETCODES] = "",
		    [TC_DELETE_MODULE_RETCODES] = "mod_simple:0:0" STRINGIFY(ENOENT),
	    });

static int from_name(void)
{
	static const char *const modnames[] = {
		// clang-format off
		"ext4",
		"balbalbalbbalbalbalbalbalbalbal",
		"snd-hda-intel",
		"snd-timer",
		"iTCO_wdt",
		// clang-format on
	};
	struct kmod_ctx *ctx;
	struct kmod_module *mod;
	int err;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	for (size_t i = 0; i < ARRAY_SIZE(modnames); i++) {
		err = kmod_module_new_from_name(ctx, modnames[i], &mod);
		TS_ASSERT(err == 0);

		printf("modname: %s\n", kmod_module_get_name(mod));
		kmod_module_unref(mod);
	}

	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(from_name,
	.description = "check if module names are parsed correctly",
	.config = {
		[TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/new-from-name/",
	},
	.output = {
		.out = TESTSUITE_ROOTFS "test-libkmod/new-from-name/correct.txt",
	});

static int from_alias(void)
{
	static const char *const modnames[] = {
		"ext4.*",
	};
	struct kmod_ctx *ctx;
	int err;

	ctx = kmod_new(NULL, NULL);
	TS_ASSERT(ctx != NULL);

	for (size_t i = 0; i < ARRAY_SIZE(modnames); i++) {
		struct kmod_list *l, *list = NULL;

		err = kmod_module_new_from_lookup(ctx, modnames[i], &list);
		TS_ASSERT(err == 0);

		kmod_list_foreach(l, list) {
			struct kmod_module *m;
			m = kmod_module_get_module(l);

			printf("modname: %s\n", kmod_module_get_name(m));
			kmod_module_unref(m);
		}
		kmod_module_unref_list(list);
	}

	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(from_alias,
	.description = "check if aliases are parsed correctly",
	.config = {
		[TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/new-from-alias/",
	},
	.output = {
		.out = TESTSUITE_ROOTFS "test-libkmod/new-from-alias/correct.txt",
	});

static int test_initstate_from_lookup(void)
{
	struct kmod_ctx *ctx;
	struct kmod_list *list = NULL;
	struct kmod_module *mod;
	int err, r;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	err = kmod_module_new_from_lookup(ctx, "fake-builtin", &list);
	TS_ASSERT(err == 0);
	TS_ASSERT(list != NULL);

	mod = kmod_module_get_module(list);

	r = kmod_module_get_initstate(mod);
	TS_ASSERT(r == KMOD_MODULE_BUILTIN);

	kmod_module_unref(mod);
	kmod_module_unref_list(list);
	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(
	test_initstate_from_lookup,
	.description =
		"test if libkmod return correct initstate for builtin module from lookup",
	.config = {
		[TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/initstate/",
		[TC_UNAME_R] = "4.4.4",
	});

static int test_new_from_lookup_long_alias(void)
{
	struct kmod_ctx *ctx;
	struct kmod_list *list = NULL;
	char alias[PATH_MAX + 1];
	int err;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	/* longest alias that fits: accepted, nothing found */
	memset(alias, 'a', PATH_MAX - 1);
	alias[PATH_MAX - 1] = '\0';
	err = kmod_module_new_from_lookup(ctx, alias, &list);
	TS_ASSERT(err == 0);
	TS_ASSERT(list == NULL);

	/* one character more: refused instead of silently truncated */
	alias[PATH_MAX - 1] = 'a';
	alias[PATH_MAX] = '\0';
	err = kmod_module_new_from_lookup(ctx, alias, &list);
	TS_ASSERT(err == -EINVAL);
	TS_ASSERT(list == NULL);

	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(test_new_from_lookup_long_alias,
	    .description = "test if libkmod refuses aliases that do not fit PATH_MAX",
	    .config = {
		    [TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/initstate/",
		    [TC_UNAME_R] = "4.4.4",
	    });

static int test_initstate_from_name(void)
{
	struct kmod_ctx *ctx;
	struct kmod_module *mod;
	int err, r;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	err = kmod_module_new_from_name(ctx, "fake-builtin", &mod);
	TS_ASSERT(err == 0);
	TS_ASSERT(mod != NULL);

	r = kmod_module_get_initstate(mod);
	TS_ASSERT(r == KMOD_MODULE_BUILTIN);

	kmod_module_unref(mod);
	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(test_initstate_from_name,
	    .description =
		    "test if libkmod return correct initstate for builtin module from name",
	    .config = {
		    [TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/initstate/",
		    [TC_UNAME_R] = "4.4.4",
	    });

static int blacklist_1(void)
{
	struct kmod_ctx *ctx;
	struct kmod_list *list = NULL, *filtered;
	struct kmod_module *mod;
	int err;

	static const char *const names[] = { "pcspkr", "pcspkr2", "floppy", "ext4" };
	static const char *const deps[MAX_NAMES] = { "pcspkr2", "ext4" };

	ctx = kmod_new(NULL, NULL);
	TS_ASSERT(ctx != NULL);

	for (size_t i = 0; i < ARRAY_SIZE(names); i++) {
		err = kmod_module_new_from_name(ctx, names[i], &mod);
		TS_ASSERT(err == 0);
		list = kmod_list_append(list, mod);
	}

	err = kmod_module_apply_filter(ctx, KMOD_FILTER_BLACKLIST, list, &filtered);
	TS_ASSERT(err == 0);
	TS_ASSERT(filtered != NULL);

	err = list_contains_modnames(deps, filtered);
	TS_ASSERT(err == 0);

	kmod_module_unref_list(filtered);
	kmod_module_unref_list(list);
	kmod_unref(ctx);

	return 0;
}

DEFINE_TEST(blacklist_1, .description = "check if modules are correctly blacklisted",
	    .config = {
		    [TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/blacklist/",
	    });

static int loaded_1(void)
{
	struct kmod_ctx *ctx;
	struct kmod_list *list, *itr;
	int err;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	err = kmod_module_new_from_loaded(ctx, &list);
	TS_ASSERT(err == 0);

	printf("Module                  Size  Used by\n");

	kmod_list_foreach(itr, list) {
		struct kmod_module *mod = kmod_module_get_module(itr);
		const char *name = kmod_module_get_name(mod);
		int use_count = kmod_module_get_refcnt(mod);
		long size = kmod_module_get_size(mod);
		struct kmod_list *holders, *hitr;
		int first = 1;

		printf("%-19s %8ld  %d ", name, size, use_count);
		holders = kmod_module_get_holders(mod);
		kmod_list_foreach(hitr, holders) {
			struct kmod_module *hm = kmod_module_get_module(hitr);

			if (!first)
				putchar(',');
			else
				first = 0;

			fputs(kmod_module_get_name(hm), stdout);
			kmod_module_unref(hm);
		}
		putchar('\n');
		kmod_module_unref_list(holders);
		kmod_module_unref(mod);
	}
	kmod_module_unref_list(list);

	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(loaded_1,
	.description = "check if list of module is created",
	.config = {
		[TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/loaded/",
	},
	.output = {
		.out = TESTSUITE_ROOTFS "test-libkmod/loaded/correct.txt",
	});

#define TEST_UNAME "4.0.20-kmod"

static int test_dependencies(void)
{
	static const char *const deps[MAX_NAMES] = { "mod_foo_a", "mod_foo_b",
						     "mod_foo_c" };
	struct kmod_ctx *ctx;
	struct kmod_module *mod;
	struct kmod_list *list;
	int err;

	ctx = kmod_new(NULL, NULL);
	TS_ASSERT(ctx != NULL);

	err = kmod_module_new_from_name(ctx, "mod-foo", &mod);
	TS_ASSERT(err == 0 && mod != NULL);

	list = kmod_module_get_dependencies(mod);

	err = list_contains_modnames(deps, list);
	TS_ASSERT(err == 0);

	kmod_module_unref_list(list);
	kmod_module_unref(mod);
	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(test_dependencies,
	    .description = "test if kmod_module_get_dependencies works",
	    .config = {
		    [TC_UNAME_R] = TEST_UNAME,
		    [TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/dependencies/",
	    });

static int multi_softdep(void)
{
	static const struct {
		const char *modname;
		const char *pre[MAX_NAMES];
		const char *post[MAX_NAMES];
	} test_modules[] = {
		{
			.modname = "mod-softdep-a",
			.pre = { "mod_foo_a", "mod_foo_b" },
			.post = { "mod_foo_c" },
		},
		{
			.modname = "mod-softdep-b",
			.pre = { "mod_foo_a" },
			.post = { "mod_foo_b", "mod_foo_c" },
		},
		/* two separators after the module name, see dumb-softdep3.conf */
		{
			.modname = "mod-foo-a",
			.pre = { "mod_foo_b" },
		},
		{
			.modname = "mod-foo-b",
			.post = { "mod_foo_c" },
		},
	};
	struct kmod_ctx *ctx;
	struct kmod_module *mod;
	struct kmod_list *pre, *post;

	const char *modname;
	size_t mod_index;
	int err;

	ctx = kmod_new(NULL, NULL);
	TS_ASSERT(ctx != NULL);

	for (mod_index = 0; mod_index < ARRAY_SIZE(test_modules); mod_index++) {
		modname = test_modules[mod_index].modname;
		err = kmod_module_new_from_name(ctx, modname, &mod);
		TS_ASSERT(err == 0);

		pre = NULL;
		post = NULL;
		err = kmod_module_get_softdeps(mod, &pre, &post);
		TS_ASSERT(err == 0);

		err = list_contains_modnames(test_modules[mod_index].pre, pre);
		TS_ASSERT(err == 0);

		err = list_contains_modnames(test_modules[mod_index].post, post);
		TS_ASSERT(err == 0);

		kmod_module_unref_list(pre);
		kmod_module_unref_list(post);
		kmod_module_unref(mod);
	}
	kmod_unref(ctx);
	return 0;
}

DEFINE_TEST(multi_softdep, .description = "check if multiple softdep is supported",
	    .config = {
		    [TC_UNAME_R] = "4.4.4",
		    [TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/softdep/",
	    });

#define SOFTDEP_SHOW_N 6

static int softdep_config_show(void)
{
	static const struct {
		const char *key;
		const char *value;
	} expected[SOFTDEP_SHOW_N] = {
		{ "mod_show_a", "pre: mod-foo-a post: mod-foo-b" },
		{ "mod_show_b", "pre: mod-foo-a mod-foo-b post: mod-foo-c mod-foo-d" },
		{ "mod_show_c", "pre: mod-foo-a" },
		{ "mod_show_d", "post: mod-foo-b" },
		{ "mod_show_e", "pre: mod-foo-a" },
		{ "mod_show_e", "post: mod-foo-b" },
	};
	bool seen[SOFTDEP_SHOW_N] = {};
	struct kmod_config_iter *iter;
	struct kmod_ctx *ctx;
	size_t i;

	ctx = kmod_new(NULL, NULL);
	TS_ASSERT(ctx != NULL);

	iter = kmod_config_get_softdeps(ctx);
	TS_ASSERT(iter != NULL);

	while (kmod_config_iter_next(iter)) {
		const char *key = kmod_config_iter_get_key(iter);
		const char *value = kmod_config_iter_get_value(iter);

		if (strncmp(key, "mod_show_", strlen("mod_show_")) != 0)
			continue;

		for (i = 0; i < ARRAY_SIZE(expected); i++) {
			if (streq(key, expected[i].key) && streq(value, expected[i].value))
				seen[i] = true;
		}
	}

	kmod_config_iter_free_iter(iter);
	kmod_unref(ctx);

	for (i = 0; i < ARRAY_SIZE(expected); i++)
		TS_ASSERT(seen[i]);

	return 0;
}

DEFINE_TEST(softdep_config_show,
	    .description = "check the softdep lines as shown by the config iterator",
	    .config = {
		    [TC_UNAME_R] = "4.4.4",
		    [TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/softdep/",
	    });

static int test_weakdep(void)
{
	static const char *const mod_name[] = {
		"mod-loop-b",
		"mod-weakdep",
		"mod-simple",
	};
	struct kmod_ctx *ctx;
	int err;

	ctx = kmod_new(NULL, NULL);
	TS_ASSERT(ctx != NULL);

	for (size_t i = 0; i < ARRAY_SIZE(mod_name); i++) {
		struct kmod_list *list = NULL;
		struct kmod_module *mod;
		struct kmod_list *mod_list = NULL;
		struct kmod_list *itr;

		printf("%s:", mod_name[i]);
		err = kmod_module_new_from_lookup(ctx, mod_name[i], &list);
		TS_ASSERT(list != NULL && err == 0);

		mod = kmod_module_get_module(list);

		err = kmod_module_get_weakdeps(mod, &mod_list);
		TS_ASSERT(err == 0);

		kmod_list_foreach(itr, mod_list) {
			struct kmod_module *weakdep_mod = kmod_module_get_module(itr);
			const char *weakdep_name = kmod_module_get_name(weakdep_mod);

			printf(" %s", weakdep_name);
			kmod_module_unref(weakdep_mod);
		}
		printf("\n");

		kmod_module_unref_list(mod_list);
		kmod_module_unref(mod);
		kmod_module_unref_list(list);
	}

	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(test_weakdep,
	.description = "check if libkmod breaks weakdep",
	.config = {
		[TC_UNAME_R] = "4.4.4",
		[TC_ROOTFS] = TESTSUITE_ROOTFS "test-libkmod/weakdep",
		[TC_INIT_MODULE_RETCODES] = "",
	},
	.output = {
		.out = TESTSUITE_ROOTFS "test-libkmod/weakdep/correct.txt",
	});

static int test_module_info_raw_invalid(void)
{
	size_t size = 1;

	TS_ASSERT(kmod_module_info_get_raw_value(NULL, &size) == NULL);
	TS_ASSERT(kmod_module_info_get_raw_value(NULL, NULL) == NULL);

	return 0;
}
DEFINE_TEST(test_module_info_raw_invalid,
	    .description = "check raw module information rejects invalid arguments");

static int check_module_info_raw(const struct kmod_list *entry, const void *expected,
				 size_t expected_size)
{
	static const char digits[] = "0123456789ABCDEF";
	const uint8_t *raw;
	const char *value;
	size_t size = 1;

	TS_ASSERT(kmod_module_info_get_raw_value(entry, NULL) == NULL);
	raw = kmod_module_info_get_raw_value(entry, &size);
	TS_ASSERT(size == expected_size);

	if (expected_size == 0) {
		TS_ASSERT(raw == NULL);
		return 0;
	}

	TS_ASSERT(raw != NULL);
	TS_ASSERT(memcmp(raw, expected, size) == 0);
	TS_ASSERT(kmod_module_info_get_raw_value(entry, &size) == raw);

	/* The formatted getter must still expose uppercase, colon-separated hex. */
	value = kmod_module_info_get_value(entry);
	TS_ASSERT(value != NULL);
	for (size_t i = 0; i < size; i++) {
		TS_ASSERT(*value++ == digits[raw[i] >> 4]);
		TS_ASSERT(*value++ == digits[raw[i] & 0x0f]);
		if (i == size - 1)
			break;
		TS_ASSERT(*value++ == ':');
		if ((i + 1) % 20 == 0) {
			TS_ASSERT(strncmp(value, "\n\t\t", 3) == 0);
			value += 3;
		}
	}
	TS_ASSERT(*value == '\0');

	return 0;
}

static int test_module_info_raw(void)
{
	static const char *const paths[] = {
		"/mod-simple.ko",
		"/mod-simple-sha1.ko",
		"/mod-simple-sha256.ko",
		"/mod-simple-pkcs7.ko",
	};
	const char *null_config = NULL;
	struct kmod_ctx *ctx;

	ctx = kmod_new(NULL, &null_config);
	TS_ASSERT(ctx != NULL);

	for (size_t i = 0; i < ARRAY_SIZE(paths); i++) {
		struct kmod_signature_info *sig_info = NULL;
		struct kmod_list *list = NULL, *entry;
		struct kmod_module *mod;
		struct kmod_file *file;
		struct kmod_elf *elf;
		const void *contents, *build_id;
		size_t build_id_size;
		off_t file_size;
		bool seen_build_id = false, seen_key = false, seen_signature = false;
		bool seen_license = false, have_build_id;
		int err, count = 0;

		/* Obtain the expected bytes independently of the module information list. */
		err = kmod_file_open(ctx, paths[i], &file);
		TS_ASSERT(err == 0);
		err = kmod_file_get_contents(file, &contents, &file_size);
		TS_ASSERT(err == 0);
		err = kmod_elf_new(contents, file_size, &elf);
		TS_ASSERT(err == 0);
		err = kmod_elf_get_build_id(elf, &build_id, &build_id_size);
		TS_ASSERT(err == 0 || err == -ENODATA);
		have_build_id = err == 0;
		TS_ASSERT(kmod_module_signature_info(file, &sig_info) == (i != 0));
		if (i == 1 || i == 2) {
			TS_ASSERT(sig_info->sig_len > 20);
			TS_ASSERT(memchr(sig_info->sig, '\0', sig_info->sig_len) != NULL);
		}

		err = kmod_module_new_from_path(ctx, paths[i], &mod);
		TS_ASSERT(err == 0);
		err = kmod_module_get_info(mod, &list);
		TS_ASSERT(err > 0);

		/* Information, including raw values, must survive releasing the module. */
		kmod_module_unref(mod);

		kmod_list_foreach(entry, list) {
			const char *key = kmod_module_info_get_key(entry);
			const void *expected = NULL;
			size_t expected_size = 0;

			TS_ASSERT(key != NULL);
			if (streq(key, "build-id")) {
				TS_ASSERT(have_build_id);
				seen_build_id = true;
				expected = build_id;
				expected_size = build_id_size;
			} else if (streq(key, "sig_key")) {
				TS_ASSERT(sig_info != NULL);
				seen_key = true;
				expected = sig_info->key_id;
				expected_size = sig_info->key_id_len;
			} else if (streq(key, "signature")) {
				TS_ASSERT(sig_info != NULL);
				seen_signature = true;
				expected = sig_info->sig;
				expected_size = sig_info->sig_len;
			} else if (streq(key, "license")) {
				seen_license = true;
				TS_ASSERT(streq(kmod_module_info_get_value(entry), "GPL"));
			}

			TS_ASSERT(check_module_info_raw(entry, expected, expected_size) ==
				  0);
			count++;
		}
		TS_ASSERT(count == err);
		TS_ASSERT(seen_build_id == have_build_id);
		TS_ASSERT(seen_license);
		TS_ASSERT(seen_key == (i != 0));
		TS_ASSERT(seen_signature == (i != 0));

		kmod_module_info_free_list(list);
		free(sig_info);
		kmod_elf_unref(elf);
		kmod_file_unref(file);
	}

	kmod_unref(ctx);

	return 0;
}
DEFINE_TEST(test_module_info_raw,
	    .description = "check raw and formatted module information and list ownership",
	    .config = {
		    [TC_ROOTFS] = TESTSUITE_ROOTFS "test-modinfo/",
	    });

TESTSUITE_MAIN();
