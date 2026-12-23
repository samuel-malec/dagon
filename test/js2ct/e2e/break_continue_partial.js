// break and continue buried in an if that may also fall through, with code after it
let log = "";
for (let i = 0; i < 8; i = i + 1) {
    if (i > 1) {
        if (i === 3) { continue; }
        if (i === 6) { log = log + "!"; break; }
        log = log + "a";
    } else {
        log = log + "b";
    }
    log = log + i;
}
assert(log === "b0b1a2a4a5!");

let both = 0;
for (let i = 0; i < 6; i = i + 1) {
    if (i === 1) { continue; } else if (i === 4) { break; } else { both = both + 10; }
    both = both + 1;
}
assert(both === 33); // i = 0, 2, 3
