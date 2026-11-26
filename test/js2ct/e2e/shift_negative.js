// `>>` is an arithmetic shift: it keeps the sign of a negative left operand
// (ct2qjs once emitted the logical `shr` opcode here, giving 2147483644 for -8 >> 1).
function run() {
    assert((-8 >> 1) === -4);
    assert((-9 >> 1) === -5);
    assert((-1 >> 5) === -1);
    assert((-256 >> 4) === -16);
    assert((8 >> 1) === 4);
}

run();
