/*
 * Copyright (C) 2019-2026 Angelina Michalek (Codetoil)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 3 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
*/

#include "litlaunch/location.h"

#include <assert.h>

#include <stdlib.h>
#include <string.h>

const ResourceLocationNamespace litLaunchNamespace = "litlaunch";

const ResourceLocation *newResourceLocation(const ResourceLocationNamespace _namespace,
                                            const ResourceLocationPath _path)
{
    size_t _namespaceLength;
    size_t _pathLength;
    size_t _totalLength;
    char* _total;
    ResourceLocation* ptr;

    assert(!!_namespace); /* Resource Location namespace is NULL */
    assert(!!_path); /* Resource Location path is NULL */
    _namespaceLength = strlen(_namespace);
    _pathLength = strlen(_path);

    _total = malloc((_namespaceLength + 1 + _pathLength + 1) * sizeof(char));
    /* Code modified from: https://stackoverflow.com/a/34053991 */
    if (!_total) {
        return NULL;
    }
    memcpy(_total, _namespace, _namespaceLength * sizeof(char));
    memcpy(_total + _namespaceLength * sizeof(char), ":", sizeof(char));
    memcpy(_total + (_namespaceLength + 1) * sizeof(char), _path, _pathLength * sizeof(char));
    _total[_namespaceLength + 1 + _pathLength] = '\0';
    _totalLength = strlen(_total);

    ptr = malloc(sizeof(*ptr) + (_namespaceLength + _pathLength + _totalLength) * sizeof(char));
    if (!ptr) {
        free(_total);
        return NULL;
    }
    /* The members are const-qualified, but ptr points to freshly allocated storage. */
    *(ResourceLocationNamespace*) &ptr->_namespace = _namespace;
    *(ResourceLocationPath*) &ptr->_path = _path;
    *(ResourceLocationTotal*) &ptr->_total = _total;
    return ptr;
}

char* resourceLocationToString(const ResourceLocation *ptr)
{
    char* result;

    assert(!!ptr); /* Resource Location is NULL */
    assert(!!ptr->_namespace && !!ptr->_path && !!ptr->_total); /* Resource Location is Broken */
    result = malloc((strlen(ptr->_total) + 1) * sizeof(char));
    if (!result) {
        return NULL;
    }
    memcpy(result, ptr->_total, strlen(ptr->_total) + 1);
    return result;
}

void freeResourceLocation(ResourceLocation *ptr)
{
    assert(!!ptr); /* Resource Location is NULL */
    free((char*) ptr->_total);
    free(ptr);
}