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

#include "c_semver.h"

#include "litlaunch/location.h"
#include "litlaunch/dependencies_internal.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const size_t MAX_LENGTH_NUMBER = (CHAR_BIT * sizeof(int) - 1) / 3 + 2;

static ResourceLocation* SEMVER2_0_0_LOCATION;
static VersionComparator* SEMVER2_0_0_COMPARATOR;

/* New entries are added to the top of the list */
static Module *moduleRegistryTop = NULL;
static Module *moduleRegistryBottom = NULL;

static int isNumericIdentifier(const char* s, size_t n) {
    size_t k;
    if (n == 0) return 0;
    for (k = 0; k < n; k++) if (s[k] < '0' || s[k] > '9') return 0;
    return 1;
}

static VersionComparatorResult compareSemVer2_0_0Prereleases(const char* a, const char* b,
    const size_t aLen, const size_t bLen) {
    size_t ai = 0, bi = 0;
    while (ai < aLen && bi < bLen) {
        size_t ae = ai, be = bi, an, bn;
        int aNum, bNum, c;
        while (ae < aLen && a[ae] != '.') ae++;
        while (be < bLen && b[be] != '.') be++;
        an = ae - ai; bn = be - bi;
        aNum = isNumericIdentifier(a + ai, an);
        bNum = isNumericIdentifier(b + bi, bn);
        if (aNum && bNum) {
            /* No leading zeros in SemVer, so a longer numeral is a larger number. */
            if (an != bn) return an < bn ? VERSION_REQUIRED_OLDER : VERSION_REQUIRED_NEWER;
            c = memcmp(a + ai, b + bi, an);
        } else if (aNum != bNum) {
            return aNum ? VERSION_REQUIRED_OLDER : VERSION_REQUIRED_NEWER; /* numeric < alphanumeric */
        } else {
            c = memcmp(a + ai, b + bi, an < bn ? an : bn);
            if (c == 0 && an != bn) c = an < bn ? -1 : 1;
        }
        if (c != 0) return c < 0 ? VERSION_REQUIRED_OLDER : VERSION_REQUIRED_NEWER;
        ai = ae + 1; bi = be + 1; /* skip the '.' */
    }
    /* All shared identifiers equal: fewer identifiers has lower precedence. */
    if (ai < aLen) return VERSION_REQUIRED_NEWER;
    if (bi < bLen) return VERSION_REQUIRED_OLDER;
    return VERSION_MATCH;
}

VersionComparatorResult semVer2_0_0Apply(const Version* input, const Version* comparison) {
    struct semver_context contextInput;
    struct semver_context contextComparison;
    VersionComparatorResult result;
    semver_init(&contextInput, input->versionValue);
    semver_init(&contextComparison, comparison->versionValue);
    if (semver_parse(&contextInput) != SEMVER_PARSE_OK || semver_parse(&contextComparison) != SEMVER_PARSE_OK) {
        result = VERSION_INVALID;
    } else {
        if (contextInput.major < contextComparison.major) {
            result = VERSION_REQUIRED_OLDER;
        } else if (contextInput.major > contextComparison.major) {
            result = VERSION_REQUIRED_NEWER;
        } else {
            if (contextInput.minor < contextComparison.minor) {
                result = VERSION_REQUIRED_OLDER;
            } else if (contextInput.minor > contextComparison.minor) {
                result = VERSION_REQUIRED_NEWER;
            } else {
                if (contextInput.patch < contextComparison.patch) {
                    result = VERSION_REQUIRED_OLDER;
                } else if (contextInput.patch > contextComparison.patch) {
                    result = VERSION_REQUIRED_NEWER;
                } else {
                    if (contextInput.is_prerelease) {
                        if (contextComparison.is_prerelease) {
                            result = compareSemVer2_0_0Prereleases(contextInput.prerelease,
                                contextComparison.prerelease,
                                contextInput.prerelease_size,
                                contextComparison.prerelease_size);
                        } else {
                            result = VERSION_REQUIRED_OLDER;
                        }
                    } else {
                        if (contextComparison.is_prerelease) {
                            result = VERSION_REQUIRED_NEWER;
                        } else {
                            result = VERSION_MATCH;
                        }
                    }
                }
            }
        }
    }
    semver_free(&contextInput);
    semver_free(&contextComparison);
    return result;
}

