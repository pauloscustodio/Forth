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
