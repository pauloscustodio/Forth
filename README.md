ANS Forth interpreter in C
==========================

This is the restart of the implementation in C instead of C++, with the following goals:
- use C instead of C++ for simplicity;
- keep the interpreter execution model explicit and centralized; Forth control
  flow must not depend on recursive C calls;
- focus on script runner instead of interactive usage; no need for 
  complicated buffer handling for printing "ok" conditionally;
- solve the problem of recursion: in the C++ implementation, each
  call of QUIT, INTERPRET, EVALUATE calls a new C function and enters
  a new stack frame that is never exited. Change the runner to be always
  the top level function and use continuations instead of recursive calls;
- use C structures when possible instead of structures in the Forth
  VM address space, except when mandated by the ANS standard;
- organize tests per ANS wordset;
- pass all the John Hayes test suite.
- Make it simple. Always.

# Notes

In non-interactive mode, QUIT terminates script execution rather than switching to interactive input.

.S outputs the values in decimal, independently of BASE.

# Implemented WORDS
```
BLOCK:
    EVALUATE
  Missing:
    BLK BLOCK BUFFER FLUSH LOAD SAVE-BUFFERS UPDATE

BLOCK EXT:
    REFILL \
  Missing:
    EMPTY-BUFFERS LIST SCR THRU

CORE:
    ! # #> #S ' ( * */ */MOD + +! +LOOP , - . / /MOD 0< 0= 1+ 1- 2! 2* 2/
    2@ 2DROP 2DUP 2OVER 2SWAP : ; < <# = > >BODY >IN >NUMBER >R ?DUP @
    ABORT ABORT" ABS ACCEPT ALIGN ALIGNED ALLOT AND BASE BEGIN BL C! C, C@
    CELL+ CELLS CHAR CHAR+ CHARS CONSTANT COUNT CR CREATE DECIMAL DEPTH DO
    DOES> DROP DUP ELSE EMIT EVALUATE EXECUTE EXIT FILL FIND FM/MOD HERE
    HOLD I IF IMMEDIATE INVERT J LEAVE LITERAL LOOP LSHIFT M* MAX MIN MOD
    MOVE NEGATE OR OVER POSTPONE QUIT R> R@ RECURSE REPEAT ROT RSHIFT S"
    S>D SIGN SM/REM SOURCE SPACE SPACES STATE SWAP THEN TYPE U. U< UM*
    UM/MOD UNLOOP UNTIL VARIABLE WHILE WORD XOR [ ['] [CHAR] ]
  Missing:
    ." ENVIRONMENT? KEY

CORE EXT:
    .R 0<> 0> 2>R 2R> 2R@ :NONAME <> ?DO ACTION-OF AGAIN BUFFER: CASE
    COMPILE, DEFER DEFER! DEFER@ ENDCASE ENDOF ERASE FALSE HEX HOLDS IS
    MARKER NIP OF PAD PARSE PARSE-NAME PICK REFILL RESTORE-INPUT ROLL
    SAVE-INPUT SOURCE-ID TO TRUE TUCK U.R U> UNUSED VALUE WITHIN [COMPILE]
    \
  Missing:
    .( C" S\"

DOUBLE:
    2CONSTANT 2LITERAL 2VARIABLE D. D.R DABS M*/ M+
  Missing:
    D+ D- D0< D0= D2* D2/ D< D= D>S DMAX DMIN DNEGATE

DOUBLE EXT:
    2ROT 2VALUE
  Missing:
    DU<

EXCEPTION:
  Missing:
    CATCH THROW

EXCEPTION EXT:
    ABORT ABORT"

FACILITY:
  Missing:
    AT-XY KEY? PAGE

FACILITY EXT:
  Missing:
    +FIELD BEGIN-STRUCTURE CFIELD: EKEY EKEY>CHAR EKEY>FKEY EKEY? EMIT?
    END-STRUCTURE FIELD: K-ALT-MASK K-CTRL-MASK K-DELETE K-DOWN K-END K-F1
    K-F10 K-F11 K-F12 K-F2 K-F3 K-F4 K-F5 K-F6 K-F7 K-F8 K-F9 K-HOME
    K-INSERT K-LEFT K-NEXT K-PRIOR K-RIGHT K-SHIFT-MASK K-UP MS TIME&DATE

FILE:
    ( S" SOURCE-ID
  Missing:
    BIN CLOSE-FILE CREATE-FILE DELETE-FILE FILE-POSITION FILE-SIZE
    INCLUDE-FILE INCLUDED OPEN-FILE R/O R/W READ-FILE READ-LINE
    REPOSITION-FILE RESIZE-FILE W/O WRITE-FILE WRITE-LINE

FILE EXT:
    REFILL
  Missing:
    FILE-STATUS FLUSH-FILE INCLUDE RENAME-FILE REQUIRE REQUIRED S\"

FLOATING:
    >FLOAT F! F@ FCONSTANT FLITERAL FVARIABLE
  Missing:
    D>F F* F+ F- F/ F0< F0= F< F>D FALIGN FALIGNED FDEPTH FDROP FDUP FLOAT+
    FLOATS FLOOR FMAX FMIN FNEGATE FOVER FROT FROUND FSWAP REPRESENT

FLOATING EXT:
    FVALUE
  Missing:
    DF! DF@ DFALIGN DFALIGNED DFFIELD: DFLOAT+ DFLOATS F** F. F>S FABS
    FACOS FACOSH FALOG FASIN FASINH FATAN FATAN2 FATANH FCOS FCOSH FE. FEXP
    FEXPM1 FFIELD: FLN FLNP1 FLOG FS. FSIN FSINCOS FSINH FSQRT FTAN FTANH
    FTRUNC F~ PRECISION S>F SET-PRECISION SF! SF@ SFALIGN SFALIGNED
    SFFIELD: SFLOAT+ SFLOATS

LOCAL:
  Missing:
    (LOCAL)

LOCAL EXT:
  Missing:
    LOCALS| {:

MEMORY:
  Missing:
    ALLOCATE FREE RESIZE

SEARCH:
    FIND
  Missing:
    DEFINITIONS FORTH-WORDLIST GET-CURRENT GET-ORDER SEARCH-WORDLIST
    SET-CURRENT SET-ORDER WORDLIST

SEARCH EXT:
  Missing:
    ALSO FORTH ONLY ORDER PREVIOUS

STRING:
  Missing:
    -TRAILING /STRING BLANK CMOVE CMOVE> COMPARE SEARCH SLITERAL

STRING EXT:
  Missing:
    REPLACES SUBSTITUTE UNESCAPE

TOOLS:
    .S ? WORDS
  Missing:
    DUMP SEE

TOOLS EXT:
    AHEAD BYE STATE
  Missing:
    ;CODE ASSEMBLER CODE CS-PICK CS-ROLL EDITOR FORGET N>R NAME>COMPILE
    NAME>INTERPRET NAME>STRING NR> SYNONYM TRAVERSE-WORDLIST [DEFINED]
    [ELSE] [IF] [THEN] [UNDEFINED]

XCHAR:
  Missing:
    X-SIZE XC!+ XC!+? XC, XC-SIZE XC@+ XCHAR+ XEMIT XKEY XKEY?

XCHAR EXT:
    CHAR PARSE [CHAR]
  Missing:
    +X/STRING -TRAILING-GARBAGE EKEY>XCHAR X-WIDTH XC-WIDTH XCHAR- XHOLD
    X\STRING-

NOT STANDARD:
    #! #IN #TIB (QUIT_NEXT) -2ROT -ROT .FS .RS 0<= 0>= <= >= CONVERT DPL
    EXPECT LATEST NUMBER NUMBER? PARSE-WORD QUERY RDROP SPAN TIB TRACE U<=
    U>=
```

