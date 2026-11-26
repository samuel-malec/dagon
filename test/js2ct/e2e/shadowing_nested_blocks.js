// Block scoping: an inner let hides an outer variable only until its block
// ends; assignments to the outer variable inside the block still reach it;
// loop-body lets are fresh on every iteration; parameters can be shadowed.
// shadowing.js only has one level of if-block shadowing.
function plainBlock() {
    let x = 1;
    {
        let x = 2;
        assert(x === 2);
        {
            let x = 3;
            assert(x === 3);
        }
        assert(x === 2);
    }
    assert(x === 1);
}

// no shadowing here: the block assigns to the outer variable
function assignThroughBlock() {
    let x = 1;
    {
        x = 5;
    }
    assert(x === 5);
}

function shadowParameter(n) {
    if (n > 0) {
        let n = 100;
        assert(n === 100);
    }
    return n;
}

function shadowInLoopBody(count) {
    let total = 0;
    let i = 0;
    while (i < count) {
        let step = i * 10;
        total = total + step;
        i = i + 1;
    }
    return total;
}

// the loop body declares a variable named like the one outside the loop
function loopBodyShadowsOuter() {
    let v = 7;
    let i = 0;
    while (i < 3) {
        let v = i;
        assert(v === i);
        i = i + 1;
    }
    assert(v === 7);
}

function shadowInBothBranches(flag) {
    let r = 0;
    if (flag) {
        let r = 1;
        assert(r === 1);
    } else {
        let r = 2;
        assert(r === 2);
    }
    assert(r === 0);
    return r;
}

function run() {
    plainBlock();
    assignThroughBlock();
    assert(shadowParameter(5) === 5);
    assert(shadowParameter(0 - 5) === 0 - 5);
    assert(shadowInLoopBody(4) === 60);
    loopBodyShadowsOuter();
    assert(shadowInBothBranches(true) === 0);
    assert(shadowInBothBranches(false) === 0);
}

run();
