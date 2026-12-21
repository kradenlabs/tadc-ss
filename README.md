# TADC Sandbox server software

Run a private two-player world for [TADC Sandbox](https://github.com/kradenlabs/tadc). The game build must have **Multiplayer → Server Hosting → Connect** enabled. The original LAN-only v0.1.0 client cannot connect.

| | [Render web service](render/) | [Home server](home-server/) |
| --- | --- | --- |
| Target world updates | 25 per second | 50 per second |
| When both players leave | Pauses | Continues simulating |
| Build | Size-optimized C++ and Alpine Linux | Speed-optimized C++ for Windows or Linux |
| Start here | [Render setup](render/README.md) | [Windows download](https://github.com/kradenlabs/tadc-ss/releases/latest) |

Both profiles use the same 10 ms physics steps, so a faster update rate keeps the ride durations the same. The current game client polls at up to 25 Hz. Actual performance depends on the machine and network.

## Join a world

Open **Multiplayer → Server Hosting**. Enter the hostname or private IPv4 address, press Enter, then enter the server's private 16-digit hexadecimal code. Players take the Pomni and Jax slots. Both can build, throw balls, and ride together. Pomni can recruit followers.

World state lives in memory. A restart, redeploy or service shutdown resets it. Share the code only with people you trust. Players control their own movement and can remove each other's props.

## Project layout

The two folders contain the profile entry points and build instructions. The shared engine and gateway live under `render/` so that folder can deploy independently. Build the home profile from the full repository. `world.cpp` runs NPCs, rides, props and ball physics. `Wire.h` defines the binary protocol. `gateway.cjs` handles HTTP, access codes and session slots using Node built-ins. No npm packages are required.

Run `node smoke.cjs home-server` or `node smoke.cjs render` after compiling the selected engine. For an end-to-end test on Windows, run `node integration.cjs "C:\Games\TADC - Sandbox.exe" home-server` or substitute `render`. This starts two hidden clients on loopback.

Unofficial fan project. Unaffiliated with GLITCH Productions or Gooseworx.