const VersionComparator* getSemVer2_0_0Comparator(void) {
    return SEMVER2_0_0_COMPARATOR;
}

VersionComparatorResult applyVersionComparator(const VersionComparator* comparator,
    const Version* required, const Version* actual)
{
    assert(!!comparator && !!comparator->apply);
    return comparator->apply(required, actual);
}

void initVersionComparators(void) {
    SEMVER2_0_0_LOCATION = (ResourceLocation*) newResourceLocation(litLaunchNamespace, "semver2_0_0_location");
    SEMVER2_0_0_COMPARATOR = newVersionComparator(SEMVER2_0_0_LOCATION, &semVer2_0_0Apply);
}

void freeVersionComparators(void) {
    freeResourceLocation(SEMVER2_0_0_LOCATION);
    freeVersionComparator(SEMVER2_0_0_COMPARATOR);
}

static int pointerInPointerArray(const void* val, const void **arr, const size_t size) {
    size_t i;
    if (arr == NULL) return 0;
    for(i = 0; i < size / sizeof(*arr); i++) {
        if(arr[i] == val)
            return 1;
    }
    return 0;
}

Module *newModule(const ResourceLocation* id, const Version* version, const DependencyDict* dependencyDict)
{
    Module* ptr;

    assert(!!id); /* ID for Module is NULL */
    assert(!!id->_namespace && !!id->_path && !!id->_total); /* ID for Module is Broken */
    assert(!!version); /* Version for Module is NULL */
    assert(!!version->id && !!version->versionValue); /* Version for Module is Broken */
    assert(!!version->id->_namespace && !!version->id->_path && !!version->id->_total); /* ID for Version for Module is Broken */
    assert(!!dependencyDict); /* Dependency Dict for Module is NULL */
    assert(!!dependencyDict->id); /* Dependency Dict for Module is Broken */
    assert(!!dependencyDict->id->_namespace && !!dependencyDict->id->_path && !!dependencyDict->id->_total); /* ID for Dependency Dict for Module is Broken */
    ptr = malloc(sizeof(*ptr));
    if (!ptr) {
        return NULL;
    }
    ptr->id = id;
    ptr->version = version;
    ptr->dependencyDict = dependencyDict;
    ptr->next = NULL;
    ptr->prev = moduleRegistryTop;
    if (!moduleRegistryBottom)
    {
        moduleRegistryBottom = ptr;
    }
    if (moduleRegistryTop)
    {
        moduleRegistryTop->next = ptr;
    }
    moduleRegistryTop = ptr;
    return ptr;
}

