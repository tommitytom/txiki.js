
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

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TJSRuntime TJSRuntime;

/* An embedder's exit hook: what tjs.exit(status) does instead of ending the process. It runs on the JS thread, inside
 * the JS call, with the exit's status and whether an exception was already PENDING when exit was called (a sibling
 * callback in the same loop turn that threw: that error is the session's, and the embedder reports it).
 *
 * The hook's job is to RECORD. The unwinding is txiki's: when the hook answers true, tjs.exit stops the loop and throws
 * an UNCATCHABLE error, so the JS stack unwinds through try/catch/finally, out of async functions and out of promise
 * jobs, and the embedder returns from its own loop and runs its teardown. An embedder that installs no hook - the stock
 * runtime, and the hosts whose exit is the process's own - keeps the old behaviour, where exit() ends the process from
 * inside the call and no caller's stack unwinds. A hook that answers false declines the exit, and the old behaviour is
 * what runs. */
typedef bool (*TJSExitHook)(TJSRuntime *qrt, int status, bool error_pending, void *opaque);

typedef struct TJSRunOptions {
    int mem_limit;
    size_t stack_size;
} TJSRunOptions;

void TJS_DefaultOptions(TJSRunOptions *options);
TJSRuntime *TJS_NewRuntime(void);
TJSRuntime *TJS_NewRuntimeOptions(TJSRunOptions *options);
/* Waits up to 2 s for the loop's requests in flight, so it must not be called from a callback of that loop. */
void TJS_FreeRuntime(TJSRuntime *qrt);
void TJS_Initialize(int argc, char **argv);
JSContext *TJS_GetJSContext(TJSRuntime *qrt);
TJSRuntime *TJS_GetRuntime(JSContext *ctx);
int TJS_Run(TJSRuntime *qrt);
void TJS_Stop(TJSRuntime *qrt);
/* Whether a stop has been asked for since this runtime was made: by TJS_Stop (an error path, or an embedder's exit
 * hook). The async handle that carries the request is not serviced when the loop is already being stopped, so an
 * embedder driving the loop by hand has to see the request here, in the same turn. */
bool TJS_StopRequested(TJSRuntime *qrt);
/* Give this runtime an exit hook (see TJSExitHook above). NULL restores the stock exit(). */
void TJS_SetExitHook(TJSRuntime *qrt, TJSExitHook hook, void *opaque);
/* Whether an embedder's exit hook has taken a tjs.exit since this runtime was made. Once it has, nothing else runs JS:
 * the session has exited, and a promise job, a timer callback or the module's load event would be code running after
 * the exit's own unwinding. */
bool TJS_ExitTaken(TJSRuntime *qrt);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif
