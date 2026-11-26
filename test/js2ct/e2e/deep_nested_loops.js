// Nested while loops, 300 x 400 = 120,000 inner iterations in total: the
// inner loop is re-entered 300 times, so both the per-loop merging and the
// hand-over of live variables between the two loops are exercised. The
// expected sums are worked out by hand next to each assert.
function sumPairs(rows, cols) {
    let r = 0;
    let total = 0;
    while (r < rows) {
        let c = 0;
        while (c < cols) {
            total = total + r + c;
            c = c + 1;
        }
        r = r + 1;
    }
    return total;
}

function countCells(rows, cols) {
    let r = 0;
    let cells = 0;
    while (r < rows) {
        let c = 0;
        while (c < cols) {
            cells = cells + 1;
            c = c + 1;
        }
        r = r + 1;
    }
    return cells;
}

function run() {
    // 3 x 4: sum over r<3, c<4 of (r + c) = 4*(0+1+2) + 3*(0+1+2+3) = 30
    assert(sumPairs(3, 4) === 30);
    assert(countCells(3, 4) === 12);
    assert(countCells(0, 9) === 0);
    assert(countCells(9, 0) === 0);

    // 300 x 400: 400 * (0+...+299) + 300 * (0+...+399) = 400*44850 + 300*79800
    assert(sumPairs(300, 400) === 41880000);
    assert(countCells(300, 400) === 120000);
}

run();
