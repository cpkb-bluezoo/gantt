/*
 * fixcrlf.c
 * The <fixcrlf> task.
 *
 * Copyright (C) 2026 Chris Burdess <dog@gnu.org>
 *
 * This file is part of gantt.
 *
 * gantt is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * gantt is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with gantt.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "gantt.h"
#include <libgen.h>

typedef struct {
    const char *eol;       /* line ending to write, or NULL to leave them */
    const char *destdir;   /* NULL to change files in place */
    bool fixlast;          /* end the last line */
    bool remove_eof;       /* drop a trailing control-Z */
} fixcrlf_t;

static char *location(task_t *task, project_t *project, const char *name)
{
    const char *value = hashtable_lookup(task->attribute_dict, name);
    return value
        ? expand_location(project, resolve_variables(strdup(value), project))
        : NULL;
}

/* Copy the text into out with its line endings changed; returns the length */
static size_t convert(const fixcrlf_t *fix, const char *in, size_t length,
                      char *out)
{
    size_t n = 0;

    if (fix->remove_eof && length && in[length - 1] == '\032') {
        length--;
    }

    for (size_t i = 0; i < length; i++) {
        if (fix->eol && (in[i] == '\r' || in[i] == '\n')) {
            if (in[i] == '\r' && i + 1 < length && in[i + 1] == '\n') {
                i++;
            }
            for (const char *e = fix->eol; *e; e++) {
                out[n++] = *e;
            }
        } else {
            out[n++] = in[i];
        }
    }

    /* As in Ant, an empty file is given a line ending too */
    bool ended = length && (in[length - 1] == '\r' || in[length - 1] == '\n');
    if (fix->eol && fix->fixlast && !ended) {
        for (const char *e = fix->eol; *e; e++) {
            out[n++] = *e;
        }
    }

    return n;
}

static bool make_parent(const char *path)
{
    char *copy = strdup(path);
    char *parent = dirname(copy);
    bool result = file_is_directory(parent);
    if (!result) {
        char *argv[] = { "mkdir", "-p", parent, NULL };
        spawn_result_t output = {0};
        result = spawn_sync(NULL, argv, NULL, &output) && output.exit_status == 0;
        spawn_result_free(&output);
    }
    free(copy);
    return result;
}

/* Fix one file; relative is its place beneath destdir */
static bool fix_file(task_t *task, const fixcrlf_t *fix, const char *file,
                     const char *relative)
{
    char message[1024];
    size_t length = 0;
    char *contents = file_is_regular(file) ? file_get_contents(file, &length) : NULL;
    if (!contents) {
        snprintf(message, sizeof(message), "unable to read %s", file);
        task_log(task, LOG_ERROR, message);
        return false;
    }

    /* At worst every byte becomes two, plus a final ending */
    char *out = malloc(length * 2 + 2);
    bool result = out != NULL;
    if (result) {
        size_t n = convert(fix, contents, length, out);
        char *target = fix->destdir
            ? str_concat(fix->destdir, DIR_SEPARATOR_S, relative, NULL)
            : strdup(file);

        /* A file changed in place is left alone if there is nothing to do */
        if (fix->destdir || n != length || memcmp(contents, out, n) != 0) {
            FILE *fp = make_parent(target) ? fopen(target, "wb") : NULL;
            result = fp && fwrite(out, 1, n, fp) == n;
            if (fp && fclose(fp) != 0) {
                result = false;
            }
            if (!result) {
                snprintf(message, sizeof(message), "unable to write %s", target);
                task_log(task, LOG_ERROR, message);
            }
        }
        free(target);
    }

    free(out);
    free(contents);
    return result;
}

static bool unsupported(task_t *task, const char *name, const char *value)
{
    char message[256];
    snprintf(message, sizeof(message), "%s=\"%s\" is not supported", name, value);
    task_log(task, LOG_ERROR, message);
    return false;
}

