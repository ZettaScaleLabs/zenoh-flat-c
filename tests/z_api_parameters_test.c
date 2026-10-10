//
// Copyright (c) 2026 ZettaScale Technology
//
// This program and the accompanying materials are made available under the
// terms of the Eclipse Public License 2.0 which is available at
// http://www.eclipse.org/legal/epl-2.0, or the Apache License, Version 2.0
// which is available at https://www.apache.org/licenses/LICENSE-2.0.
//
// SPDX-License-Identifier: EPL-2.0 OR Apache-2.0
//
// Contributors:
//   ZettaScale Zenoh Team, <zenoh@zettascale.tech>
//
#include <string.h>

#include "zenoh_flat.h"

#undef NDEBUG
#include <assert.h>

// Selector-parameters processing: plain-string operations with the exact
// `zenoh::query::Parameters` semantics — entries split on `;`, key/value on
// the first `=`, no percent-decoding, first-match-wins lookup, any input
// accepted.

void test_get(void) {
    char* v = z_parameters_get("a=1;b=2;c=3|4|5", "b");
    assert(v != NULL && strcmp(v, "2") == 0);
    z_free(v);

    // Absent key: NULL.
    assert(z_parameters_get("a=1", "missing") == NULL);

    // Duplicated key: the FIRST occurrence wins.
    v = z_parameters_get("a=1;a=2", "a");
    assert(v != NULL && strcmp(v, "1") == 0);
    z_free(v);

    // Value split on the FIRST '=' only; no percent-decoding.
    v = z_parameters_get("a=b=c", "a");
    assert(v != NULL && strcmp(v, "b=c") == 0);
    z_free(v);
    v = z_parameters_get("k=%20", "k");
    assert(v != NULL && strcmp(v, "%20") == 0);
    z_free(v);

    // Flag without a value: empty string, not NULL.
    v = z_parameters_get("flag;a=1", "flag");
    assert(v != NULL && strcmp(v, "") == 0);
    z_free(v);
}

void test_values(void) {
    uintptr_t len = 0;
    char** vals = z_parameters_values("a=1;c=3|4|5", "c", &len);
    assert(len == 3);
    assert(strcmp(vals[0], "3") == 0);
    assert(strcmp(vals[1], "4") == 0);
    assert(strcmp(vals[2], "5") == 0);
    z_free_array(vals, len, z_free);

    // Absent key: empty list.
    vals = z_parameters_values("a=1", "missing", &len);
    assert(len == 0);
    z_free_array(vals, len, z_free);
}

void test_contains_key(void) {
    assert(z_parameters_contains_key("a=1;b=2", "a"));
    assert(!z_parameters_contains_key("a=1;b=2", "c"));
}

void test_insert(void) {
    // Every entry for the key is replaced; the new pair goes to the end.
    char* s = z_parameters_insert("a=1;b=2;a=3", "a", "9");
    assert(s != NULL && strcmp(s, "b=2;a=9") == 0);
    z_free(s);

    s = z_parameters_insert("x=1", "new", "2");
    assert(s != NULL && strcmp(s, "x=1;new=2") == 0);
    z_free(s);
}

void test_remove(void) {
    // Removing the first key keeps the rest.
    char* s = z_parameters_remove("a=1;b=2", "a");
    assert(s != NULL && strcmp(s, "b=2") == 0);
    z_free(s);

    // CANARY — upstream zenoh's `parameters::remove` currently drops the
    // entries PRECEDING the removed key, and removing an absent key erases
    // everything (fix pending in eclipse-zenoh/zenoh#2687). These assert the
    // present buggy behavior so this test fails the moment the fix lands:
    // then replace them with the documented contract —
    //   remove("b=2;a=1;c=3", "a")   == "b=2;c=3"
    //   remove("x=1;y=2", "missing") == "x=1;y=2"
    s = z_parameters_remove("b=2;a=1;c=3", "a");
    assert(s != NULL && strcmp(s, "c=3") == 0);
    z_free(s);
    s = z_parameters_remove("x=1;y=2", "missing");
    assert(s != NULL && strcmp(s, "") == 0);
    z_free(s);
}

void test_extend(void) {
    // The other side's values win on conflicting keys.
    char* s = z_parameters_extend("a=1;b=2", "b=3;d=4");
    assert(s != NULL && strcmp(s, "a=1;b=3;d=4") == 0);
    z_free(s);
}

void test_is_well_formed(void) {
    assert(z_parameters_is_well_formed("a=1;b=2"));
    assert(z_parameters_is_well_formed("flag"));
    assert(!z_parameters_is_well_formed(""));
    assert(!z_parameters_is_well_formed("a=1;=2"));  // empty key
}

int main(void) {
    test_get();
    test_values();
    test_contains_key();
    test_insert();
    test_remove();
    test_extend();
    test_is_well_formed();
    return 0;
}
