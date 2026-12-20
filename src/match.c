/*
 * match.c
 * Copyright (C) 2005, 2026 Chris Burdess <dog@gnu.org>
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

/* Match path segments against pattern segments, where "**" stands for any
 * number of segments, including none */
static bool match_segments(dlist_t *pattern, dlist_t *string, bool case_sensitive)
{
    while (pattern && strcmp(pattern->data, "**") != 0) {
        if (!string || !match(pattern->data, string->data, case_sensitive)) {
            return false;
        }
        pattern = dlist_next(pattern);
        string = dlist_next(string);
    }
    
    if (!pattern) {
        return !string;
    }
    
    while (pattern && strcmp(pattern->data, "**") == 0) {
        pattern = dlist_next(pattern);
    }
    if (!pattern) {
        return true;
    }
    
    for (; string; string = dlist_next(string)) {
        if (match_segments(pattern, string, case_sensitive)) {
            return true;
        }
    }
    return false;
}

/**
 * Match the specified input path string against the pattern.
 */
bool match_path(const char *pattern, const char *string, bool case_sensitive)
{
    assert(pattern);
    
    if (!string) {
        return (strcmp(pattern, "**") == 0 || strcmp(pattern, "*") == 0);
    }
    
    /* A pattern ending with "/" means everything in that directory */
    size_t length = strlen(pattern);
    char *expanded = length && pattern[length - 1] == '/'
        ? str_concat(pattern, "**", NULL) : NULL;
    
    dlist_t *pattern_list = path_as_list(expanded ? expanded : pattern);
    dlist_t *string_list = path_as_list(string);
    bool result = match_segments(pattern_list, string_list, case_sensitive);
    
    dlist_free_full(pattern_list, free);
    dlist_free_full(string_list, free);
    free(expanded);
    return result;
}

/**
 * Matches a string against the given pattern, optionally ignoring case.
 */
bool match(const char *pattern, const char *string, bool case_sensitive)
{
    char *pat_tmp;
    char *str_tmp;
    bool ret;
    int flags;
    
    if (case_sensitive) {
        pat_tmp = (char *)pattern;
        str_tmp = (char *)string;
        flags = 0;
    } else {
        pat_tmp = str_down(pattern);
        str_tmp = str_down(string);
        flags = 0;
    }
    
    /* Use fnmatch for glob pattern matching */
    ret = (fnmatch(pat_tmp, str_tmp, flags) == 0);
    
    if (!case_sensitive) {
        free(pat_tmp);
        free(str_tmp);
    }
    
    return ret;
}

/**
 * Converts a filesystem path specification to a list containing the
 * components of the path.
 */
dlist_t *path_as_list(const char *path)
{
    dlist_t *list = NULL;
    dlist_t *list_ptr = NULL;
    char **tokens;
    
    assert(path);
    
    tokens = str_split(path, DIR_SEPARATOR_S, -1);
    
    for (int i = 0; tokens && tokens[i]; i++) {
        if (!list) {
            list = dlist_new(strdup(tokens[i]));
            list_ptr = list;
        } else {
            list_ptr = dlist_append(list_ptr, strdup(tokens[i]));
        }
    }
    
    str_freev(tokens);
    return list;
}
