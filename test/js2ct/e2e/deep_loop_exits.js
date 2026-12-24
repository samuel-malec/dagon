// loops with exits must still run in constant stack space
let n = 0;
while (true) { if (n === 300000) { break; } n = n + 1; }
assert(n === 300000);

let odd = 0;
for (let i = 0; i < 300000; i = i + 1) {
    if (i % 2 === 0) { continue; }
    odd = odd + 1;
}
assert(odd === 150000);

function firstDivisible(n, d) {
    for (let i = n; ; i = i + 1) { if (i % d === 0) { return i; } }
}
assert(firstDivisible(1, 200003) === 200003);
