#!/bin/sh
set -e
cd "$(dirname "$0")"
export PATH="$HOME/.blood/bin:$PATH"
export BLOOD_WASM_LD="${BLOOD_WASM_LD:-$(command -v wasm-ld)}"

echo "[1/4] Computing @repr(C) struct G offsets from types.blood..."
OFFSETS=$(node -e '
const fs = require("fs"), size = { u32: 4, i32: 4, f32: 4, u16: 2, u8: 1 }, at = {}
const src = fs.readFileSync("types.blood", "utf8").replace(/\/\/[^\n]*/g, "")
for (const [, name, body] of src.matchAll(/@repr\(C\)\n(?:@derive\(Copy\)\n)?pub struct (\w+) \{([^}]*)\}/g)) {
  let o = 0
  for (const [, field, type, n = 1] of body.matchAll(/(\w+)\s*:\s*\[?(\w+)(?:\s*;\s*(\d+))?/g)) {
    const align = { u8: 1, u16: 2 }[type] ?? 4
    at[field] = o = Math.ceil(o / align) * align
    o += size[type] * Number(n)
  }
  size[name] = Math.ceil(o / 4) * 4
}
const line = `const OUT_OFF=${at.out},TEX_OFF=${at.tex},AUD_OFF=${at.aud},WORLD_OFF=${at.world},PX_OFF=${at.px},MESH_OP_OFF=${at.mesh_opaque},MESH_WA_OFF=${at.mesh_water},MESH_GEN_OFF=${at.mesh_gen},OP_QUADS_OFF=${at.opaque_quads},WA_QUADS_OFF=${at.water_quads},HIT_OFF=${at.hit_valid},SIZE=${size.G}`
const html = fs.readFileSync("index.html", "utf8").replace(/const [A-Z0-9_]+_OFF=.*SIZE=\d+/, line)
fs.writeFileSync("index.html", html)
console.log(`-DOUT_OFF=${at.out} -DAUD_OFF=${at.aud} -DWORLD_OFF=${at.world} -DPX_OFF=${at.px} -DSIZE=${size.G}`)
')
echo "      $OFFSETS"

echo "[2/4] Building bloodcraft.wasm..."
blood build bloodcraft.tick --target wasm32-unknown-unknown --emit cdylib --opt z -o bloodcraft.wasm
echo "      bloodcraft.wasm: $(wc -c < bloodcraft.wasm) bytes"

echo "[3/4] Building libbloodcraft.a..."
blood build bloodcraft.tick --emit staticlib -o libbloodcraft.a

echo "[4/4] Linking bloodcraft_native..."
clang -O3 $OFFSETS native_runner.c libbloodcraft.a -o bloodcraft_native -lpthread -lm
echo "Done: bloodcraft.wasm, libbloodcraft.a, bloodcraft_native"
