# ct2qjs: Cthulhu to QuickJS bytecode

`ct2qjs` reads a program in the JavaScript dialect of Cthulhu (a `.ct` file) and
writes a QuickJS bytecode file, which `bcrun` loads and runs. This document
describes the input language, the stages of the compiler, and its limits.

```bash
./build/ct2qjs test/ct2qjs/demo/fib.ct -p src/cthu_core/js_dial -o fib.qbc
```

`-p` names the directory with `prelude.ct` (types and signatures) and
`builtins.ct` (the structures `jsvalue`, `num`, `jsbool`). Both are read before
the input file. Without `-o` the output is `a.qbc`.

## The input language

```
; a comment
string "length"                     ; constant 0 of the string pool

structure main
(
    double = λ x → out
    (
        jsvalue dup x → a b
        jsvalue add a b → out
    )

    run = λ
    (
        jsvalue cons_21 → n
        main double → f
        f_j_j call f n → r
        jsvalue cons_42 → expected
        jsvalue eq? r expected → ok
        jsvalue assert ok
    )
)
```

- A **structure** holds functions (`name = λ inputs → outputs`) and builtin bindings
  (`add = qjs_val_add`). A name can be defined only once in a structure.
- An **instruction** is `structure operation inputs → outputs`. `->` can be used for `→`.
- Execution starts in `main::run`, or in `__toplevel__::run`, which `js2ct` generates.
- `structure function → f` with no inputs gives a reference to a function.
- A **signature** in `prelude.ct` declares how many inputs and outputs an operation has.
  Every use of a builtin operation is checked against it.

### Names are linear

Reading a name consumes it. Using a value twice needs `dup`; using a consumed or
undefined name is an error (`slot alloc underflow for name`). The same name can be
written again afterwards. A value that is never consumed is accepted.

### Constants

| Instruction | Value |
|---|---|
| `cons_42`, `cons_1.5`, `cons_3000000000` | a number |
| `cons_true`, `cons_false`, `cons_undef` | `true`, `false`, `undefined` |
| `cons_str_0` | entry 0 of the string pool, in order of the `string "..."` lines |
| `cons_obj`, `cons_arr` | a new empty object or array |

A number is written as digits, optionally followed by a point and more digits. For a
negative number, apply `neg` to a positive one. Strings are UTF-8 and have no escape
sequences, so a string cannot contain `"`.

## Operations of `jsvalue`

| Operation | Inputs → outputs | QuickJS opcodes | Meaning |
|---|---|---|---|
| `dup` | 1 → 2 | `dup` | two references to one value; objects are not cloned |
| `move`, `copy` | 1 → 1 | `get_loc`, `put_loc` | pass a value on |
| `drop` | 1 → 0 | none | consume a value |
| `add` `sub` `mul` `div` `rem` | 2 → 1 | `add` `sub` `mul` `div` `mod` | `+ - * / %` |
| `neg` | 1 → 1 | `neg` | unary `-` |
| `eq?` `ne?` | 2 → 1 | `eq` `neq` | `==`, `!=` |
| `seq?` `sne?` | 2 → 1 | `strict_eq` `strict_neq` | `===`, `!==` |
| `lt?` `le?` `gt?` `ge?` | 2 → 1 | `lt` `lte` `gt` `gte` | `< <= > >=` |
| `band` `bor` `bxor` | 2 → 1 | `and` `or` `xor` | `& \| ^` |
| `bnot` | 1 → 1 | `not` | `~` |
| `shl` `shr` | 2 → 1 | `shl` `sar` | `<<`, `>>` |
| `not` | 1 → 1 | `lnot` | `!` |
| `get` | 2 → 1 | `get_array_el` | `object[key]` |
| `set` | 3 → 1 | `put_array_el` | `object[key] = value`; gives the object back |
| `push` | 2 → 1 | `put_array_el` | append to an array; gives the array back |
| `pop` | 1 → 2 | `get_array_el`, `put_field` | last element and the array; `undefined` if empty |
| `num?` `bool?` `str?` `undef?` | 1 → 1 | `typeof` or `is_undefined` | type test; consumes the value |
| `bot` | 0 → 1 | `undefined` | the neutral element of `join` |
| `join` | 2 → 1 | `is_undefined` | the first input, or the second if the first is `undefined` |
| `assert` | 1 → 0 | `throw` | throw if the value is falsy |

