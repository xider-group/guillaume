# Evan example shaders

The GLSL sources the `.spv` files one directory up are built from. They come
from Evan's shared example assets:

<https://github.com/etib-corp/evan/tree/main/examples/common/assets/shaders>

- Evan revision: `6da3180` (`2026.5.0`, 2026-12-14).
- The six sources are identical to Evan's `e7a01b9` (`2026.4.32`) too; Evan
  did not touch them between the two revisions.
- `default.vert`, `mesh.vert` and `text.vert` carry a few guillaume-specific
  lines, described below.

## Building

Run from `examples/evan/assets/shaders`, with `glslc` from the Vulkan SDK:

```sh
for f in default.vert default.frag mesh.vert mesh.frag text.vert text.frag; do
    glslc --target-env=vulkan1.0 "src/$f" -o "$f.spv"
done
```

`--target-env=vulkan1.0` is the target Evan's sources document and the one
used for Evan's own checked-in `.spv` files. Rebuilding Evan's untouched
sources with it reproduces Evan's binaries byte for byte.

`glslc` is required for the time being: `spirv-dis` shows Evan's fragments
built by "Google Shaderc over Glslang", and `glslangValidator -V` produces a
different module with the same interface.

## Differences from Evan's sources

Evan's vertex input state, created in `evan::Renderer`, always declares the
vertex attributes at locations 0 to 2 and the per-instance model matrix at
locations 3 to 6, for every pipeline. A shader that does not consume one of
them makes the Vulkan validation layers log `Vertex attribute at location N
not consumed by vertex shader`.

- `mesh.vert` keeps `inUV` at location 2 declared even though the example
  draws the model flat. Evan's current `mesh.vert` dropped it, which produces
  one warning per mesh pipeline.
- `default.vert` and `text.vert` declare `inModel0` to `inModel3` and multiply
  the instance matrix into `gl_Position`. Guillaume bakes world coordinates
  into the vertices of shapes, images and glyphs, so their object transform is
  the identity and the multiplication changes nothing. Consuming the
  attribute silences the warnings and makes `Engine::setObjectTransform`
  work for those layers if an application ever sets a transform on them.

The uniform blocks, descriptor bindings (0, 1 and 4) and the fragment
interfaces match Evan's current shaders, so no pipeline change is needed.

## Checking

```sh
spirv-dis mesh.vert.spv | grep inModel   # locations 3 to 6
spirv-dis default.vert.spv | grep inModel
spirv-dis text.vert.spv | grep inModel
spirv-val --target-env vulkan1.0 default.vert.spv
```