char* internalModuleToString(const Module* ptr, const char* tabs,
    const void** ignored, const size_t ignoredLength)
{
    size_t LENGTH_TABS;
    size_t length;
    size_t newIgnoredLength;
    const void** newIgnored;
    char* subTab;
    char* idString;
    char* versionString;
    char* dependencyDictString;
    char* result;

    assert(!!ptr); /* Module is NULL */
    assert(!!ptr->id); /* Module ID is NULL */
    assert(!!ptr->id->_namespace && !!ptr->id->_path && !!ptr->id->_total); /* Module ID is Broken */
    assert(!!tabs); /* Tabs for Module is NULL */
    LENGTH_TABS = strlen(tabs);
    subTab = malloc((LENGTH_TABS + 1 + 1) * sizeof(char));
    if (!subTab) {
        return NULL;
    }
    sprintf(subTab, "%s\t", tabs);

    idString = resourceLocationToString(ptr->id);
    if (!idString) {
        free(subTab);
        return NULL;
    }
    if (pointerInPointerArray(ptr, ignored, ignoredLength)) {
        length = 1 +
            LENGTH_TABS + 19 + strlen(idString) + 1;

        result = malloc((length + 1) * sizeof(char));
        if (!result) {
            free(subTab);
            free(idString);
            return NULL;
        }
        sprintf(result,
            "\n"
            "%sResource Location: %s\n",
            tabs, idString);
        free(idString);
        free(subTab);
        return result;
    }
    newIgnoredLength = ignoredLength + 1;
    newIgnored = malloc(newIgnoredLength * sizeof(const void*));
    if (!newIgnored) {
        free(subTab);
        free(idString);
        return NULL;
    }
    if (ignoredLength > 0) {
        memcpy(newIgnored, ignored, ignoredLength * sizeof(const void*));
    }
    newIgnored[ignoredLength] = ptr;
    versionString = internalVersionToString(ptr->version, subTab);
    if (!versionString) {
        free(subTab);
        free(idString);
        free(newIgnored);
        return NULL;
    }
    dependencyDictString = internalDependencyDictToString(ptr->dependencyDict, subTab,
                                                          newIgnored, newIgnoredLength);
    if (!dependencyDictString) {
        free(subTab);
        free(idString);
        free(newIgnored);
        free(versionString);
        return NULL;
    }

    length = 1 +
             LENGTH_TABS + 19 + strlen(idString) + 1 +
             LENGTH_TABS + 9 + strlen(versionString) + 1 +
             LENGTH_TABS + 17 + strlen(dependencyDictString) + 1;

    result = malloc((length + 1) * sizeof(char));
    if (!result) {
        free(subTab);
        free(idString);
        free(newIgnored);
        free(versionString);
        free(dependencyDictString);
        return NULL;
    }
    sprintf(result,
             "\n"
             "%sResource Location: %s\n"
             "%sVersion: %s\n"
             "%sDependency Dict: %s\n",
             tabs, idString,
             tabs, versionString,
             tabs, dependencyDictString);
    free(subTab);
    free(idString);
    free(newIgnored);
    free(versionString);
    free(dependencyDictString);
    return result;
}

char* moduleToString(const Module* ptr) {
    return internalModuleToString(ptr, "", NULL, 0);
}

void freeModule(Module* ptr)
{
    Module* next;
    Module* prev;

    assert(!!ptr); /* Module is NULL */
    next = (Module*) ptr->next;
    prev = (Module*) ptr->prev;
    if (next)
    {
        next->prev=prev;
    }
    if (prev)
    {
        prev->next=next;
    }
    if (ptr == moduleRegistryBottom)
    {
        moduleRegistryBottom = next;
    }
    if (ptr == moduleRegistryTop)
    {
        moduleRegistryTop = prev;
    }
    free(ptr);
}

Version *newVersion(const ResourceLocation* id, const VersionValue versionValue)
{
    size_t versionValueLength;
    Version* ptr;

    assert(!!id); /* ID for Version is NULL */
    assert(!!id->_namespace && !!id->_path && !!id->_total); /* ID for Version is Broken */
    assert(!!versionValue); /* VersionValue for Version is NULL */
    versionValueLength = strlen(versionValue);
    ptr = malloc(sizeof(*ptr) + (versionValueLength + 1) * sizeof(char));
    if (!ptr) {
        return NULL;
    }
    ptr->id = id;
    /* versionValue is const-qualified, but ptr points to freshly allocated storage. */
    *(VersionValue*) &ptr->versionValue = versionValue;
    return ptr;
}

