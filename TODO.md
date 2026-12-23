# My practical minimum

Putting this together, I would use the following set as a starting point.

Stack operations

DUP
DROP
SWAP
OVER
ROT
>R
R>
R@

Arithmetic and logic

+
-
*
/MOD
AND
OR
INVERT
LSHIFT
RSHIFT
=
<
U<

Memory

@
!
C@
C!
Dictionary/compiler

HERE
ALLOT
FIND
CREATE
COMPILE,
STATE

Input/output

KEY
EMIT

That gives 38 operations, counting DOCOL and internal runtime operations.

It is a useful foundation, but not a complete minimal implementation of the ANS Forth CORE word set.

In particular, you still need to account for:

Double-cell arithmetic and division.
DO, ?DO, LOOP, +LOOP, I, J, and UNLOOP.
DOES> runtime behavior.
CATCH and THROW.
Source input management and parsing.
Number conversion.
POSTPONE and compilation semantics.
Dictionary headers and word-list management.
Some can be implemented in high-level Forth; others benefit from dedicated internal runtime primitives.
