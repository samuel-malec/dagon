// else-if chains and nested ifs with early returns (outside of loops), in
// tail position, in non-tail position, and mixed. if_tail.js and
// if_early_return.js only have a single two-way split or flat guard clauses.
function sign(x) {
    if (x < 0) {
        return 0 - 1;
    } else if (x === 0) {
        return 0;
    } else {
        return 1;
    }
}

function grade(score) {
    if (score >= 90) {
        return "A";
    } else if (score >= 80) {
        return "B";
    } else if (score >= 70) {
        return "C";
    } else {
        return "F";
    }
}

// else-if chain in non-tail position: the code after it still runs
function bucket(x) {
    let r = 0;
    if (x < 10) {
        r = 1;
    } else if (x < 100) {
        r = 2;
    } else {
        r = 3;
    }
    return r * 10;
}

// nested if inside if, each level with its own early return
function triage(a, b) {
    if (a > 0) {
        if (b > 0) {
            return 1;
        }
        if (b < 0) {
            return 2;
        }
        return 3;
    }
    if (b > 0) {
        return 4;
    }
    return 5;
}

// a guard clause, then a split in non-tail position, then more code
function mixed(x) {
    if (x === 0) {
        return 100;
    }
    let y = x;
    if (x > 5) {
        y = x * 2;
    } else {
        y = x + 1;
    }
    return y + 1;
}

function run() {
    assert(sign(0 - 9) === 0 - 1);
    assert(sign(0) === 0);
    assert(sign(9) === 1);

    assert(grade(95) === "A");
    assert(grade(90) === "A");
    assert(grade(85) === "B");
    assert(grade(70) === "C");
    assert(grade(69) === "F");

    assert(bucket(5) === 10);
    assert(bucket(50) === 20);
    assert(bucket(500) === 30);

    assert(triage(1, 1) === 1);
    assert(triage(1, 0 - 1) === 2);
    assert(triage(1, 0) === 3);
    assert(triage(0, 1) === 4);
    assert(triage(0, 0) === 5);
    assert(triage(0 - 1, 0 - 1) === 5);

    assert(mixed(0) === 100);
    assert(mixed(3) === 5);
    assert(mixed(10) === 21);
}

run();
