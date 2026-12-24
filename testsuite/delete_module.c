// SPDX-License-Identifier: LGPL-2.1-or-later
/*
 * Copyright (C) 2012-2013 ProFUSION embedded systems
 */

#include <assert.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <shared/util.h>
#include <shared/strbuf.h>

#include "testsuite.h"

struct mod {
	struct mod *next;
	int ret;
	int errcode;
	char name[];
};

static struct mod *modules;
static bool need_init = true;

static void parse_retcodes(struct mod **_modules, const char *s)
{
	const char *p;

	if (s == NULL)
		return;

	for (p = s;;) {
		struct mod *mod;
		const char *modname;
		char *end;
		size_t modnamelen;
		int ret, errcode;
		long l;

		modname = p;
		if (modname == NULL || modname[0] == '\0')
			break;

		modnamelen = strcspn(p, ":");
		if (modname[modnamelen] != ':')
			break;

		p = modname + modnamelen + 1;
		if (p == NULL)
			break;

		errno = 0;
		l = strtol(p, &end, 0);
		if (end == p || *end != ':' || errno == ERANGE || l < INT_MIN ||
		    l > INT_MAX)
			break;

		ret = (int)l;
		p = end + 1;

		errno = 0;
		l = strtol(p, &end, 0);
		if (errno == ERANGE || l < INT_MIN || l > INT_MAX)
			break;
		if (*end == ':')
			p = end + 1;
		else if (*end != '\0')
			break;

		errcode = (int)l;

		mod = malloc(sizeof(*mod) + modnamelen + 1);
		if (mod == NULL)
			break;

		memcpy(mod->name, modname, modnamelen);
		mod->name[modnamelen] = '\0';
		mod->ret = ret;
		mod->errcode = errcode;
		mod->next = *_modules;
		*_modules = mod;
	}
}

static struct mod *find_module(struct mod *_modules, const char *modname)
{
	struct mod *mod;

	for (mod = _modules; mod != NULL; mod = mod->next) {
		if (streq(mod->name, modname))
			return mod;
	}

	return NULL;
}

static void init_retcodes(void)
{
	const char *s;

	if (!need_init)
		return;

	need_init = false;
	s = getenv(S_TC_DELETE_MODULE_RETCODES);
	if (s == NULL) {
		TS_ERR("TRAP delete_module(): missing export %s?\n",
		       S_TC_DELETE_MODULE_RETCODES);
	}

	parse_retcodes(&modules, s);
}

static int remove_directory(const char *path)
{
	struct stat st;
	DIR *dir;
	struct dirent *entry;
	char full_path[PATH_MAX];

	if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) {
		TS_ERR("Directory %s not found, skip remove.\n", path);
		return -1;
	}

	dir = opendir(path);
	if (!dir) {
		TS_ERR("Failed to open directory %s: %m (errno: %d)\n", path, errno);
		return -1;
	}

	while ((entry = readdir(dir)) != NULL) {
		if (streq(entry->d_name, ".") || streq(entry->d_name, ".."))
			continue;

		snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);

		if (entry->d_type == DT_DIR) {
			if (remove_directory(full_path) != 0) {
				TS_ERR("Failed to remove directory %s: %m\n", full_path);
				goto fail;
			}
		} else {
			if (remove(full_path) != 0) {
				TS_ERR("Failed to remove file %s: %m\n", full_path);
				goto fail;
			}
		}
	}

	closedir(dir);

	if (rmdir(path) != 0) {
		TS_ERR("Failed to remove directory %s: %m\n", path);
		return -1;
	}

	return 0;

fail:
	closedir(dir);

	return -1;
}

/*
 * Check if the module can be removed, returning the same errors as the kernel.
 * Builtin modules have no refcnt, so they are reported as not loaded.
 */
static int check_module_unused(const char *modname)
{
	char path[PATH_MAX];
	struct dirent *entry;
	long refcnt;
	DIR *dir;
	int fd, err;

	snprintf(path, sizeof(path), "/sys/module/%s/refcnt", modname);
	fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return -errno;

	err = read_str_long(fd, &refcnt, 10);
	close(fd);
	if (err < 0)
		return err;
	if (refcnt != 0)
		return -EWOULDBLOCK;

	snprintf(path, sizeof(path), "/sys/module/%s/holders", modname);
	dir = opendir(path);
	if (dir == NULL)
		return -errno;

	while ((entry = readdir(dir)) != NULL) {
		if (streq(entry->d_name, ".") || streq(entry->d_name, ".."))
			continue;

		err = -EWOULDBLOCK;
		break;
	}
	closedir(dir);

	return err;
}

/*
 * Default behavior is to try to mimic delete_module behavior inside the kernel.
 * If this is not the intended behavior, set TESTSUITE_DELETE_MODULE_RETCODES
 * env var.
 */
TS_EXPORT long delete_module(const char *name, unsigned int flags);

/* TODO: add simple validation of the flags passed and remove the _maybe_unused_ workaround */
long delete_module(const char *modname, _maybe_unused_ unsigned int flags)
{
	DECLARE_STRBUF_WITH_STACK(buf, PATH_MAX);
	struct mod *mod;
	int ret = 0;

	init_retcodes();
	mod = find_module(modules, modname);
	if (mod == NULL) {
		ret = check_module_unused(modname);
		if (ret < 0) {
			errno = -ret;
			return -1;
		}
	}

	if (!strbuf_pushchars(&buf, "/sys/module/") || !strbuf_pushchars(&buf, modname)) {
		errno = ENOMEM;
		return -1;
	}

	ret = remove_directory(strbuf_str(&buf));
	if (ret != 0)
		return ret;

	if (mod == NULL)
		return 0;

	errno = mod->errcode;

	return mod->ret;
}

/* the test is going away anyway, but lets keep valgrind happy */
void free_resources(void) __attribute__((destructor));
void free_resources(void)
{
	while (modules) {
		struct mod *mod = modules->next;
		free(modules);
		modules = mod;
	}
}
