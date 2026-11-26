// Number semantics end to end: results beyond the i32 range do not wrap
// (only literals are limited to i32), fractional division, the sign of %,
// Infinity and NaN, 32-bit bitwise behaviour, and implicit conversions.
// (A negative left operand of >> is not covered here.)
function run() {
    // growth past INT32_MAX
    assert(2147483647 + 1 > 2147483647);
    assert(2147483647 + 1 - 2147483647 === 1);
    assert(65536 * 65536 / 65536 === 65536);
    assert(46341 * 46341 > 2147483647);

    // division is not integer division
    assert(7 / 2 * 2 === 7);
    assert(7 / 2 > 3);
    assert(7 / 2 < 4);
    assert(0 - 7 / 2 < 0 - 3);

    // the remainder takes the sign of the dividend
    assert(7 % 3 === 1);
    assert((0 - 7) % 3 === 0 - 1);
    assert(7 % (0 - 3) === 1);
    assert((0 - 7) % (0 - 3) === 0 - 1);

    // division by zero
    assert(1 / 0 > 2147483647);
    assert(0 - 1 / 0 < 0 - 2147483647);
    assert((0 / 0 === 0 / 0) === false);
    assert(0 / 0 !== 0 / 0);
    assert((5 % 0 === 5 % 0) === false);

    // bitwise operators work on 32-bit integers
    assert(((0 - 1) & 255) === 255);
    assert(((0 - 8) | 3) === 0 - 5);
    assert((6 ^ 6) === 0);
    assert(~0 === 0 - 1);
    assert(~(0 - 1) === 0);
    assert((2147483647 + 1 | 0) === 0 - 2147483647 - 1);
    assert((7 / 2 | 0) === 3);
    assert((1 << 31) === 0 - 2147483647 - 1);
    assert((1 << 32) === 1);
    assert((16 >> 33) === 8);

    // operands are converted
    assert("5" - 2 === 3);
    assert("5" * "4" === 20);
    assert(true + 1 === 2);
    assert(true + true === 2);
    assert(-"3" === 0 - 3);
    assert(("a" - 1 === "a" - 1) === false);

    // comparisons of mixed types
    assert(true == 1);
    assert((true === 1) === false);
    assert(false == 0);
    assert(true > false);
    assert((undefined < 1) === false);
    assert((undefined == 0) === false);
}

run();
