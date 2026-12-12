# src/bridge/bridge_match.c

This file answers `bridge_match`: it checks a query of the host, and storage walks it.
`docs/extern/bridge.h.md`, *Matching a query*, tells what a host gets. The decision is `docs/decisions/host_query.md`.

## The claim

The function claims the world as each read does: `docs/intern/bridge/bridge_read.c.md`, *The claim*.
A call that does not own the world gets -1, and writes no record.

## The checks

`check_query` refuses a query before storage reads any term, so storage meets only terms that it can walk.

1. The query has terms, and their count is 1 to `max_terms`.
2. Each term names a type of the list, with an operator that a match takes.
3. A singleton or a direct-indexed type is stated optional, and a member of a group is no sparse set.
4. Each group of `BRIDGE_OR` has two members at least.

A refusal writes `no query matches:` and its reason, and the function gives -1.

## Constants

| Constant | Value |
| --- | --- |
| `TAKEN` | Whether a match takes each item of `enum bridge_oper`, for each value of its byte: `BRIDGE_AND`, `BRIDGE_NOT`, `BRIDGE_OPTIONAL` and `BRIDGE_OR`. It is `static`, as no other file reads it. |

## Functions

| Function | Result |
| --- | --- |
| `check_type` | Refuses a term whose type is past the list. 1 with a refusal. |
| `check_term` | Refuses a term whose operator or storage layout a match does not take. 1 with a refusal. |
| `check_groups` | Refuses a group of `BRIDGE_OR` of one member. 1 with a refusal. |
| `check_query` | Refuses a query with no term, more terms than `max_terms`, or a term that the checks above refuse. 1 with a refusal. |
| `bridge_match` | Claims the world, checks the query, and calls `storage_match`. -1 when it cannot claim the world or refuses. |
