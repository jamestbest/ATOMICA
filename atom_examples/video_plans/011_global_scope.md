Continuing to develop the IR

To make it somewhat interesting I think we should develop the scope checking algorithm
or the defer algorithm (requires more setup?)

explain a bit on rvalue not using load
 - could have a step later to cut out ir code patterns e.g. FIELD then LOAD into FIELD_LOAD etc. 
    don't currently have a great way to do random delete in array

I think there is a structural question at this point, should we write structs for every AST node
 and helper functions to populate the values 
This would make future development easier I think, and less prone to errors
I don't want to get too hyper-optimisation focused, i.e. they are technically unnecessary

Linking
I think there might be two types of links for variable usage, local and global
e.g.

x :: 1
main :: (): void {
    y :: 2
    z :: x + y
}

%10= ALLOC_LOCAL        //          // data is the declaration ast node
%11= LIT 2              // y        // data is the literal
%12= STORE %10 %11      //          // data is the ref dst and ref src

%13= LOAD_GLOB "x"      // x        // data is a tls id & reference
%13= ADD %13 %10        // x + y    // data is the operand references

a small language thought
In the old version of the language there was an explicit implicit casting version
x :: f8 = 1 + 2
as opposed to 
x : f8 = (1 + 2) as f8

The former would cast the arguments to the type, 
The syntax is obviously not valid anymore

but the idea seems useful
it exists in jai as xx
x: f8= xx 1 + 2
x= xx 1 + 2
I don't love this

however I haven't come up with anything better
I though about using as in the type
x: as f8= 1 + 2
but this only works on declarations, not reassignments
x as = 1 + 2 (bad)

Something to think on
