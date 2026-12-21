# TADC Sandbox server software

Run a public or private two-player world for [TADC Sandbox](https://github.com/kradenlabs/tadc). Use game v0.2.0 or newer for Quick Join. The original LAN-only v0.1.0 client cannot connect.

| | [Render web service](render/) | [Home server](home-server/) |
| --- | --- | --- |
| Target world updates | 25 per second | 50 per second |
| When both players leave | Pauses | Continues simulating |
| Build | Size-optimized C++ and Alpine Linux | Speed-optimized C++ for Windows or Linux |
| Start here | [Render setup](render/README.md) | [Windows download](https://github.com/kradenlabs/tadc-ss/releases/latest) |

Both profiles use the same 10 ms physics steps, so a faster update rate keeps the ride durations the same. The current game client polls at up to 25 Hz. Actual performance depends on the machine and network.

## Join a world

Choose **Multiplayer → Quick Join** to try the public list automatically. Press Right on Quick Join to select a server, then Enter to join it. Press R to refresh. **Direct Connect** accepts a hostname or IP address and prompts for a code only on private servers. Players take the Pomni and Jax slots.

## Public and private access

Set **TADC_CODE** to the literal value `public` to let anyone who can reach the server join and build. For a private world use 16 hexadecimal digits. Restart or redeploy after changing the value. Check `/v1/status` for the public flag, players and capacity. Each player still receives a separate session token.

The directory is opt-in. Add public HTTPS hostnames to [public-servers.txt](public-servers.txt), one per line, with no codes, ports or paths. The game reads the list from this repository on entering Multiplayer, with the original server as an offline fallback. It tries up to 32 listed hosts in order. Setting a code to public does not automatically advertise the server.

World state lives in memory. A restart, redeploy or service shutdown resets it. For private servers, share the code only with people you trust. Players control their own movement and can remove each other's props.

## Server admin

Set **TADC_AP** in the server environment and restart. Use a strong password separate from **TADC_CODE**, even for a public world. Without an admin password, the dashboard is disabled. Use the service's HTTPS address on Render or `http://127.0.0.1:10000/` on the host PC. Plain HTTP does not encrypt your password. For remote administration use HTTPS.

The dashboard shows server status, player slots, location, uptime and target update rate. Pause new joins without interrupting connected players, resume joins, or disconnect a player. Disconnecting a player does not ban them. Pausing joins lasts until you resume or restart. Sign out when finished. Sessions expire after 30 minutes and refreshing the page requires signing in again.

## Project layout

The two folders contain the profile entry points and build instructions. The shared engine and gateway live under `render/` so that folder can deploy independently. Build the home profile from the full repository. `world.cpp` runs NPCs, rides, props and ball physics. `Wire.h` defines the binary protocol. `gateway.cjs` handles HTTP, access codes and session slots using Node built-ins. No npm packages are required.

Run `node smoke.cjs home-server` or `node smoke.cjs render` after compiling the selected engine. For an end-to-end test on Windows, run `node integration.cjs "C:\Games\TADC - Sandbox.exe" home-server` or substitute `render`. This starts two hidden clients on loopback.

Unofficial fan project. Unaffiliated with GLITCH Productions or Gooseworx.
