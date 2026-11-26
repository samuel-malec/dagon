// Strings beyond strings.js: concatenation with other types, building a
// string in a loop, ordering comparisons (lexicographic, not numeric),
// length, character access, and strings travelling through function calls.
function repeat(s, n) {
    let out = "";
    let i = 0;
    while (i < n) {
        out = out + s;
        i = i + 1;
    }
    return out;
}

function repeatRec(s, n) {
    if (n === 0) {
        return "";
    }
    return s + repeatRec(s, n - 1);
}

function describe(n) {
    if (n < 0) {
        return "negative";
    } else if (n === 0) {
        return "zero";
    } else {
        return "positive";
    }
}

function run() {
    // concatenation converts the other operand to a string
    assert("a" + 1 === "a1");
    assert(1 + "a" === "1a");
    assert(1 + 2 + "3" === "33");
    assert("1" + 2 + 3 === "123");
    assert("x" + true === "xtrue");
    assert("" + 5 === "5");
    assert("1" + "1" === "11");

    // building strings
    assert(repeat("ab", 3) === "ababab");
    assert(repeat("x", 0) === "");
    assert(repeatRec("ab", 3) === "ababab");
    assert(describe(0 - 4) + "/" + describe(0) + "/" + describe(4) === "negative/zero/positive");

    // ordering is lexicographic
    assert("a" < "b");
    assert("apple" < "banana");
    assert("abc" < "abd");
    assert("a" < "ab");
    assert("" < "a");
    assert(("b" < "a") === false);
    assert("abc" <= "abc");
    assert("abd" >= "abc");
    assert("10" < "9");
    assert(("10" < 9) === false);

    // equality, loose and strict
    assert("abc" == "abc");
    assert("abc" != "abd");
    assert(("a" === "A") === false);
    assert("" == 0);
    assert(("" === 0) === false);

    // length and character access
    let s = "hello";
    assert(s.length === 5);
    assert("".length === 0);
    assert(s[0] === "h");
    assert(s[4] === "o");
    assert(s[5] === undefined);
    assert((s + s).length === 10);
}

run();
