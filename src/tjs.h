
/*
 * QuickJS libuv bindings
 *
 * Copyright (c) 2019-present Saúl Ibarra Corretgé <s@saghul.net>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#ifndef TJS_H
#define TJS_H

#include <quickjs.h>

typedef struct TJSRuntime TJSRuntime;

/*
 * Called once for each new runtime, when it is complete and before it runs any
 * script but txiki.js' own startup code. A Worker's runtime counts: it inherits
 * the hook of the runtime that starts it, so nested Workers get it too, and the
 * hook runs ahead of the Worker's bootstrap, preloads and entry module.
 *
 * It runs on the thread the runtime is created on (a Worker's own thread for a
 * Worker), possibly at the same time as the hook of another runtime. `core` is
 * the object behind `tjs:internal/core`, borrowed for the call; the globals are
 * reachable through JS_GetGlobalObject(ctx). The hook may add, change and delete
 * properties of both. It must not turn the event loop, free the runtime or leave
 * an exception pending.
 */
typedef void (*TJSNewRuntimeHook)(JSContext *ctx, JSValueConst core);

typedef struct TJSRunOptions {
    int mem_limit;
    size_t stack_size;
    TJSNewRuntimeHook on_new_runtime; /* NULL for none */
} TJSRunOptions;

/* Every field gets its default. `on_new_runtime` is NULL, or the function that
 * the CMake setting TJS_NEW_RUNTIME_HOOK names; it is also what
 * TJS_NewRuntime() uses. */
void TJS_DefaultOptions(TJSRunOptions *options);
TJSRuntime *TJS_NewRuntime(void);
TJSRuntime *TJS_NewRuntimeOptions(TJSRunOptions *options);
void TJS_FreeRuntime(TJSRuntime *qrt);
void TJS_Initialize(int argc, char **argv);
JSContext *TJS_GetJSContext(TJSRuntime *qrt);
TJSRuntime *TJS_GetRuntime(JSContext *ctx);
int TJS_Run(TJSRuntime *qrt);
void TJS_Stop(TJSRuntime *qrt);

#endif
