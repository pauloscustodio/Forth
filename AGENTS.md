# Forth agent instructions

## Fixture-based word tests

For new Forth tests and when converting inline tests, use three files
per numbered case, sharing the same base name:

- `t/<wordset>/<word>.t`: Perl test driver.
- `t/<wordset>/input/<word>.fth`: assembler input.
- `t/<wordset>/expected/<word>.txt`: expected merged output.

Follow `t/core/dup.t` for the driver. Derive `$dir` and `$self` from `$0`,
invoke `forth $dir/input/$self.fth`, compare with
`$dir/expected/$self.txt`, then call `unlink_testfiles()` and `done_testing()`.
Use `capture_ok` for successful inputs and `capture_nok` for inputs expected to
fail; both check the exit status and compare the entire captured output.

Each test script testign one or more Forth words must have ```note "Test #S";```
for each of the words tested, so that the test harness detects which words were
 not tested.

Preserve all original scenarios and assertions when converting tests, including
aliases, expression ordering, diagnostics, and recovery after errors. Cases may
share a fixture when their behavior remains independently observable; keep
end-of-file and other state-sensitive cases separate. Remove the old inline
driver only after its coverage has been transferred.

Golden files must contain the complete output for the fixture, including paths,
line numbers, and diagnostics. Review captured output against the intended behavior 
rather than blindly accepting regressions as the new expectation.

Run the relevant numbered drivers from this directory. Clear `DEVELOPER` 
to avoid developer-mode side effects and interactive diff windows.
For example, in the MSYS shell when using the local Windows executable:

```sh
env -u DEVELOPER perl -S prove t/word_float_*.t
```
