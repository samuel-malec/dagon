// the body of a do-while is lowered twice, so its exits must work in both copies
let n = 0;
do { n = n + 1; if (n === 1) { break; } } while (n < 5);
assert(n === 1); // leaves in the first pass

n = 0;
do { n = n + 1; if (n === 3) { break; } } while (n < 5);
assert(n === 3); // leaves in a later pass

let odd = 0;
let i = 0;
do {
    i = i + 1;
    if (i % 2 === 0) { continue; } // continue goes on to the condition
    odd = odd + 1;
} while (i < 9);
assert(i === 9);
assert(odd === 5);

function firstAbove(x, limit) {
    do {
        if (x > limit) { return x; }
        x = x * 2;
    } while (x < 1000);
    return 0 - 1;
}
assert(firstAbove(50, 10) === 50);
assert(firstAbove(3, 40) === 48);
assert(firstAbove(600, 5000) === 0 - 1);

let calls = 0;
do {
    function twice(v) { return v * 2; }
    calls = calls + twice(1);
} while (calls < 6);
assert(calls === 6);
