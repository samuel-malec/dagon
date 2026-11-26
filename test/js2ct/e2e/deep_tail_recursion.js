// A tail-recursive function with exactly one tail-call site, 1,000,000 calls
// deep (guard clause + tail call, the same shape as fib.js). The compiler
// merges such a function into a native loop, so the recursion depth must
// not be limited by the stack.
function countDown(n, acc) {
    if (n === 0) {
        return acc;
    }
    return countDown(n - 1, acc + 1);
}

function run() {
    assert(countDown(0, 0) === 0);
    assert(countDown(3, 10) === 13);
    assert(countDown(1000000, 0) === 1000000);
    assert(countDown(1000000, 7) === 1000007);
}

run();
