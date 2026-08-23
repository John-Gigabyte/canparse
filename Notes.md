# My notes on this project.

1. `canp_frame.dlc` is a `uint8_t`, not an `int`. Why does the width matter here
   in a way it would not for a purely internal struct?

   - Specifying `canp_frame.dlc` as `uint8_t` instead of `int` removes a number of liabilities/potential issues:
        1. `int` is *at least* 16 or 32 bits. `uint8_t` guarantees that it will be 1 byte exactly. This keeps consistentcy across compilers and targets and even languages (via FFI for example.)

        2. Sets a constraint. `dlc` can only be 0-64 and `uint8_t` is the small standard type that can comfortably hold that amount.

        3. Storage. Applications can queue thousands of CAN frames, and 1 byte vs 4 bytes multiplied across every frame prevents waste.

2. There are two `_reserved` byte arrays. Delete them mentally — what would `sizeof(canp_frame)` become, and why is "whatever the compiler picks" a problem when C# and Python each independently declare their own mirror? 
    
    - The size should remain the same. The compiler will insert 2 bytes of implicit padding. But this becomes a problem because a problem as the padding has to be derived in 3 places: The C compiler's ABI, the .Net runtime engine, and the CPython ctypes layout engine. If one of them does not behave the same as the others, the structs will be out of sync and not throw any errors.

3. Every function returns `int` and writes its result through an out-parameter. Name two things this buys you at a language boundary that returning a struct by value would not.

4. `canp_signal.endianness` is a `uint8_t`, not the `canp_endianness` enum, even though the enum exists. Why?


5. Nothing in this library calls `malloc`. What boundary problem does that avoid entirely?
