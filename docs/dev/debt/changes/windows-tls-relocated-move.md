# relinker

## add Functional

- In Windows output, the conversion fails with `TLS rewrite would move or overwrite relocated bytes` when a relocation, or a slot that is bound at startup or written after the rewrite, lies in a guest FS access that the [TLS builder](../../../core/relinker/elfpatcher/src/windows/WindowsTlsBuilder.cpp) replaces with a jump, or in an instruction it moves into the stub after an access shorter than the jump, such as a `movabs` immediate with an `R_X86_64_RELATIVE` text relocation. Moving the relocated value and its base relocation into the stub is not implemented. No title with such a relocation is known.
