Last time worked on the global scope adding / checking for redeclared identifiers in the global scope

Today is going to be local scope checking
The main question is what kind of data structure to use
need to add by unique key ident,level
need to remove by level
need to lookup by ident going down levels

could be an array sorted over ident,level e.g.
"a",1 -> data
"a",2 -> data
"b",1 -> data
"c",1 -> data

or by level, ident
1,"a" -> data
1,"b" -> data
1,"c" -> data
2,"a" -> data

or by ident with more data
"a" -> data 1, data 2
"b" -> data 1
"c" -> data 1

There is something to the fact that shadowing is not that common
so most can be 
ident -> data
x -> int decl
{
  x : i4 : 1
  {
     x : string
  }
}
Then when we remove a scope this might be replaced
so store all of these in an array?
e.g.
"a" -> data
"b" -> data
"c" -> data

overwritten: [("a", data)]
scope 1 (on stack): overwrite count = 0
scope 2 (on stack): overwrite count = 1

how to track what needs to be removed when scope cleans?
 data could contain scope id? 

Before this
 - string interning
lots of this requires comparisons between strings
so convert them into ids instead
part of this was started with the lex_get_string and lex_get_ident
The interner's data structure should deal with this instead

we'd need a hash map! I haven't made one before so should be fun

0 1 2 .. 100
[none, none, none, ..., none]
[dataA, dataC, dataB, ..., none]  overwritten: []
[none, dataC, dataB, ..., none] overwritten: []

decls: [0,1,2]

If the strings are interned then we can solve the removing on scope clean with just an 
 array of the declarations and then like the overwritten having a count
e.g.
0 2 1 0 - interned string ids representing "a" "b" "c"
scope 1 (on stack): count = 3
scope 2 (on stack): count = 1
The scope information is just an array where the string id indexes
"a" -> dataA
"b" -> dataB
"c" -> dataC

goes to

[dataA, dataC, dataB]

misc
 - add logger commit to global scope printing

The plan
 -X- implement hashing function for strings
 -X- implement hash set (for string interning) ident -> id, id -> offset -> ident
   -X- "a\0b\0my_func\0main\0"
   -X- [0, 2, 4, 12]
 -X- setup the parser(?) to intern strings and replace them (can't be lexer, tokens hold position) Token: type, offset
 - setup scope data structures
 - implement local scope checking
   - declarations & usages with errors for redecls in same scope, and warning for shadowing
 - sts2
