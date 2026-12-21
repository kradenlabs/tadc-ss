# Home server

The home profile targets a new world snapshot every 20 ms and runs even when empty. It needs Node.js 24 and the C++ simulation. Only the server PC needs Node.js.

## Windows

1. Install [Node.js 24](https://nodejs.org/).
2. Download **TADC-Home-Server-Windows.zip** from [Releases](https://github.com/kradenlabs/tadc-ss/releases/latest). Extract the entire archive.
3. Open **home-server → Start-Server.bat**. Choose **1** for this PC or **2** for a trusted LAN.
4. Keep the console open. Enter `127.0.0.1` on the same PC or the server's private IPv4 address on the LAN. Choose private access for a generated code or public access for anyone with the address. In Direct Connect, enter the code only when prompted. Ctrl+C stops the server.

For a source build, clone the full repository and run `home-server\build.bat` with MinGW-w64 installed. The build uses C++17 and -O3.

## Server admin

Set **TADC_AP** in the environment of the process launching the server. For a temporary password in Windows PowerShell, run these commands inside the home-server folder. The password prompt hides what you type.

```powershell
$secret = Read-Host 'Admin password' -AsSecureString
$env:TADC_AP = [System.Net.NetworkCredential]::new('', $secret).Password
try { .\Start-Server.bat } finally { Remove-Item Env:TADC_AP }
```

Open `http://127.0.0.1:10000/` on the host PC. The same page is available at the host IP and port in LAN mode. Use HTTPS for remote administration because plain HTTP does not encrypt credentials. Without TADC_AP, admin access is disabled.

## Linux

Install g++ and Node.js 24. Run these commands from the repository root.

```sh
sh home-server/build.sh
node home-server/server.cjs
```

The default is loopback on TCP port 10000. To listen on all IPv4 interfaces on a trusted LAN, run `TADC_BIND=0.0.0.0 node home-server/server.cjs`. Check `http://127.0.0.1:10000/health` for `ok`. Set `PORT` to change ports and include the port in the game address.

Without a launcher, set `TADC_CODE=public` to allow anyone with the address. For private access, leave it unset for a new code on startup or set it to 16 hexadecimal digits. A configured code is never printed. Keep it out of Git. LAN connections use plain HTTP. Keep the port off the public internet. For remote play, use the HTTPS Render profile.
