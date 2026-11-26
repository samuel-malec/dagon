// A for loop of 1,000,000 iterations with an if/else in the body and two
// loop-carried variables. Like deep_while_loop.js this only passes if the
// loop runs as a native loop in constant stack; the if/else inside the body
// makes sure branching within one iteration does not break that.
function tally(n) {
    let evens = 0;
    let odds = 0;
    for (let i = 0; i < n; i = i + 1) {
        if (i % 2 === 0) {
            evens = evens + 1;
        } else {
            odds = odds + 3;
        }
    }
    return evens * 4 + odds;
}

function run() {
    // n = 7: evens at i = 0,2,4,6 -> 4; odds at i = 1,3,5 -> 9; 4*4 + 9
    assert(tally(7) === 25);
    assert(tally(0) === 0);
    // n = 1,000,000: 500,000 evens, 500,000 odds worth 3 each
    assert(tally(1000000) === 3500000);
}

run();
