/*
 * txiki.js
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

#include "private.h"


int tjs__eval_bytecode(JSContext *ctx, const uint8_t *buf, size_t buf_len, bool check_promise) {
    JSValue obj = JS_ReadObject(ctx, buf, buf_len, JS_READ_OBJ_BYTECODE);

    if (JS_IsException(obj)) {
        goto error;
    }

    if (JS_VALUE_GET_TAG(obj) == JS_TAG_MODULE) {
        if (JS_ResolveModule(ctx, obj) < 0) {
            JS_FreeValue(ctx, obj);
            goto error;
        }

        js_module_set_import_meta(ctx, obj, false, false);
    }

    JSValue val = JS_EvalFunction(ctx, obj);
    if (JS_IsException(val)) {
        goto error;
    }

    if (check_promise) {
        JSPromiseStateEnum promise_state = JS_PromiseState(ctx, val);
        if (promise_state != JS_PROMISE_NOT_A_PROMISE) {
            // It's a promise!
            if (promise_state == JS_PROMISE_REJECTED) {
                JSValue res = JS_PromiseResult(ctx, val);
                /* A module the embedder's exit hook ended rejects with the hook's uncatchable marker: that rejection is
                 * the EXIT unwinding, not a failed evaluation, so nothing is printed and the module counts as
                 * evaluated. The marker is freed with the promise it is held in. */
                if (TJS_ExitTaken(TJS_GetRuntime(ctx))) {
                    JS_FreeValue(ctx, res);
                    JS_FreeValue(ctx, val);

                    return 0;
                }
                tjs_dump_error1(ctx, res);
                JS_FreeValue(ctx, res);
                JS_FreeValue(ctx, val);

                return -1;
            }
        }
    }

    JS_FreeValue(ctx, val);

    return 0;

error:
    if (TJS_ExitTaken(TJS_GetRuntime(ctx))) {
        /* The module's evaluation threw the exit hook's uncatchable marker. That is what every one of the compiled-in
         * dispatcher's own exits is - --version, --help, the bare index, an unknown command, a tool's --help - and a
         * synchronous runSession tool's return too. It is the EXIT unwinding, not an evaluation failure: the marker is
         * freed and the module counts as evaluated, so the embedder returns from its loop with the hook's status. */
        JS_FreeValue(ctx, JS_GetException(ctx));
        return 0;
    }
    tjs_dump_error(ctx);
    return -1;
}
