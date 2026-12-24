assert("é".length === 1);
assert("čaj €".length === 5);
assert("a😀".length === 3);
assert("č" + "aj" === "čaj");
let o = { x: "ľ" };
o["ž"] = 5;
assert(o.x === "ľ");
assert(o["ž"] === 5);
