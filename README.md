# Particle Simulation

A 2D particle simulation in C++ and OpenGL. Particles fall under gravity, bounce off a circular arena, and collide with each other.

## Features

- Circular arena with elastic boundary collisions
- Mass-proportional circle-circle collision response
- Spatial hash grid for broad-phase collision (scales well past 500 particles)
- Instanced rendering — all particles in a single draw call
- Click to spawn more particles

## Dependencies

```bash
sudo apt install libglfw3-dev libglm-dev libglew-dev
```

| Library | Role |
|---|---|
| GLFW 3.3 | Window, OpenGL context, input |
| GLM | Math types (`vec2`, `mat4`) |
| GLEW | OpenGL extension loading |
| OpenGL 4.5 | Rendering |

## Build

```bash
cmake -B build
cmake --build build
./build/particle_sim
```

## Controls

| Input | Action |
|---|---|
| Left click | Spawn particles |
| Escape | Quit |