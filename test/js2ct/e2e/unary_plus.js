let x = +(+(+1));
assert(x === 1);

let n = 41;
let y = +(+n);
assert(y === 41);

let z = +(-(+5));
assert(z === -5);

// + converts to a number
assert(+"7" === 7);
assert(+true === 1);
let text = "12";
assert(+text + 1 === 13);
