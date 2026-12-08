# Textures

This folder is for **downloaded reference textures** for the first-person
demo.

## Why it may be empty

Two constraints apply on this machine:

1. **Offline network.** There is no direct outbound connectivity; the local
   proxy `http://corvus.localnet:8080` only allows `github.com` (web) and
   `registry.npmjs.org`. Raw GitHub file downloads (`github.com/.../raw/...`)
   do reach the proxy, but the specific free-texture URLs tried 404'd, and the
   GitHub API was rate-limited. So no image could be fetched.

2. **No image-file decoder.** The engine's `godot::Image` class only supports
   *programmatic* creation (`create`, `fill`, `set_pixel`, ...). There is no
   PNG/JPEG/TGA decoder, so even a downloaded image cannot be loaded into the
   renderer as-is.

## What the demo actually uses

All demo textures are **synthesized at runtime** in `demo/fps/fps_demo.cpp`:

- `make_checkerboard()` — floor (two-tone checkerboard)
- `make_wood()`        — walls (vertical planks + grain)
- `make_noise()`       — ceiling (deterministic speckle / concrete)
- `make_radial_gradient()` — hero sphere

## To use a real texture

Add a PNG/JPEG decoder to `godot::Image` (e.g. a minimal libpng-based loader)
and drop the file into this folder, then load it via the new `Image::load()`
path. Until then, put any downloaded images here for reference / future use.
