// A plain while loop that runs 1,000,000 iterations. The compiler turns a
// loop into a native goto loop, so this must finish in constant stack; if
// that merging breaks, it dies with "stack overflow" long before the end.
function countUp(n) {
    let i = 0;
    while (i < n) {
        i = i + 1;
    }
    return i;
}

function sumOfTwos(n) {
    let i = 0;
    let s = 0;
    while (i < n) {
        s = s + 2;
        i = i + 1;
    }
    return s;
}

function run() {
    assert(countUp(0) === 0);
    assert(countUp(5) === 5);
    assert(countUp(1000000) === 1000000);
    assert(sumOfTwos(1000000) === 2000000);
}

run();
