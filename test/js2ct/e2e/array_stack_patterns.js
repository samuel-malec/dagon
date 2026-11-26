// Arrays used as growable lists and stacks through the supported operations:
// index assignment (a[a.length] = x appends), reading a[a.length - 1],
// shrinking with a.length = n, nested arrays, and passing an array to a
// function that mutates it (arrays are references).
function pushAll(a, n) {
    let i = 0;
    while (i < n) {
        a[a.length] = i * i;
        i = i + 1;
    }
    return a;
}

function sum(a) {
    let total = 0;
    let i = 0;
    while (i < a.length) {
        total = total + a[i];
        i = i + 1;
    }
    return total;
}

function reversed(a) {
    let out = [];
    let i = a.length - 1;
    while (i >= 0) {
        out[out.length] = a[i];
        i = i - 1;
    }
    return out;
}

// drops the last element and returns it
function popLast(a) {
    let last = a[a.length - 1];
    a.length = a.length - 1;
    return last;
}

function run() {
    let a = [];
    assert(a.length === 0);
    assert(a[0] === undefined);

    a[a.length] = 7;
    a[a.length] = 8;
    a[a.length] = 9;
    assert(a.length === 3);
    assert(a[a.length - 1] === 9);

    // pop: last element comes back, the length shrinks, the slot is gone
    assert(popLast(a) === 9);
    assert(a.length === 2);
    assert(a[2] === undefined);
    assert(popLast(a) === 8);
    assert(popLast(a) === 7);
    assert(a.length === 0);

    // refilling after emptying
    a[a.length] = 1;
    assert(a.length === 1);
    assert(a[0] === 1);

    // a function that appends through its parameter changes the caller's array
    let b = [];
    pushAll(b, 5);
    assert(b.length === 5);
    assert(b[4] === 16);
    assert(sum(b) === 30);

    let r = reversed(b);
    assert(r.length === 5);
    assert(r[0] === 16);
    assert(r[4] === 0);
    assert(b[0] === 0);

    // truncating to a shorter length
    b.length = 2;
    assert(b.length === 2);
    assert(sum(b) === 1);
    assert(b[2] === undefined);

    // an element can be any value, falsy ones included
    let mixed = [];
    mixed[mixed.length] = 0;
    mixed[mixed.length] = "";
    mixed[mixed.length] = false;
    mixed[mixed.length] = undefined;
    assert(mixed.length === 4);
    assert(mixed[0] === 0);
    assert(mixed[1] === "");
    assert(mixed[2] === false);
    assert(mixed[3] === undefined);
    assert(popLast(mixed) === undefined);
    assert(popLast(mixed) === false);
    assert(mixed.length === 2);

    // nested arrays
    let grid = [[1, 2], [3, 4]];
    assert(grid[1][0] === 3);
    assert(grid[0].length === 2);
    let row = grid[1];
    row[0] = 30;
    assert(grid[1][0] === 30);
}

run();
