# src/storage/storage_matched.c

This file finds the live tables that the terms of a system match.

## A match aside

A parked system has no record of terms, since a new instance can need each record: `docs/intern/abi/abi_alloc.c.md`, *A parked system*.
But its module still reads by it in its `shutdown`.
So storage keeps 1 record that no system takes. A publish of the module matches the terms of each parked system in it, 1 after the other, and copies the result at once.
The cost is a walk of the tables for each such system, 1 time for each instance that ends beside its new one.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| A second record for each system | It takes 8 bytes for each table and each of `[budget] systems`, for the time of a reload alone. | A reload needs the list of a parked system more than 1 time. |

An observer reads no table, so it has no match aside. Each caller walks `systems` of a module, and its observers are in another list.

## Functions

| Function | Result |
| --- | --- |
| `match_tables` | Lists each live table that a record of terms reads, and counts those that hold a row. |
| `storage_match_aside` | The record of a system. For a parked one, the spare record with its terms, which the next call overwrites. |
| `storage_add_system` | Takes the terms of a system, with the tables that they match. |
