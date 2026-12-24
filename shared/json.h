/* SPDX-License-Identifier: LGPL-2.1-or-later */
#pragma once

#include <stddef.h>
#include <string.h>

#include "macro.h"

/*
 * Simple, append-only JSON writer
 *
 * The document is built in memory, without any extra whitespace. Separators, quoting and
 * escaping are handled internally. Bytes which are not valid UTF-8 are replaced with
 * U+FFFD, since they cannot be represented in JSON.
 *
 * Errors are deferred: once one happens all further calls are no-op and the error is
 * reported by json_finish(). Thus callers need to check only json_init() and
 * json_finish().
 *
 * Caller must ensure that there is a single top-level value and that each begin is paired
 * with the end of the same type. The @key must be non-NULL for the members of an object,
 * and NULL for array elements and the top-level value. Keys are not checked for
 * duplicates. Neither keys nor values are referenced after the call returns.
 *
 * Example:
 *
 *	json_array_begin(j, NULL);
 *	json_object_begin(j, NULL);
 *	json_add_string(j, "name", "foo");
 *	json_object_end(j);
 *	json_array_end(j);
 *
 * Results in [{"name":"foo"}]
 */
struct json;

struct json *json_init(void);
void json_free(struct json *j);

void json_object_begin(struct json *j, const char *key);
void json_object_end(struct json *j);

void json_array_begin(struct json *j, const char *key);
void json_array_end(struct json *j);

/*
 * Add the first @len bytes of @value, which does not need to be NUL terminated.
 */
void json_add_string_len(struct json *j, const char *key, const char *value, size_t len);
static inline void json_add_string(struct json *j, const char *key, const char *value)
{
	json_add_string_len(j, key, value, strlen(value));
}

/*
 * Return 0 and set @out to the document, or negative errno if any of the previous calls
 * failed or there are objects/arrays left open. The string is owned by @j and is valid
 * until json_free().
 */
_must_check_ int json_finish(struct json *j, const char **out);
