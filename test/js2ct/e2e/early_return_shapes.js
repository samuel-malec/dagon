// if statements where only some paths return
function elseIf(a) {
    if (a === 0) { return 1; } else if (a === 1) { return 2; }
    return 3;
}
assert(elseIf(0) === 1);
assert(elseIf(1) === 2);
assert(elseIf(2) === 3);

function thenOnly(n) {
    if (n < 0) { return 1; } else { n = n + 10; }
    return n;
}
assert(thenOnly(0 - 1) === 1);
assert(thenOnly(1) === 11);

function elseOnly(n) {
    if (n < 0) { n = n - 10; } else { return 1; }
    return n;
}
assert(elseOnly(0 - 1) === 0 - 11);
assert(elseOnly(1) === 1);

function nestedMaybe(n) {
    if (n > 0) {
        if (n > 5) { return 1; }
        n = n + 100;
    }
    return n;
}
assert(nestedMaybe(9) === 1);
assert(nestedMaybe(1) === 101);
assert(nestedMaybe(0) === 0);

function nestedBoth(n) {
    if (n > 0) { if (n > 5) { return 1; } else { return 2; } }
    return 3;
}
assert(nestedBoth(9) === 1);
assert(nestedBoth(1) === 2);
assert(nestedBoth(0) === 3);

function maybeInBoth(n) {
    if (n > 0) { if (n > 5) { return "a"; } } else { if (n < 0 - 5) { return "b"; } }
    if (n === 0) { return "zero"; }
    return "small";
}
assert(maybeInBoth(9) === "a");
assert(maybeInBoth(0 - 9) === "b");
assert(maybeInBoth(0) === "zero");
assert(maybeInBoth(2) === "small");

// falling off the end gives undefined
function noElse(n) { if (n > 0) { return 4; } }
assert(noElse(1) === 4);
assert(noElse(0) === undefined);

function bareAndValue(n) {
    if (n > 0) { return; }
    return 3;
}
assert(bareAndValue(1) === undefined);
assert(bareAndValue(0) === 3);
