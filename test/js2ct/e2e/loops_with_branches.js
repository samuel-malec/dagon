// Loops whose bodies branch: if/else and else-if inside while and for,
// nested loops with a condition on both counters, and loop conditions with
// && / || (short-circuit: the array is never read past its end). The
// existing loop fixtures carry plain arithmetic bodies.
function collatzSteps(n) {
    let steps = 0;
    while (n !== 1) {
        if (n % 2 === 0) {
            n = n / 2;
        } else {
            n = 3 * n + 1;
        }
        steps = steps + 1;
    }
    return steps;
}

function classifyAll(n) {
    let neg = 0;
    let zero = 0;
    let pos = 0;
    for (let i = 0 - n; i <= n; i = i + 1) {
        if (i < 0) {
            neg = neg + 1;
        } else if (i === 0) {
            zero = zero + 1;
        } else {
            pos = pos + 1;
        }
    }
    return neg * 10000 + zero * 100 + pos;
}

// counts the cells of an n x n grid: on the diagonal 10, above it 1, below 0
function weightedCells(n) {
    let total = 0;
    let i = 0;
    while (i < n) {
        let j = 0;
        while (j < n) {
            if (i === j) {
                total = total + 10;
            } else {
                if (i < j) {
                    total = total + 1;
                }
            }
            j = j + 1;
        }
        i = i + 1;
    }
    return total;
}

// index of the first 0 in a[0..n), or n if there is none
function firstZero(a, n) {
    let i = 0;
    while (i < n && a[i] !== 0) {
        i = i + 1;
    }
    return i;
}

// loop continues while either counter is still below its limit
function eitherBelow(a, b) {
    let steps = 0;
    while (a < 3 || b < 5) {
        a = a + 1;
        b = b + 1;
        steps = steps + 1;
    }
    return steps;
}

function run() {
    assert(collatzSteps(1) === 0);
    assert(collatzSteps(6) === 8);
    assert(collatzSteps(27) === 111);

    assert(classifyAll(3) === 30103);
    assert(classifyAll(0) === 100);

    // 4x4: diagonal 4*10 + above-diagonal 6*1
    assert(weightedCells(4) === 46);
    assert(weightedCells(0) === 0);

    let data = [5, 6, 0, 7];
    assert(firstZero(data, 4) === 2);
    assert(firstZero(data, 2) === 2);
    assert(firstZero(data, 0) === 0);

    assert(eitherBelow(0, 0) === 5);
    assert(eitherBelow(10, 0) === 5);
    assert(eitherBelow(10, 10) === 0);
}

run();
