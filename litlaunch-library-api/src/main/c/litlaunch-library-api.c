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

#include "litlaunch/config.h"
#include "litlaunch/location.h"
#include "litlaunch/dependencies_internal.h"
#include "litlaunch/litlaunch-library-api.h"

Module *initLibraryApi(void)
{
    const ResourceLocation *versionLocation;
    const Version *version;
    const ResourceLocation *moduleLocation;
    const ResourceLocation *dependencyDictLocation;
    const DependencyDict *dependencyDict;

    initVersionComparators();
    versionLocation = newResourceLocation(litLaunchNamespace, "litlaunch_library_api_version");
    version = newVersion(versionLocation, LITLAUNCH_LIBRARY_API_VERSION);
    moduleLocation = newResourceLocation(litLaunchNamespace, "litlaunch_library_api");
    dependencyDictLocation = newResourceLocation(litLaunchNamespace, "litlaunch_library_api_dependency_dict");
    dependencyDict = newDependencyDict(dependencyDictLocation);
    return newModule(moduleLocation, version, dependencyDict);
}

void freeLitLaunchLibraryApi(Module* apiModule) {
    freeVersionComparators();
    freeResourceLocation((ResourceLocation*) apiModule->version->id);
    freeVersion((Version*) apiModule->version);
    freeResourceLocation((ResourceLocation*) apiModule->dependencyDict->id);
    freeDependencyDict((DependencyDict*) apiModule->dependencyDict);
    freeResourceLocation((ResourceLocation*) apiModule->id);
    freeModule(apiModule);
}