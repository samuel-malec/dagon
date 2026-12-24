// return inside loops
function indexOf(a, n, x) {
    for (let i = 0; i < n; i = i + 1) {
        if (a[i] === x) { return i; }
    }
    return 0 - 1;
}
let a = [5, 7, 9];
assert(indexOf(a, 3, 5) === 0);
assert(indexOf(a, 3, 9) === 2);
assert(indexOf(a, 3, 4) === 0 - 1);

function forever(n) {
    while (true) {
        if (n === 5) { return n; }
        n = n + 1;
    }
}
assert(forever(1) === 5);

function immediately(n) {
    while (n > 0) { return 7; }
    return 3;
}
assert(immediately(1) === 7);
assert(immediately(0) === 3);

// out of two loops, with code after both
function pair(product) {
    let tried = 0;
    for (let i = 1; i < 10; i = i + 1) {
        for (let j = 1; j < 10; j = j + 1) {
            if (i * j === product) { return i * 10 + j; }
            tried = tried + 1;
        }
        tried = tried + 1000;
    }
    return tried;
}
assert(pair(42) === 67);
assert(pair(1) === 11);
assert(pair(97) === 9081);

// a loop inside an if inside a loop, and no value
function nothing(n) {
    for (let i = 0; i < n; i = i + 1) {
        if (i > 1) {
            for (let j = 0; j < 3; j = j + 1) { if (j === 1) { return; } }
        }
        n = n + 0;
    }
    return "end";
}
assert(nothing(5) === undefined);
assert(nothing(1) === "end");

// two loops one after another
function twoLoops(x) {
    for (let i = 0; i < 3; i = i + 1) { if (i === x) { return "first"; } }
    for (let i = 0; i < 6; i = i + 1) { if (i === x) { return "second"; } }
    return "none";
}
assert(twoLoops(1) === "first");
assert(twoLoops(4) === "second");
assert(twoLoops(9) === "none");
