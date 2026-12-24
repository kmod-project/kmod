// SPDX-License-Identifier: LGPL-2.1-or-later

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "json.h"
#include "strbuf.h"

struct json {
	struct strbuf buf;
	unsigned int depth;
	bool need_comma;
	int err;
};

struct json *json_init(void)
{
	struct json *j = calloc(1, sizeof(*j));

	if (j != NULL)
		strbuf_init(&j->buf);

	return j;
}

void json_free(struct json *j)
{
	if (j == NULL)
		return;

	strbuf_release(&j->buf);
	free(j);
}

static void push_mem(struct json *j, const char *s, size_t len)
{
	if (j->err == 0 && strbuf_pushmem(&j->buf, s, len) != len)
		j->err = -ENOMEM;
}

static void push_char(struct json *j, char c)
{
	push_mem(j, &c, 1);
}

/*
 * Return the length of the UTF-8 sequence at the start of @s or 0 if it is not valid, as
 * per RFC 3629 - overlong forms, surrogates and anything above U+10FFFF are invalid.
 */
static size_t utf8_sequence_len(const unsigned char *s, size_t len)
{
	unsigned char min = 0x80, max = 0xbf;
	size_t n;

	if (s[0] < 0x80)
		return 1;

	if (s[0] >= 0xc2 && s[0] <= 0xdf)
		n = 2;
	else if (s[0] >= 0xe0 && s[0] <= 0xef)
		n = 3;
	else if (s[0] >= 0xf0 && s[0] <= 0xf4)
		n = 4;
	else
		return 0;

	if (len < n)
		return 0;

	/* The first continuation byte can have a narrower range */
	if (s[0] == 0xe0)
		min = 0xa0;
	else if (s[0] == 0xed)
		max = 0x9f;
	else if (s[0] == 0xf0)
		min = 0x90;
	else if (s[0] == 0xf4)
		max = 0x8f;

	if (s[1] < min || s[1] > max)
		return 0;

	for (size_t i = 2; i < n; i++) {
		if (s[i] < 0x80 || s[i] > 0xbf)
			return 0;
	}

	return n;
}

static void push_string(struct json *j, const char *s, size_t len)
{
	push_char(j, '"');

	while (len > 0) {
		const unsigned char c = (unsigned char)*s;
		size_t n = utf8_sequence_len((const unsigned char *)s, len);

		if (n == 0) {
			push_mem(j, "\\ufffd", strlen("\\ufffd"));
			n = 1;
		} else if (c < 0x20) {
			char esc[sizeof("\\u0000")];

			snprintf(esc, sizeof(esc), "\\u%04x", c);
			push_mem(j, esc, strlen(esc));
		} else {
			if (c == '"' || c == '\\')
				push_char(j, '\\');
			push_mem(j, s, n);
		}

		s += n;
		len -= n;
	}

	push_char(j, '"');
}

/* Everything that goes before a value: the separator and the key, as applicable */
static void push_prefix(struct json *j, const char *key)
{
	if (j->need_comma)
		push_char(j, ',');

	if (key != NULL) {
		push_string(j, key, strlen(key));
		push_char(j, ':');
	}
}

static void container_begin(struct json *j, const char *key, char c)
{
	push_prefix(j, key);
	push_char(j, c);
	j->depth++;
	j->need_comma = false;
}

static void container_end(struct json *j, char c)
{
	if (j->depth == 0) {
		if (j->err == 0)
			j->err = -EINVAL;
		return;
	}

	push_char(j, c);
	j->depth--;
	j->need_comma = true;
}

void json_object_begin(struct json *j, const char *key)
{
	container_begin(j, key, '{');
}

void json_object_end(struct json *j)
{
	container_end(j, '}');
}

void json_array_begin(struct json *j, const char *key)
{
	container_begin(j, key, '[');
}

void json_array_end(struct json *j)
{
	container_end(j, ']');
}

void json_add_string_len(struct json *j, const char *key, const char *value, size_t len)
{
	push_prefix(j, key);
	push_string(j, value, len);
	j->need_comma = true;
}

int json_finish(struct json *j, const char **out)
{
	if (j->err == 0 && j->depth != 0)
		j->err = -EINVAL;

	if (j->err != 0)
		return j->err;

	*out = strbuf_str(&j->buf);
	return 0;
}
