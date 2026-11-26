// Function odds and ends: calling a function declared later in the file,
// functions without a return value (and an early bare 'return;'), functions declared
// inside functions, call results used as arguments, several parameters, and
// recursion with more than one parameter (non-tail and tail position).
function run() {
    // declared below, called here
    assert(triple(4) === 12);

    // nested calls: each result is the next call's argument
    assert(add(add(1, 2), add(3, add(4, 5))) === 15);
    assert(add3(1, 2, 3) === 6);
    assert(sub(10, 3) === 7);
    assert(sub(3, 10) === 0 - 7);
    assert(weighted(1, 2, 3, 4, 5) === 12345);

    // no return value reads as undefined
    assert(noReturn() === undefined);

    // a void function that mutates its argument, with an early bare return
    let o = { n: 0 };
    incrementUnlessFull(o);
    incrementUnlessFull(o);
    incrementUnlessFull(o);
    incrementUnlessFull(o);
    assert(o.n === 3);

    // inner declarations
    function square(x) {
        return x * x;
    }
    assert(square(5) === 25);
    assert(square(square(2)) === 16);

    // recursion with several parameters
    assert(gcd(48, 18) === 6);
    assert(gcd(17, 5) === 1);
    assert(power(2, 10) === 1024);
    assert(power(3, 0) === 1);
    assert(digitSum(12345, 0) === 15);
    assert(ackermann(2, 3) === 9);
}

function triple(x) {
    return x * 3;
}

function add(a, b) {
    return a + b;
}

function add3(a, b, c) {
    return a + b + c;
}

function sub(a, b) {
    return a - b;
}

function weighted(a, b, c, d, e) {
    return a * 10000 + b * 1000 + c * 100 + d * 10 + e;
}

function noReturn() {
    let unused = 1;
}

function incrementUnlessFull(o) {
    if (o.n >= 3) {
        return;
    }
    o.n = o.n + 1;
}

function gcd(a, b) {
    if (b === 0) {
        return a;
    }
    return gcd(b, a % b);
}

function power(base, exp) {
    if (exp === 0) {
        return 1;
    }
    return base * power(base, exp - 1);
}

// tail-recursive with an accumulator
function digitSum(n, acc) {
    if (n === 0) {
        return acc;
    }
    return digitSum((n - n % 10) / 10, acc + n % 10);
}

// Ackermann function: recurses on both parameters, non-tail; ackermann(2, n) == 2*n + 3
function ackermann(m, n) {
    if (m === 0) {
        return n + 1;
    }
    if (n === 0) {
        return ackermann(m - 1, 1);
    }
    return ackermann(m - 1, ackermann(m, n - 1));
}

run();