char* internalVersionToString(const Version* ptr, const char* tabs)
{
    size_t LENGTH_TABS;
    size_t length;
    char* idString;
    char* result;

    assert(!!ptr); /* Version is NULL */
    assert(!!ptr->id); /* Version ID is NULL */
    assert(!!ptr->id->_namespace && !!ptr->id->_path && !!ptr->id->_total); /* Version ID is Broken */
    assert(!!ptr->versionValue); /* VersionValue for Version is NULL */
    assert(!!tabs); /* Tabs for Version is NULL */
    LENGTH_TABS = strlen(tabs);

    idString = resourceLocationToString(ptr->id);
    if (!idString) {
        return NULL;
    }

    length = 1 +
        LENGTH_TABS + 19 + strlen(idString) + 1 +
            LENGTH_TABS + 14 + strlen(ptr->versionValue) + 1;
    result = malloc((length + 1) * sizeof(char));
    if (!result) {
        free(idString);
        return NULL;
    }
    sprintf(result,
        "\n"
        "%sResource Location: %s\n"
        "%sVersionValue: %s\n",
        tabs, idString,
        tabs, ptr->versionValue);
    free(idString);
    return result;
}

char* versionToString(const Version* ptr) {
    return internalVersionToString(ptr, "");
}

void freeVersion(Version* ptr)
{
    assert(!!ptr); /* Version is NULL */
    free(ptr);
}

VersionComparator *newVersionComparator(const ResourceLocation* id,
    VersionComparatorResult (*apply)(const Version*, const Version*))
{
    VersionComparator* ptr;

    assert(!!id); /* ID for Version Comparator is NULL */
    assert(!!id->_namespace && !!id->_path && !!id->_total); /* ID for Version Comparator is Broken */
    assert(!!apply); /* No comparison function for Version Comparator */
    ptr = malloc(sizeof(*ptr));
    if (!ptr) return NULL;
    ptr->id = id;
    ptr->apply = apply;
    return ptr;
}

char* internalVersionComparatorToString(const VersionComparator* ptr, const char* tabs)
{
    size_t LENGTH_TABS;
    size_t length;
    char* idString;
    char* result;

    assert(!!ptr); /* Version Comparator is NULL */
    assert(!!ptr->id); /* Version Comparator ID is NULL */
    assert(!!ptr->id->_namespace && !!ptr->id->_path && !!ptr->id->_total); /* Version Comparator ID is Broken */
    assert(!!ptr->apply); /* No comparison function for Version Comparator */
    assert(!!tabs); /* Tabs for Version Comparator is NULL */
    LENGTH_TABS = strlen(tabs);

    idString = resourceLocationToString(ptr->id);
    if (!idString) {
        return NULL;
    }

    length = 1 +
        LENGTH_TABS + 19 + strlen(idString) + 1;

    result = malloc((length + 1) * sizeof(char));
    if (!result) {
        free(idString);
        return NULL;
    }
    sprintf(result,
        "\n"
        "%sResource Location: %s\n",
        tabs, idString);
    free(idString);
    return result;
}

char* versionComparatorToString(const VersionComparator* ptr) {
    return internalVersionComparatorToString(ptr, "");
}

void freeVersionComparator(VersionComparator* ptr)
{
    assert(!!ptr); /* Version Comparator is NULL */
    free(ptr);
}

DependencyDict *newDependencyDict(const ResourceLocation* id)
{
    DependencyDict* ptr;

    assert(!!id); /* ID for Dependency Dict is NULL */
    assert(!!id->_namespace && !!id->_path && !!id->_total); /* ID for Dependency Dict is Broken */
    ptr = malloc(sizeof(*ptr));
    if (!ptr) {
        return NULL;
    }
    ptr->id = id;
    ptr->dependencyDictTop = NULL;
    ptr->dependencyDictBottom = NULL;
    return ptr;
}