`num` and `jsbool` offer a subset of these operations. At run time their values are
ordinary JavaScript values, so they share the code of `jsvalue`.

**Not supported**, rejected with an error: `top`, `tag_of`, `obj?`, `box`, `unbox`, and
plain `cons` without a value. The dialect does not define what they mean on QuickJS yet.

## Functions, conditions and loops

There are no jumps in the language. Control flow is choosing a function and calling it:

```
f_j_j opt  c1 then       → alt1     ; `then` if c1 is true, otherwise undefined
f_j_j opt  c2 else       → alt2     ; c2 is the negation of c1
f_j_j join alt1 alt2 frame → next   ; whichever of the two is defined
f_j_j call next x        → out
```

A loop is a function that chooses between its body and its exit; the body ends by calling
the loop again. `join` in a function structure takes a third input, the *frame*, which
describes how to combine both alternatives. Since exactly one of them is defined at run
time, `ct2qjs` ignores the frame. If both are undefined, the program throws.

The structure names `f_j_j`, `f_j2_j`, … only document the shape (two inputs, one
result). `call` and `opt` are recognised by the name of the operation, `join` also by a
structure name starting with `f`.

A call has exactly one result, and a function returns its first output. `js2ct` returns
more values by packing them into an array.

## Stages

| Stage | Source | What it does |
|---|---|---|
| Lexer | `src/ct2qjs/frontend/lexer.cpp` | UTF-8 text to tokens |
| Reader | `src/ct2qjs/frontend/reader.cpp` | recursive descent parser; fills the symbol table |
| Resolution | `src/ct2qjs/ir/ir.hpp`, `classify` | each instruction becomes a builtin, function reference, `call`, `opt` or `join`; operand counts are checked |
| Loop detection | `ir.hpp`, `find_trampolines` | finds tail calls that can become jumps |
| Slot allocation | `ir.hpp`, `alloc_slots` | names become local variables; slots of consumed values are reused |
| Code generation | `src/ct2qjs/codegen/` | instructions become QuickJS opcodes |
| Bytecode writer | `src/bytecode/program.hpp` | the binary format: atoms, functions, constant pools |

Every Cthulhu function becomes one QuickJS function. A generated `__toplevel__` function
creates a closure for each, and the others reach them as captured variables.
An instruction loads its inputs from local slots, runs, and stores its outputs, so the
QuickJS stack is empty between instructions.

Whole numbers up to 2147483647 are stored in the instruction (`push_i32`). Other numbers
go to the constant pool of their function as doubles (`push_const`).

## Tail calls

QuickJS uses native stack for every call, so a loop written as recursion would overflow
after about a hundred iterations. `ct2qjs` therefore compiles this shape into one function
with a jump:

- a function ends by choosing between two functions with `opt`/`join`/`call`,
- exactly one of the two ends by calling the first function again,
- with the same number of arguments, and
- nothing else refers to that function.

All loops from `js2ct` have this shape, and so does recursion with one tail call.

| Program | Result |
|---|---|
| loop, 1,000,000 iterations | runs |
| recursion with one tail call, depth 1,000,000 | runs |
| recursion with two different tail calls | stack overflow at a depth of about 100 |
| mutual recursion | stack overflow at a depth of about 100 |
| recursion that is not a tail call, such as `n * fact(n - 1)` | stack overflow at a depth of about 100 |

Measured with a release build of `bcrun` and its default stack size. The limit depends on
the size of the functions.

QuickJS's own `tail_call` opcode is not used, because it still uses native stack for each
call.

## Limits

- The bytecode format is specific to one QuickJS revision, pinned in `cmake/quickjs.cmake`.
  When changing it, compare `BC_VERSION`, the tags and `JS_WriteFunctionTag` in `quickjs.c`
  with `src/bytecode/program.hpp`.
- Types in signatures are not checked, only the number of inputs and outputs. It is also
  not checked that a structure defines everything its signatures declare.
- Error messages after parsing name the operation but not the line.
