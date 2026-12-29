#!/bin/bash
# Compiles every pass of the filter. Needs slangc in PATH.
# RTX Remix can also compile the filter itself, so the options are the same as there.
set -e
cd "$(dirname "$0")"
file=liberty_look.remixfx
options=(-target spirv -zero-initialize -emit-spirv-directly -matrix-layout-column-major -fvk-use-scalar-layout -D__SLANG__ -I .)
textures=$(sed -n -E 's/^\/\/! remixfx texture\.([A-Za-z_]+)[[:space:]]*=.*/\1/p' $file.slang)
passes=$(sed -n -E 's/^\/\/! remixfx pass\.[A-Za-z]+ = entry ([a-z]+).*/\1/p' $file.slang)
number=0
for texture in $textures; do
    options+=("-DREMIXFX_TEX_$texture=$number")
    number=$((number + 1))
done
for pass in $passes; do
    slangc -entry "$pass" "${options[@]}" -o "$file.$pass.spv" $file.slang
    echo "Compiled $pass"
done