DependencyDictElement *addToDependencyDict(DependencyDict* dependencyDict, const ResourceLocation* id,
    const Module* module, const Version* version, const VersionComparator* versionComparator, const unsigned char flags)
{
    DependencyDictElement* ptr;

    assert(!!dependencyDict); /* Dependency Dict is NULL */
    assert(!!dependencyDict->id); /* ID for Dependency Dict is NULL */
    assert(!!dependencyDict->id->_namespace && !!dependencyDict->id->_path && !!dependencyDict->id->_total); /* ID for Dependency Dict is Broken; */
    assert(!!id); /* ID for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!id->_namespace && !!id->_path && !!id->_total); /* ID for Dependency Dict Element of Dependency Dict is Broken */
    assert(!!module); /* Module for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!module->id); /* ID for Module for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!module->id->_namespace && !!module->id->_path && !!module->id->_total); /* ID for Module for Dependency Dict Element of Dependency Dict is Broken */
    assert(!!module->dependencyDict); /* Dependency Dict listed in Module for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!module->version); /* Version listed in Module for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!module->version->id); /* ID for Version listed in Module for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!module->version->id->_namespace && !!module->version->id->_path && !!module->version->id->_total); /* ID for Version listed in Module for Dependency Dict Element of Dependency Dict is Broken */
    assert(!!module->version->versionValue); /* VersionValue for Version listed in Module for Dependency Dict Element of Dependency Dict is Broken */
    assert(!!version); /* Version for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!version->id); /* ID for Version for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!version->id->_namespace && !!module->version->id->_path && !!module->version->id->_total); /* ID for Version for Dependency Dict Element of Dependency Dict is Broken */
    assert(!!version->versionValue); /* VersionValue for Version for Dependency Dict Element of Dependency Dict is Broken */
    assert(!!versionComparator); /* Version Comparator for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!versionComparator->id); /* ID for Version Comparator for Dependency Dict Element of Dependency Dict is NULL */
    assert(!!versionComparator->id->_namespace && !!versionComparator->id->_path && !!versionComparator->id->_total); /* ID for Version Comparator for Dependency Dict Element of Dependency Dict is Broken */
    assert(!!versionComparator->apply); /* No comparison function for Version Comparator for Dependency Dict Element of Dependency Dict */
    ptr = malloc(sizeof(*ptr));
    if (!ptr) {
        return NULL;
    }
    ptr->id = id;
    ptr->dependency = module;
    ptr->version = version;
    ptr->versionComparator = versionComparator;
    /* flags is const-qualified, but ptr points to freshly allocated storage. */
    *(unsigned char*) &ptr->flags = flags;
    ptr->nextElement = NULL;
    ptr->previousElement = dependencyDict->dependencyDictTop;
    if (!dependencyDict->dependencyDictBottom)
    {
        dependencyDict->dependencyDictBottom = ptr;
    }
    if (dependencyDict->dependencyDictTop)
    {
        dependencyDict->dependencyDictTop->nextElement = ptr;
    }
    dependencyDict->dependencyDictTop = ptr;
    return ptr;
}

void removeFromDependencyDictAndFree(DependencyDict* dependencyDict, DependencyDictElement* ptr)
{
    DependencyDictElement* next;
    DependencyDictElement* prev;

    assert(!!dependencyDict); /* Dependency Dict is NULL */
    assert(!!dependencyDict->id); /* ID of Dependency Dict is NULL */
    assert(!!dependencyDict->id->_namespace && !!dependencyDict->id->_path && !!dependencyDict->id->_total); /* ID of Dependency Dict is Broken */
    assert(!!ptr); /* Dependency Dict Element to Remove is NULL */
    next = ptr->nextElement;
    prev = ptr->previousElement;
    if (next)
    {
        next->previousElement=prev;
    }
    if (prev)
    {
        prev->nextElement=next;
    }
    if (ptr == dependencyDict->dependencyDictBottom)
    {
        dependencyDict->dependencyDictBottom = next;
    }
    if (ptr == dependencyDict->dependencyDictTop)
    {
        dependencyDict->dependencyDictTop = prev;
    }
    free(ptr);
}

