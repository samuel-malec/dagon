// Non-recursive wrappers calling a tail-recursive helper and a loop helper
// with a 1,000,000-step workload. The wrappers themselves stay ordinary
// (non-merged) code while the helpers they call run in constant stack, and
// a wrapper of a wrapper must not change that.
function recHelper(n, acc) {
    if (n === 0) {
        return acc;
    }
    return recHelper(n - 1, acc + 3);
}

function loopHelper(n) {
    let i = 0;
    let s = 0;
    while (i < n) {
        s = s + 1;
        i = i + 1;
    }
    return s;
}

function viaRecursion(n) {
    return recHelper(n, 0);
}

function viaLoop(n) {
    return loopHelper(n);
}

function both(n) {
    return viaRecursion(n) + viaLoop(n);
}

function run() {
    assert(viaRecursion(1000000) === 3000000);
    assert(viaLoop(1000000) === 1000000);
    assert(both(100000) === 400000);
    assert(both(2) === 8);
}

run();
