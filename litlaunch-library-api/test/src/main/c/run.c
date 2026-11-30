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

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "litlaunch/dependencies.h"
#include "litlaunch/litlaunch-library-api.h"

static Module *initLibraryApiTests(const Module* apiModule)
{
    const ResourceLocation *versionLocation =
        newResourceLocation(litLaunchNamespace, "litlaunch_library_api_tests_version");
    const Version *version = newVersion(versionLocation, LITLAUNCH_LIBRARY_API_TESTS_VERSION);
    const ResourceLocation *moduleLocation =
        newResourceLocation(litLaunchNamespace, "litlaunch_library_api_tests");
    const ResourceLocation *dependencyDictLocation =
        newResourceLocation(litLaunchNamespace, "litlaunch_library_api_tests_dependency_dict");
    DependencyDict *dependencyDict = newDependencyDict(dependencyDictLocation);
    const ResourceLocation *apiDependencyDictElementLocation =
        newResourceLocation(litLaunchNamespace, "litlaunch_library_api_tests_api_dependency_dict_element");
    const ResourceLocation *apiVersionLocation =
        newResourceLocation(litLaunchNamespace, "litlaunch_library_api_version");
    const Version *apiVersion = newVersion(apiVersionLocation, "0.2.7");
    addToDependencyDict(dependencyDict, apiDependencyDictElementLocation, apiModule,
        apiVersion, getSemVer2_0_0Comparator(), STATIC_DEP | REQUIRED_DEP);
    return newModule(moduleLocation, version, dependencyDict);
}

static void freeLibraryApiTests(Module* apiTestsModule) {
    DependencyDict* dependencyDict = (DependencyDict*) apiTestsModule->dependencyDict;
    DependencyDictElement* element;

    while ((element = dependencyDict->dependencyDictTop) != NULL) {
        freeResourceLocation((ResourceLocation*) element->id);
        freeResourceLocation((ResourceLocation*) element->version->id);
        freeVersion((Version*) element->version);
        removeFromDependencyDictAndFree(dependencyDict, element);
    }
    freeResourceLocation((ResourceLocation*) apiTestsModule->version->id);
    freeVersion((Version*) apiTestsModule->version);
    freeResourceLocation((ResourceLocation*) apiTestsModule->dependencyDict->id);
    freeDependencyDict((DependencyDict*) apiTestsModule->dependencyDict);
    freeResourceLocation((ResourceLocation*) apiTestsModule->id);
    freeModule(apiTestsModule);
}

int main(void)
{
    Module* apiModule;
    Module* apiTestsModule;
    DependencyDictElement* i;
    char* moduleString;
    int errors = 0;

    printf("DYNAMIC_DEP: %i\n", DYNAMIC_DEP);
    printf("STATIC_DEP: %i\n\n", STATIC_DEP);

    printf("OPTIONAL_DEP: %i\n", OPTIONAL_DEP);
    printf("REQUIRED_DEP: %i\n\n", REQUIRED_DEP);

    apiModule = initLibraryApi();
    apiTestsModule = initLibraryApiTests(apiModule);
    for (i = apiTestsModule->dependencyDict->dependencyDictBottom;
        i != NULL;
        i = i->nextElement) {
        enum EnumVersionComparatorResult comparatorResult;
        if ((comparatorResult =
            applyVersionComparator(i->versionComparator, i->version, i->dependency->version))
            != VERSION_MATCH) {
            const char* comparatorResultString;
            switch (comparatorResult) {
                case VERSION_MATCH:
                    comparatorResultString = "VERSION_MATCH";
                    break;
                case VERSION_REQUIRED_NEWER:
                    comparatorResultString = "VERSION_REQUIRED_NEWER";
                    break;
                case VERSION_REQUIRED_OLDER:
                    comparatorResultString = "VERSION_REQUIRED_OLDER";
                    break;
                case VERSION_INVALID:
                    comparatorResultString = "VERSION_INVALID";
                    break;
                default:
                    comparatorResultString = "UNKNOWN";
                    break;
            }
            printf("API Dependency Version Comparator Error: %s vs %s (%s)\n", i->version->versionValue,
                i->dependency->version->versionValue, comparatorResultString);
            errors += 1;
        }
    }

    moduleString = moduleToString(apiModule);
    printf("LitLaunch API Module: %s", moduleString);
    free(moduleString);
    moduleString = moduleToString(apiTestsModule);
    printf("LitLaunch API Tests Module: %s", moduleString);
    free(moduleString);

    freeLibraryApiTests(apiTestsModule);
    freeLitLaunchLibraryApi(apiModule);
    return errors;
}