char* internalDependencyDictToString(const DependencyDict* ptr, const char* tabs,
    const void** ignored, const size_t ignoredLength)
{
    size_t LENGTH_TABS;
    size_t length;
    size_t newIgnoredLength;
    const void** newIgnored;
    int dependencyDictBottomNull;
    int dependencyDictTopNull;
    char* subTab;
    char* idString;
    char* dependencyDictBottomString;
    char* dependencyDictTopString;
    char* result;

    assert(!!ptr); /* Dependency Dict is NULL */
    assert(!!ptr->id); /* Dependency Dict ID is NULL */
    assert(!!ptr->id->_total); /* Dependency Dict ID is Broken */
    assert(!!tabs); /* Tabs for Dependency Dict is NULL */
    LENGTH_TABS = strlen(tabs);
    subTab = malloc((LENGTH_TABS + 1 + 1) * sizeof(char));
    if (!subTab) return NULL;
    sprintf(subTab, "%s\t", tabs);

    idString = resourceLocationToString(ptr->id);
    if (!idString) {
        free(subTab);
        return NULL;
    }
    if (pointerInPointerArray(ptr, ignored, ignoredLength)) {
        length = 1 +
        LENGTH_TABS + 19 + strlen(idString) + 1;

        result = malloc((length + 1) * sizeof(char));
        if (!result) {
            free(subTab);
            free(idString);
            return NULL;
        }
        sprintf(result,
            "\n"
            "%sResource Location: %s\n",
            tabs, idString
            );
        free(idString);
        free(subTab);
        return result;
    }
    newIgnoredLength = ignoredLength + 1;
    newIgnored = malloc(newIgnoredLength * sizeof(const void*));
    if (!newIgnored) {
        free(subTab);
        free(idString);
        return NULL;
    }
    if (ignoredLength > 0) {
        memcpy(newIgnored, ignored, ignoredLength * sizeof(const void*));
    }
    newIgnored[ignoredLength] = ptr;

    dependencyDictBottomNull = ptr->dependencyDictBottom == NULL;
    dependencyDictBottomString =
         dependencyDictBottomNull ? "NULL" :
            internalDependencyDictElementToString(ptr->dependencyDictBottom, subTab, newIgnored, newIgnoredLength);
    if (!dependencyDictBottomString) {
        free(subTab);
        free(idString);
        free(newIgnored);
        return NULL;
    }
    dependencyDictTopNull = ptr->dependencyDictTop == NULL;
    dependencyDictTopString =
         dependencyDictTopNull ? "NULL" :
            internalDependencyDictElementToString(ptr->dependencyDictTop, subTab, newIgnored, newIgnoredLength);
    if (!dependencyDictTopString) {
        free(subTab);
        free(idString);
        free(newIgnored);
        if (!dependencyDictBottomNull)
            free(dependencyDictBottomString);
        return NULL;
    }

    length = 1 +
        LENGTH_TABS + 19 + strlen(idString) + 1 +
        LENGTH_TABS + 24 + strlen(dependencyDictBottomString) + 1 +
        LENGTH_TABS + 21 + strlen(dependencyDictTopString) + 1;

    result = malloc((length + 1) * sizeof(char));
    if (!result) {
        free(subTab);
        free(idString);
        free(newIgnored);
        if (!dependencyDictBottomNull)
            free(dependencyDictBottomString);
        if (!dependencyDictTopNull)
            free(dependencyDictTopString);
        return NULL;
    }
    sprintf(result,
        "\n"
        "%sResource Location: %s\n"
        "%sDependency Dict Bottom: %s\n"
        "%sDependency Dict Top: %s\n",
        tabs, idString,
        tabs, dependencyDictBottomString,
        tabs, dependencyDictTopString
        );
    free(subTab);
    free(idString);
    free(newIgnored);
    if (!dependencyDictBottomNull)
        free(dependencyDictBottomString);
    if (!dependencyDictTopNull)
        free(dependencyDictTopString);
    return result;
}

char* dependencyDictToString(const DependencyDict* ptr)
{
    return internalDependencyDictToString(ptr, "", NULL, 0);
}

