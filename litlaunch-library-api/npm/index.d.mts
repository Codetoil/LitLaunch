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

/** A pointer into the module's linear memory. */
export type Pointer = number;

export type CType = "number" | "string" | "boolean" | "array" | null;

export interface LitLaunchLibraryApiModule {
    /**
     * Every extern function in the public C headers, exported with a leading
     * underscore (e.g. `_initLibraryApi`), plus `_malloc` and `_free`.
     */
    [exported: `_${string}`]: (...args: number[]) => number;

    ccall(ident: string, returnType: CType, argTypes: CType[], args: unknown[]): any;
    cwrap(ident: string, returnType: CType, argTypes: CType[]): (...args: any[]) => any;
    UTF8ToString(ptr: Pointer, maxBytesToRead?: number): string;
    stringToNewUTF8(str: string): Pointer;
}

export interface LitLaunchLibraryApiOptions {
    /** Resolve the path or URL of the `.wasm` file (e.g. when a bundler moves it). */
    locateFile?(path: string, scriptDirectory: string): string;
    /** Supply the `.wasm` bytes directly instead of fetching them. */
    wasmBinary?: ArrayBuffer | Uint8Array;
    print?(text: string): void;
    printErr?(text: string): void;
    [key: string]: unknown;
}

export default function LitLaunchLibraryApi(
    options?: LitLaunchLibraryApiOptions
): Promise<LitLaunchLibraryApiModule>;