bool fixcrlf_invoke(task_t *task, project_t *project)
{
    fixcrlf_t fix = { .eol = "\n", .fixlast = true, .remove_eof = true };

    const char *eol = hashtable_lookup(task->attribute_dict, "eol");
    if (eol) {
        if (strcmp(eol, "lf") == 0 || strcmp(eol, "unix") == 0) {
            fix.eol = "\n";
        } else if (strcmp(eol, "crlf") == 0 || strcmp(eol, "dos") == 0) {
            fix.eol = "\r\n";
        } else if (strcmp(eol, "cr") == 0 || strcmp(eol, "mac") == 0) {
            fix.eol = "\r";
        } else if (strcmp(eol, "asis") == 0) {
            fix.eol = NULL;
        } else {
            return unsupported(task, "eol", eol);
        }
    }

    const char *tab = hashtable_lookup(task->attribute_dict, "tab");
    if (tab && strcmp(tab, "asis") != 0) {
        return unsupported(task, "tab", tab);
    }
    const char *eof = hashtable_lookup(task->attribute_dict, "eof");
    if (eof) {
        if (strcmp(eof, "asis") == 0) {
            fix.remove_eof = false;
        } else if (strcmp(eof, "remove") != 0) {
            return unsupported(task, "eof", eof);
        }
    }
    const char *encoding = hashtable_lookup(task->attribute_dict, "encoding");
    if (encoding && (strncasecmp(encoding, "UTF-16", 6) == 0 ||
                     strncasecmp(encoding, "UTF-32", 6) == 0)) {
        return unsupported(task, "encoding", encoding);
    }
    const char *preserve = hashtable_lookup(task->attribute_dict, "preservelastmodified");
    if (preserve && parse_boolean(preserve, false)) {
        return unsupported(task, "preservelastmodified", preserve);
    }
    fix.fixlast = parse_boolean(hashtable_lookup(task->attribute_dict, "fixlast"), true);

    char *file = location(task, project, "file");
    char *srcdir = location(task, project, "srcdir");
    char *destdir = location(task, project, "destdir");
    fix.destdir = destdir;

    bool result = true;
    if (destdir && !file_is_directory(destdir)) {
        task_log(task, LOG_ERROR, "destdir does not exist");
        result = false;
    } else if (!file && !srcdir) {
        task_log(task, LOG_ERROR, "must specify 'srcdir' or 'file'");
        result = false;
    }

    if (result && file) {
        char *copy = strdup(file);
        result = fix_file(task, &fix, file, basename(copy));
        free(copy);
    } else if (result) {
        /* Nested patterns have already made a fileset of srcdir; without
         * them, make one from the attributes */
        fileset_t *own = NULL;
        if (!task->fileset_list) {
            const char *attrs[] = { "dir", srcdir, NULL };
            own = fileset_create(task->name, attrs);
            fileset_add_patterns(own,
                hashtable_lookup(task->attribute_dict, "includes"), SELECTOR_INCLUDE);
            fileset_add_patterns(own,
                hashtable_lookup(task->attribute_dict, "excludes"), SELECTOR_EXCLUDE);
        }
        fileset_t *fileset = own ? own : task->fileset_list->data;

        slist_t *files = slist_new(NULL);  /* Dummy head */
        result = resolve_fileset(fileset, files, project);
        size_t root_length = strlen(srcdir);
        for (slist_t *l = slist_next(files); result && l; l = slist_next(l)) {
            const char *path = l->data;
            const char *relative = path;
            if (strncmp(path, srcdir, root_length) == 0) {
                relative = path + root_length;
                while (*relative == DIR_SEPARATOR) {
                    relative++;
                }
            }
            result = fix_file(task, &fix, path, relative);
        }
        slist_free_full(files, free);
        if (own) {
            fileset_free(own);
        }
    }

    free(file);
    free(srcdir);
    free(destdir);
    return result;
}
