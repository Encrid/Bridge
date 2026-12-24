# src/bridge/bridge_claim.c

`BRIDGE_CLAIM(x)` states what the source proves and does not test, at the place that needs it.
In a test build, a claim that is false ends the program at once.
So each run of a test build looks at each claim that it reaches.

## The conditions

1. Outside `BRIDGE_TEST_BUILD`, the preprocessor drops `x`, and this file holds no function. So the build that ships has no trace of a claim.
2. Only a cut makes a claim false. The false row of the claim selects that cut, and states a crash: `docs/intern/bridge/bridge_cut.c.md`.
3. `bridge_claim` takes what it calls from the table `ENDS`. A condition would have a side that no true row reaches, and `test --branches` would list it.

## Functions

| Function | Result |
| --- | --- |
| `pass` | Does nothing, for a claim that holds. |
| `bridge_claim` | Ends the program if the claim does not hold. |
