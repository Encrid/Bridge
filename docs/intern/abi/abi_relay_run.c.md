# src/abi/abi_relay_run.c

This file records what a type laid out again keeps and what it loses.
It records each run of bytes carried over, and each loss: one that the reload accepts, or one that the refusal says.

## A run

A run says that `len` bytes at `from` of the old value are the bytes at `to` of the new value.
The runs of a type are a list of `storage_run_t`, which storage reads when it writes the rows again.
The size of one element of a field is what its kind says, or the size of the declared type that it names. A list field is one element: its head and its room in the row.
If there is no memory for a run, the relay is marked `short_of`, and refused when it is done.

## A loss stated by name

A reload that would drop values is refused until it states the loss.
The first try is refused, and the refusal names every field that would go, and how many rows hold the type.
A reload that states the loss carries the rows over, and `src/reload/reload_rows.c` says each loss in a record, with its rows.
A change that drops nothing needs no statement: a field added, fields in another order, an array made longer.

The configuration of the module states the losses: `losses`, with `loss_count` of them, or `BRIDGE_NONE` for none.
A loss is named by the component and the field, for example `game:Position.z`, and one level down `game:Body.at.z`.
The end of an array made shorter is named as its field is.
For a toggle that the component leaves, the loss of which rows were off is the name of the component alone.

A loss is a list of names, and not a yes or a no, because the rule is for a rename.
A field renamed is a field removed and a field added, and a yes would let a rename drop values with no word.
Bridge does not drop data on its own account in a reload.
A field that the new struct does not have was removed by whoever edited the struct, and the record tells what went.

A loss counts only if a row holds the type.
`abi_accepts` records each accepted loss that the reload makes, in `loss_rows`: its type, and the rows plus one.
A loss that no row makes yet is in `lost` too, because the `shutdown` of the old instance can still give the type a row.
`src/module/module_start.c` refuses a loss that is accepted and not made, so that a list does not stay from one reload to the next.
`abi_say_lost` writes each loss that is not accepted into `lost`, until `lost` is full.

Each item of an array of structs loses the same field, so a name that `lost` holds is not written again. Else the names of 1 array could fill `lost`, and a caller that states each of them would accept a loss 2 times.
`lost_len` grows by what `snprintf` wrote, never by what it would have written, so a cut text is not read past its end.

## Functions

| Function | Result |
| --- | --- |
| `abi_accepts` | Whether the reload accepts the loss named `name`. If it does, records the type and its rows in `loss_rows`. |
| `abi_forget_runs` | Frees the runs and the text of the losses of a type. |
| `abi_add_run` | Records a run of bytes carried over, or marks the relay short of memory. |
| `is_said` | Whether `lost` holds a name, up to its last quote. Each name begins with the type and its colon, which no field has, so each hit starts at a first quote. |
| `abi_say_lost` | Records by name what has no place in what the type becomes, unless the reload accepts the loss. |
