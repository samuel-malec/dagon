// The same one-tail-site recursion written with an explicit if/else instead
// of a guard clause, 1,000,000 calls deep.
function addTwos(n, acc) {
    if (n === 0) {
        return acc;
    } else {
        return addTwos(n - 1, acc + 2);
    }
}

function run() {
    assert(addTwos(0, 5) === 5);
    assert(addTwos(4, 0) === 8);
    assert(addTwos(1000000, 0) === 2000000);
}

run();
