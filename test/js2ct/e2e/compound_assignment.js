// Compound assignment on variables: += -= *= /= %=, as a statement, inside
// loops (accumulators) and on strings. The right-hand side may be any
// expression and is evaluated before the operator is applied.
function accumulate(n) {
    let sum = 0;
    let prod = 1;
    let i = 1;
    while (i <= n) {
        sum += i;
        prod *= i;
        i += 1;
    }
    return sum * 1000 + prod;
}

function run() {
    let x = 10;
    x += 5;
    assert(x === 15);
    x -= 3;
    assert(x === 12);
    x *= 2;
    assert(x === 24);
    x /= 4;
    assert(x === 6);
    x %= 4;
    assert(x === 2);

    // the whole right-hand side is computed first: x = x * (1 + 2)
    x *= 1 + 2;
    assert(x === 6);

    // negative operands
    let y = 5;
    y -= 8;
    assert(y === 0 - 3);
    y *= 0 - 2;
    assert(y === 6);

    // strings: += concatenates, converting a number operand
    let s = "a";
    s += "b";
    s += 1;
    s += s;
    assert(s === "ab1ab1");

    // 1+2+3+4+5 = 15 and 5! = 120
    assert(accumulate(5) === 15120);
    assert(accumulate(0) === 1);
}

run();
