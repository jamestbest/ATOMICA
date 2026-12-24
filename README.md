# ATOMICA
ATOMICA is a compiler for the ATOM language, written in C (again)

#### Table of contents
<!-- TOC -->
* [Overview](#overview)
* [Main features](#main-features)
* [Implementation features](#implementation-features)
<!-- TOC -->

## Overview
The language takes inspiration from C, JAI, RUST, ODIN, and others. The development is being recorded and uploaded as videos to my yt, mainly
as proof for when I apply to jobs that I'm writing the stuff on my github, but also as a fun side project.

## Main features
Each of the main features is documented in [atom examples](atom_examples/)

A small summary for each is shown below


### decls
Declarations follow JAI's format  
```c++
<ident>: <type>   
x: i4
y: string
z: >i4
```
Declarations can have *runtime* expression values
```c++
<ident>: <type>= <expr>
x: i4= 1
y: string= "Hello world"
z: >i4= >x
```
Declarations can also have *compiletime* expression values  
These are analogous to #DEFINE in C and are compiletime constants
```c++
<ident>: <type>: <expr>
x: i4: 1
y: string: "Hello world"
```
Declarations can also infer the type, by omitting it. This requires a value expression, either runtime or compiletime  
```c++
<ident>= <expr>
x:= 1
y:= "Hello world"
z:= >x
```
```c++
<ident>: <expr>
x :: 1
y :: "Hello world"
```
### types
#### Numeric types
In ATOM the numeric types follow their mathsy group names, followed by the number of bytes  

```
| name | group | bytes | c equivalent |
  i4    Integer    4      int
  i1    Integer    1      signed char
  n8    Natural    8      unsigned long long
  r4    Real       4      float
  q8    Rational   8      struct { int numerator; unsigned int denominator }
```

| bytes | i   | n   | r   | q   |
|-------|-----|-----|-----|-----|
| 1     | ✅   | ✅   | ❌   | ❌   |
| 2     | ✅   | ✅   | ❌   | ❌   |
| 4     | ✅   | ✅   | ✅   | ✅   |
| 8     | ✅   | ✅   | ✅   | ✅   |
| 10    | ❌   | ❌   | 🟨   | ❌   |
| 16    | ❌   | ❌   | ❌   | ✅   |

#### Strings
ATOM strings include a data pointer, and a size, being 16 bytes total. The current plan is for string literal and std library string functions to create strings where the data pointer is null terminated. However, this is just C interop. 
#### Arrays
There are three types of arrays in ATOM
##### Static
```x: []i4: [1,2,3]```
##### Dynamic
```c++
x: [..]i4= [1,2,3]
x += 4
```
#### Dynamic link
```c++
x: [*]i4= [1,2,3]
a: >i4 = >x[0]
x += 4
// a is still valid, in all states
```

### functions
functions are declared as named lambdas

#### Lambdas
```
(<args>): <return type> { <body> }
(argc: i4, argv: []string): i4 {}
```

So functions are compile time constant lambdas
```
main :: (argc: i4, argv: []string): i4 {}
```

### ifs
```
if (<expr>) {} 
if (<expr>) {} else {}

if (x) print("WOW") else print("NOT WOW")
```

### loops
There are two loop types; while and for  

In a previous version of the language parenthesis around expressions were optional, however with the addition of `?` and `!` as ambiguous infix/postfix operators they are now mandatory.

#### for
There are several sub-versions of the for loop
##### times
Times loops will run a certain number of times, unsurprisingly
```c++
for (<ident>) {}
for (<literal int>) {}
for (x) print("hello")
for (10) print("Wow")
```
##### for each
For each loops iterate an array. The index can be added by using `with <ident>`
```c++
for (<ident>: <array>) {}
for (x: xs) print("%", x)
for (x: [1,2,3]) print("WOW")
```
```c++
for (<ident>: <array> with <ident>) {}
for (x: xs with idx) print("%: %", idx, x)
```

##### c-for
```c++
for (<init> to <cond> do <expr>) {}
for (i:= 0 to i < 10 do i++) print("Wow")
```

#### while
Both the while and do-while exist
```c++
while (<expr>) {}
while (i < x) print("WOW")
```
```c++
do {
    
} while (<expr>)
do print("WOW") while (i < x)
```

### switch
Switch exists in a different form than below, however it is extremely similar and will be expanded in a later section  
By default there is no case fall through, and the `fall` keyword has to be used explicitly to fall through.  
`case _` is used as the default case.  
Switches also require exhaustive matching
```c++
switch (x) {
    case 0: print("WOW")
    case 1: print("NOT WOW")
    case 2: fall
    case 3: print("WOW AGAIN"); fall
    case _: print("How bizzare")
}
```

### stmts as expressions
Following other languages statements return values instead of void
```c++
x := if (x) 1 else 10
y := switch (x) {
    case 0: -1
    case 1: fall
    case 10: x * 2
    case _: 100
}
z := while (x) { x--; if (x == 5) break -1 }
// note: here y is a nullable as the break might not be hit.
// Nullables are discussed later
w := while (if (z && y) x else z) {
    x--
    z--
    y= !z
} // note: probably don't write code like this
```

### data
data is the unification of structs, unions, and enums. I'll mostly just show by example  
#### structs

<table>
  <tr>
    <th>C version</th>
    <th>ATOM version</th>
  </tr>
  <tr>
    <td>

```c++
typedef struct Position {
  int col_s, col_d;
  int line_s, line_d;
} Position;
```

</td>
    <td>

```c++
Position :: data {
  col_s, col_d: i4
  line_s, line_d: i4
}
```

</td>
  </tr>
</table>

#### enums
<table>
  <tr>
    <th>C version</th>
    <th>ATOM version</th>
  </tr>
  <tr>
    <td>

```c++
typedef enum State {
  STATE_ACTIVE= 0;
  STATE_RETRY= 1;
  STATE_WAITING= 2;

  STATE_FAILURE= -1;
} State;
```

</td>
    <td>

```c++
State :: data {
  ACTIVE= 0
  RETRY= 1
  WAITING= 2
    
  FAILURE= -1
}
```

</td>
  </tr>
</table>

#### unions
<table>
  <tr>
    <th>C version</th>
    <th>ATOM version</th>
  </tr>
  <tr>
    <td>

```c++
typedef enum MyTaggedUnionType {
    MTUT_INT,
    MTUT_FLOAT,
    MTUT_MY_STRUCT
} MyTUType

typedef struct MyTaggedUnion {
    MyTUType type;
    union {
        int d_integer;
        float d_float;
        struct {
            int x;
            int y;
            int z;
        } d_struct;
    }
} MyTU
```

</td>
    <td>

```c++
MyTU :: data {
    INTEGER(i4)
    FLOAT(r4)
    STRUCT(x, y, z: i4)
}
```

</td>
  </tr>
</table>

#### combinations
Data should be thought of as a union (like rusts for example) with base data for the variants.  
By just using the base data you can create a struct  
By just using variants with set values you can create an enum  
By using variants with specified types you can create a union  
These can be combined as well, so that, for example, unions can have common data.  
<table>
  <tr>
    <th>C version</th>
    <th>ATOM version</th>
  </tr>
  <tr>
    <td>

```c++
typedef enum Tag {
    TAG_IDENT,
    TAG_INT,
    TAG_NAT,
    TAG_REAL,
    TAG_TYPE,
    TAG_INDEX
};

typedef struct Token {
    Position pos;
    Tag tag;

    union {
        char* ident;
        long lit_int;
        unsigned long lit_natural;
        struct {
            double value;
            unsigned int precision;
        } lit_real;
        Type type;
        unsigned int index;
    } data;
} Token
```

</td>
    <td>

```c++
Token :: data {
    pos: Position

    Ident(string)
    LitInt(i8)
    LitNatural(n8)
    LitReal(value: r8, precision: n4)
    LitType(Type)
    Index(n4)
}
```

</td>
  </tr>
</table>

Shared data must be declared before variants, and all variants must have access to it.  
One of the benefits of this is that when you have an object of type Token you don't need to map against the variants you can just access position, which would not be the same if the shared data was stored in each of the variant declarations  
```
t: Token= consume()
print_position(t.pos)
```

### ptrs
Pointer syntax uses `>` in the type declaration and to get a pointer to something  
```c++
x: i4= 100
y: >i4= >x
```
As shown above the pointer type modifier is to the left of the type, e.g. >i4 means a pointer to an i4. Unlike in C where it is to the right e.g. int*

Field access and dereference are both done through the dot operator `.`

```c++
x: i4= 100
y: >i4= >x
w: >>i4= >y

z: i4= y.
z: i4= w. // it can go through multiple levels of indirection
```
```c++
x: data { foo: i4; bar: i4 }= {1,2}
a: i4= x.foo
b:= x.bar
```
```c++
x: data { foo: i4; bar: i4 }= {1,2}
y:= >x
a:= y.foo
b:= y.bar
```

### defer
There are two variants of defer, the second, [error defer](#error-defer) is discussed later.  

```
defer <expr>
```

Defer runs the expression when the scope it was declared in ends in any way.

```c++
main :: (): i4 {
    defer print("WOW")
    x: i4 = input()
    if (x == 0) 
        // print("WOW")
        ret 0;

    while (x) {
        x -= input()
        defer print("%", x) // the value of x is not determined here
        x += 1
        if (x <= -10) 
            // print("%", x)
            // print("WOW")
            ret 1;
        // print("%", x)
    }
    // print("WOW")
    ret 0;
}
```

Defer is mainly used for resource management, e.g. closing a file

```c++
main :: (): i4 {
    f: >File= open("/etc/passwd", READ|WRITE)
    defer close(f)

    if (!write(f, "Hello world")) ret -1

    ...

    ret 0
}
```

### nullables
Nullables are builtin, but can be made with generics  
The nullable type modifier is `?` and is placed after the type  
```c++
x: i4?= null    -- i4 or null
y: i4?= 12      -- i4 or null
z: >?i4= null   -- pointer to i4 or null pointer
w: >?i4= >y     -- pointer to i4 or null pointer
```

There is no cost to nullable pointers, 0 is reserved. However, other types require additional data, so sizeof(T) != sizeof(T?)

As mentioned before while, do-while, and for all return nullables

### errors

### switch revisited

### error defer

### multi return

### resource management

### resource groups

### first element dot

### default and named args

### function overloading

### functions as args

### distinct types

### data oriented

### linking types and variables

### entry

### global static scope

### metaprogramming

### compiler directives

### allocators

### annotations

### testing

### build system

### c interop

### undefined

### goto

### var args


## Implementation features
One of the goals of the compiler is to be reasonably concurrent. 

Below are the blocks/jobs a single thread can work on 
 - Lexing of an entire file
 - Splitting into Top Level Statements(*)
 - Parsing of a TLS
 - IR code generation of a TLS
   - Local scope checking within a TLS
   - Global scope checking requires global lock

* Due to #insert a top level statement may parse into multiple top level statements