# Documentation of not standard words

## #IN
( -- a-addr )

Returns the address of a cell containing the number of characters in the current input buffer.

## 0<=
( n -- flag )

flag is true if and only if n is less or equal to zero.

## 0>=
( n -- flag )

flag is true if and only if n is greater or equal to zero.

## <=
( n1 n2 -- flag )

flag is true if and only if n1 is less or equal to n2.

## >=
( n1 n2 -- flag )

flag is true if and only if n1 is greater or equal to n2.

## U<=
( u1 u2 -- flag )

flag is true if and only if u1 is less or equal than u2.

## U>=
( u1 u2 -- flag )

flag is true if and only if u1 is greater or equal than u2.

## -ROT
( x1 x2 x3 -- x3 x1 x2 )

Rotate the top three stack entries bringing cell x3 to the bottom
of the stack, the opposite of ROT.

## -2ROT
( x1 x2 x3 x4 x5 x6 -- x5 x6 x1 x2 x3 x4 )

Rotate the top three cell pairs on the stack bringing cell pair x5 x6 to the 
bottom of the stack, the opposite of 2ROT.

## RDROP
(R: x -- )

Eliminate the top item of the return stack.

## .RS
( -- )

Copy and display the values currently on the return stack. The format of the display is implementation-dependent.

## #!
( - )

Same as \\. Ignore the text up to the end of the line, immediate word i.e. 
works both in interpret and compile mode.

