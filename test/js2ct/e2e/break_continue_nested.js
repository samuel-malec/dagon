// each break or continue belongs to the innermost loop
let c = 0;
for (let i = 0; i < 5; i = i + 1) {
    let j = 0;
    while (true) {
        if (j === i) { break; }
        j = j + 1;
        if (j === 2) { continue; }
        c = c + 1;
    }
    if (i === 3) { continue; }
    c = c + 100;
}
assert(c === 407);

let found = 0 - 1;
for (let i = 0; i < 10; i = i + 1) {
    for (let j = 0; j < 10; j = j + 1) {
        if (i * j === 42) { found = i * 10 + j; break; }
    }
    if (found > 0) { break; }
}
assert(found === 67);
