/*
 * checksum.c
 * The <checksum> task.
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

/* The programs which can compute each digest: coreutils first, then the ones
 * found on macOS and the BSDs */
typedef struct {
    const char *algorithm;
    const char *command[3];    /* program and options */
    const char *fallback[4];
} digest_t;

static const digest_t digests[] = {
    { "MD5",     { "md5sum" },    { "md5", "-q" } },
    { "SHA",     { "sha1sum" },   { "shasum", "-a", "1" } },
    { "SHA-1",   { "sha1sum" },   { "shasum", "-a", "1" } },
    { "SHA-256", { "sha256sum" }, { "shasum", "-a", "256" } },
    { "SHA-384", { "sha384sum" }, { "shasum", "-a", "384" } },
    { "SHA-512", { "sha512sum" }, { "shasum", "-a", "512" } }
};

/* Run the digest program on a file, returning the hex digest or NULL */
static char *compute_digest(const digest_t *digest, const char *file)
{
    char *argv[6];
    int argc = 0;
    const char *const *command = digest->command;

    char *program = find_executable(command[0]);
    if (!program) {
        command = digest->fallback;
        program = find_executable(command[0]);
    }
    if (!program) {
        return NULL;
    }

    argv[argc++] = program;
    for (int i = 1; i < 3 && command[i]; i++) {
        argv[argc++] = (char *)command[i];
    }
    argv[argc++] = (char *)file;
    argv[argc] = NULL;

    char *result = NULL;
    spawn_result_t output = {0};
    if (spawn_sync(NULL, argv, NULL, &output) && output.exit_status == 0 &&
        output.stdout_data) {
        const char *start = output.stdout_data;
        /* md5sum marks an escaped file name with a leading backslash */
        if (*start == '\\') {
            start++;
        }
        size_t length = strspn(start, "0123456789abcdefABCDEF");
        if (length) {
            result = strndup(start, length);
        }
    }
    spawn_result_free(&output);
    free(program);
    return result;
}

static char *attribute(task_t *task, project_t *project, const char *name)
{
    const char *value = hashtable_lookup(task->attribute_dict, name);
    return value ? resolve_variables(strdup(value), project) : NULL;
}

/* Like attribute(), for one naming a file or directory */
static char *location(task_t *task, project_t *project, const char *name)
{
    char *value = attribute(task, project, name);
    return value ? expand_location(project, value) : NULL;
}

/* Properties are immutable: the first value stands */
static void set_property(project_t *project, const char *name, const char *value)
{
    if (!hashtable_lookup(project->property_dict, name)) {
        hashtable_insert(project->property_dict, name, strdup(value));
    }
}

/* What is wanted of each file */
typedef struct {
    const digest_t *digest;
    const char *property;      /* to set, or the value expected */
    const char *verify;        /* property receiving true or false */
    const char *extension;
    const char *todir;
    bool verified;
} checksum_t;

/* Checksum one file. relative is its place beneath todir. */
static bool process_file(task_t *task, project_t *project, checksum_t *sum,
                         const char *file, const char *relative)
{
    char message[1024];
    char *value = file_is_regular(file) ? compute_digest(sum->digest, file) : NULL;
    if (!value) {
        snprintf(message, sizeof(message), "unable to checksum %s", file);
        task_log(task, LOG_ERROR, message);
        return false;
    }

    /* The file which holds, or is to hold, this checksum */
    char *target = sum->todir
        ? str_concat(sum->todir, DIR_SEPARATOR_S, relative, sum->extension, NULL)
        : str_concat(file, sum->extension, NULL);
    bool result = true;

    if (sum->verify) {
        char *expected = NULL;
        if (sum->property) {
            expected = strdup(sum->property);
        } else {
            size_t length;
            expected = file_get_contents(target, &length);
        }
        if (!expected || strcasecmp(str_strip(expected), value) != 0) {
            sum->verified = false;
        }
        free(expected);
    } else if (sum->property) {
        set_property(project, sum->property, value);
    } else {
        char *copy = strdup(target);
        char *parent = dirname(copy);
        char *argv[] = { "mkdir", "-p", parent, NULL };
        if (!file_is_directory(parent)) {
            spawn_result_t output = {0};
            spawn_sync(NULL, argv, NULL, &output);
            spawn_result_free(&output);
        }
        free(copy);

        FILE *out = fopen(target, "w");
        if (!out || fputs(value, out) == EOF) {
            result = false;
        }
        if (out && fclose(out) != 0) {
            result = false;
        }
        if (!result) {
            snprintf(message, sizeof(message), "unable to write %s", target);
            task_log(task, LOG_ERROR, message);
        }
    }

    free(target);
    free(value);
    return result;
}

bool checksum_invoke(task_t *task, project_t *project)
{
    static const char *unsupported[] = { "format", "pattern", "totalproperty" };
    char message[256];

    for (size_t i = 0; i < sizeof(unsupported) / sizeof(*unsupported); i++) {
        if (hashtable_lookup(task->attribute_dict, unsupported[i])) {
            snprintf(message, sizeof(message), "attribute '%s' is not supported",
                     unsupported[i]);
            task_log(task, LOG_ERROR, message);
            return false;
        }
    }

    checksum_t sum = { .verified = true };

    char *algorithm = attribute(task, project, "algorithm");
    for (size_t i = 0; i < sizeof(digests) / sizeof(*digests); i++) {
        if (strcasecmp(algorithm ? algorithm : "MD5", digests[i].algorithm) == 0) {
            sum.digest = &digests[i];
        }
    }

    char *file = location(task, project, "file");
    char *property = attribute(task, project, "property");
    char *verify = attribute(task, project, "verifyproperty");
    char *extension = attribute(task, project, "fileext");
    char *todir = location(task, project, "todir");
    if (!extension) {
        extension = str_concat(".", algorithm ? algorithm : "MD5", NULL);
    }
    sum.property = property;
    sum.verify = verify;
    sum.extension = extension;
    sum.todir = todir;

    bool result = false;
    if (!sum.digest) {
        task_log(task, LOG_ERROR, "unsupported algorithm");
    } else if (!file && !task->fileset_list) {
        task_log(task, LOG_ERROR, "must specify 'file' or provide a fileset");
    } else if (property && !verify && task->fileset_list) {
        task_log(task, LOG_ERROR, "'property' applies to a single file only");
    } else {
        result = true;
    }

    if (result && file) {
        char *copy = strdup(file);
        result = process_file(task, project, &sum, file, basename(copy));
        free(copy);
    }

    for (slist_t *f = task->fileset_list; result && f; f = slist_next(f)) {
        fileset_t *fileset = f->data;
        slist_t *files = slist_new(NULL);  /* Dummy head */
        if (!resolve_fileset(fileset, files, project)) {
            result = false;
        }

        char *root = fileset->dir
            ? expand_location(project, resolve_variables(strdup(fileset->dir), project))
            : NULL;
        size_t root_length = root ? strlen(root) : 0;

        for (slist_t *l = slist_next(files); result && l; l = slist_next(l)) {
            const char *path = l->data;
            const char *relative = path;
            if (root && strncmp(path, root, root_length) == 0) {
                relative = path + root_length;
                while (*relative == DIR_SEPARATOR) {
                    relative++;
                }
            }
            result = process_file(task, project, &sum, path, relative);
        }

        free(root);
        slist_free_full(files, free);
    }

    if (result && verify) {
        set_property(project, verify, sum.verified ? "true" : "false");
    }

    free(algorithm);
    free(file);
    free(property);
    free(verify);
    free(extension);
    free(todir);
    return result;
}