char* internalDependencyDictElementToString(const DependencyDictElement* ptr, const char* tabs,
    const void** ignored, const size_t ignoredLength)
{
    size_t LENGTH_TABS;
    size_t length;
    size_t newIgnoredLength;
    const void** newIgnored;
    int nextElementNull;
    int previousElementNull;
    char* subTab;
    char* idString;
    char* versionString;
    char* dependencyString;
    char* versionComparatorString;
    char* nextElementString;
    char* previousElementString;
    char* result;

    assert(!!ptr); /* Dependency Dict Element is NULL */
    assert(!!ptr->id); /* Dependency Dict Element ID is NULL */
    assert(!!ptr->id->_namespace && !!ptr->id->_path && !!ptr->id->_total); /* Dependency Dict Element ID is Broken */
    assert(!!ptr->dependency); /* Module for Dependency Dict Element is NULL */
    assert(!!ptr->dependency->id); /* ID for Module for Dependency Dict Element is NULL */
    assert(!!ptr->dependency->id->_namespace && !!ptr->dependency->id->_path && !!ptr->dependency->id->_total); /* ID for Module for Dependency Dict Element is Broken */
    assert(!!ptr->dependency->dependencyDict); /* Dependency Dict listed in Module for Dependency Dict Element is NULL */
    assert(!!ptr->dependency->version); /* Version listed in Module for Dependency Dict Element is NULL */
    assert(!!ptr->dependency->version->id); /* ID for Version listed in Module for Dependency Dict Element is NULL */
    assert(!!ptr->dependency->version->id->_namespace && !!ptr->dependency->version->id->_path
        && !!ptr->dependency->version->id->_total); /* ID for Version listed in Module for Dependency Dict Element is Broken */
    assert(!!ptr->dependency->version->versionValue); /* VersionValue for Version listed in Module for Dependency Dict Element is Broken */
    assert(!!ptr->version); /* Version for Dependency Dict Element is NULL */
    assert(!!ptr->version->id); /* ID for Version for Dependency Dict Element is NULL */
    assert(!!ptr->version->id->_namespace && !!ptr->version->id->_path && !!ptr->version->id->_total); /* ID for Version for Dependency Dict Element is Broken */
    assert(!!ptr->version->versionValue); /* VersionValue for Version for Dependency Dict Element is Broken */
    assert(!!ptr->versionComparator); /* Version Comparator for Dependency Dict Element is NULL */
    assert(!!ptr->versionComparator->id); /* ID for Version Comparator for Dependency Dict Element is NULL */
    assert(!!ptr->versionComparator->id->_namespace && !!ptr->versionComparator->id->_path
        && !!ptr->versionComparator->id->_total); /* ID for Version Comparator for Dependency Dict Element is Broken */
    assert(!!ptr->versionComparator->id->_namespace && !!ptr->versionComparator->id->_path
        && !!ptr->versionComparator->id->_total); /* No comparison function for Version Comparator for Dependency Dict Element */
    assert(!!tabs); /* Tabs for Dependency Dict Element is NULL */
    LENGTH_TABS = strlen(tabs);
    subTab = malloc((LENGTH_TABS + 1 + 1) * sizeof(char));
    if (!subTab) {
        return NULL;
    }
    sprintf(subTab, "%s\t", tabs);

    idString = resourceLocationToString(ptr->id);
    if (!idString) {
        free(subTab);
        return NULL;
    }
    versionString = internalVersionToString(ptr->version, subTab);
    if (!versionString) {
        free(subTab);
        free(idString);
        return NULL;
    }
    if (pointerInPointerArray(ptr, ignored, ignoredLength)) {
        length = 1 +
        LENGTH_TABS + 19 + strlen(idString) + 1;

        result = malloc((length + 1) * sizeof(char));
        if (!result) {
            free(subTab);
            free(idString);
            free(versionString);
            return NULL;
        }
        sprintf(result,
            "\n"
            "%sResource Location: %s\n",
            tabs, idString
            );
        free(idString);
        free(subTab);
        free(versionString);
        return result;
    }

    newIgnoredLength = ignoredLength + 1;
    newIgnored = malloc(newIgnoredLength * sizeof(const void*));
    if (!newIgnored) {
        free(subTab);
        free(idString);
        free(versionString);
        return NULL;
    }
    if (ignoredLength > 0) {
        memcpy(newIgnored, ignored, ignoredLength * sizeof(const void*));
    }
    newIgnored[ignoredLength] = ptr;

    dependencyString = internalModuleToString(ptr->dependency, subTab, newIgnored, newIgnoredLength);
    if (!dependencyString) {
        free(subTab);
        free(idString);
        free(versionString);
        free(newIgnored);
        return NULL;
    }
    versionComparatorString = internalVersionComparatorToString(ptr->versionComparator, subTab);
    if (!versionComparatorString) {
        free(subTab);
        free(idString);
        free(versionString);
        free(newIgnored);
        free(dependencyString);
        return NULL;
    }
    nextElementNull = ptr->nextElement == NULL;
    nextElementString = nextElementNull ? "NULL" :
    internalDependencyDictElementToString(ptr->nextElement, subTab, newIgnored, newIgnoredLength);
    if (!nextElementString) {
        free(subTab);
        free(idString);
        free(versionString);
        free(newIgnored);
        free(dependencyString);
        free(versionComparatorString);
        return NULL;
    }
    previousElementNull = ptr->previousElement == NULL;
    previousElementString = previousElementNull ? "NULL" :
    internalDependencyDictElementToString(ptr->previousElement, subTab, newIgnored, newIgnoredLength);
    if (!previousElementString) {
        free(subTab);
        free(idString);
        free(versionString);
        free(newIgnored);
        free(dependencyString);
        free(versionComparatorString);
        if (!nextElementNull)
            free(nextElementString);
        return NULL;
    }

    length = 1 +
        LENGTH_TABS + 19 + strlen(idString) + 1 +
        LENGTH_TABS + 12 + strlen(dependencyString) + 1 +
        LENGTH_TABS + 9 + strlen(versionString) + 1 +
        LENGTH_TABS + 20 + strlen(versionComparatorString) + 1 +
        LENGTH_TABS + 7 + MAX_LENGTH_NUMBER + 1 +
        LENGTH_TABS + 14 + strlen(nextElementString) + 1 +
        LENGTH_TABS + 18 + strlen(previousElementString) + 1;

    result = malloc((length + 1) * sizeof(char));
    if (!result) {
        free(subTab);
        free(idString);
        free(versionString);
        free(newIgnored);
        free(dependencyString);
        free(versionComparatorString);
        if (!nextElementNull)
            free(nextElementString);
        if (!previousElementNull)
            free(previousElementString);
        return NULL;
    }
    sprintf(result,
        "\n"
        "%sResource Location: %s\n"
        "%sDependency: %s\n"
        "%sVersion: %s\n"
        "%sVersion Comparator: %s\n"
        "%sFlags: %i\n"
        "%sNext Element: %s\n"
        "%sPrevious Element: %s\n",
        tabs, idString,
        tabs, dependencyString,
        tabs, versionString,
        tabs, versionComparatorString,
        tabs, (int) ptr->flags,
        tabs, nextElementString,
        tabs, previousElementString
        );
    free(subTab);
    free(idString);
    free(versionString);
    free(newIgnored);
    free(dependencyString);
    free(versionComparatorString);
    if (!nextElementNull)
        free(nextElementString);
    if (!previousElementNull)
        free(previousElementString);
    return result;
}

char* dependencyDictElementToString(const DependencyDictElement* ptr)
{
    return internalDependencyDictElementToString(ptr, "", NULL, 0);
}

void freeDependencyDict(DependencyDict* ptr)
{
    assert(ptr); /* Dependency Dict is NULL */
    free(ptr);
}
