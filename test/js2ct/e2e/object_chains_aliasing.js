// Objects: field chains (a.b.c), objects inside objects and arrays, objects
// are references (aliases and arguments see each other's writes), dynamic
// keys, missing fields. Multi-level assignment targets (a.b.c = v) are not
// supported, so nested writes go through an intermediate variable.
function makeNode(value, next) {
    let n = {};
    n.value = value;
    n.next = next;
    return n;
}

function sumList(node) {
    let total = 0;
    while (node !== undefined) {
        total = total + node.value;
        node = node.next;
    }
    return total;
}

function bump(o) {
    o.n = o.n + 1;
}

function reset(o) {
    o.n = 0;
    return o;
}

function run() {
    // field chain reads
    let o = { a: { b: { c: 7 } } };
    assert(o.a.b.c === 7);
    let inner = o.a.b;
    assert(inner.c === 7);

    // writing through an intermediate variable reaches the original object
    inner.c = 8;
    assert(o.a.b.c === 8);

    // a linked list of three nodes, 1 -> 2 -> 3
    let list = makeNode(1, makeNode(2, makeNode(3, undefined)));
    assert(list.value === 1);
    assert(list.next.value === 2);
    assert(list.next.next.value === 3);
    assert(list.next.next.next === undefined);
    assert(sumList(list) === 6);

    // aliases share one object
    let p = { v: 1 };
    let q = p;
    q.v = 2;
    assert(p.v === 2);
    let other = { v: 2 };
    assert((p === q) === true);
    assert((p === other) === false);

    // arguments are references too
    let counter = { n: 0 };
    bump(counter);
    bump(counter);
    assert(counter.n === 2);
    assert(reset(counter).n === 0);
    assert(counter.n === 0);

    // objects and arrays inside each other
    let box = { items: [10, 20, 30], label: "box" };
    assert(box.items[1] === 20);
    assert(box.items.length === 3);
    let items = box.items;
    items[3] = 40;
    assert(box.items.length === 4);
    let rows = [{ x: 1 }, { x: 2 }];
    assert(rows[1].x === 2);
    let second = rows[1];
    second.x = 5;
    assert(rows[1].x === 5);

    // dynamic keys: the same property by name and by variable
    let d = {};
    let key = "k";
    d[key] = 3;
    assert(d.k === 3);
    assert(d["k"] === 3);
    d[key + "2"] = 4;
    assert(d.k2 === 4);

    // missing fields read as undefined, at any depth that exists
    assert(d.nothing === undefined);
    assert(o.a.nothing === undefined);
}

run();
