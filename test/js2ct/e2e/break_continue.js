// break and continue in every kind of loop
let i = 0;
while (true) {
    if (i === 3) { break; }
    i = i + 1;
}
assert(i === 3);

let sum = 0;
for (let k = 0; k < 6; k = k + 1) {
    if (k === 2) { continue; }
    if (k === 5) { break; }
    sum = sum + k;
}
assert(sum === 8); // 0 + 1 + 3 + 4

// break skips the update, continue does not
let j = 0;
for (j = 0; j < 10; j = j + 1) { if (j === 4) { break; } }
assert(j === 4);
let steps = 0;
for (j = 0; j < 10; j = j + 1) { steps = steps + 1; continue; }
assert(j === 10);
assert(steps === 10);

// no condition at all
let n = 0;
for (;;) { n = n + 1; if (n > 6) { break; } }
assert(n === 7);

// the condition is not evaluated again after break
let checks = 0;
while ((checks = checks + 1) < 10) { if (checks === 2) { break; } }
assert(checks === 2);

// without braces
let m = 0;
while (m < 10) if (m === 5) break; else m = m + 1;
assert(m === 5);
