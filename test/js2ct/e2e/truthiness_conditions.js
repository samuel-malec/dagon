// Conditions are JS truthiness, not just booleans: if / else, while and the
// logical operators accept any value. Falsy: 0, "", undefined, false, NaN.
// Truthy: everything else, including "0", empty arrays and empty objects.
// && and || return one of their operands and short-circuit.
function pick(x) {
    if (x) {
        return "truthy";
    }
    return "falsy";
}

function notOf(x) {
    return !x;
}

function countWhile(x) {
    // runs the loop body once if x is truthy, otherwise never
    let n = 0;
    while (x) {
        n = n + 1;
        x = 0;
    }
    return n;
}

function run() {
    assert(pick(0) === "falsy");
    assert(pick("") === "falsy");
    assert(pick(undefined) === "falsy");
    assert(pick(false) === "falsy");
    assert(pick(0 / 0) === "falsy");

    assert(pick(1) === "truthy");
    assert(pick(0 - 1) === "truthy");
    assert(pick("0") === "truthy");
    assert(pick("a") === "truthy");
    assert(pick(true) === "truthy");
    assert(pick([]) === "truthy");
    assert(pick({}) === "truthy");

    // ! always yields a real boolean
    assert(notOf(0) === true);
    assert(notOf("") === true);
    assert(notOf(5) === false);
    assert(notOf("x") === false);
    assert(!!5 === true);
    assert(!!0 === false);

    assert(countWhile(7) === 1);
    assert(countWhile("") === 0);
    assert(countWhile(undefined) === 0);

    // && returns the first falsy operand or the last one; || the first truthy
    assert((0 && 5) === 0);
    assert((3 && 5) === 5);
    assert(("" && "x") === "");
    assert(("a" && "b") === "b");
    assert((0 || "") === "");
    assert((0 || 6) === 6);
    assert(("a" || "b") === "a");
    assert((undefined || 0 || 9) === 9);
    assert((1 && 2 && 3) === 3);
    assert((1 && 0 && 3) === 0);

    // the right operand is only evaluated when needed
    let hits = 0;
    let t1 = 0 && (hits = hits + 1);
    let t2 = 1 || (hits = hits + 1);
    assert(hits === 0);
    let t3 = 1 && (hits = hits + 1);
    let t4 = 0 || (hits = hits + 1);
    assert(hits === 2);

    // mixed conditions
    let a = 3;
    let b = 0;
    if (a && !b) {
        assert(true);
    } else {
        assert(false);
    }
    if (b || (a > 5)) {
        assert(false);
    }
}

run();
