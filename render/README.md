# Render web service

This profile targets one world snapshot every 40 ms and pauses the simulation when the server is empty. The build strips symbols, optimizes for size and leaves the compiler out of the Alpine runtime. Node.js and the system libraries add to the size of the C++ executable.

## Deploy

1. Use this repository or a fork in [Render](https://dashboard.render.com/). Create a Blueprint with the root `render.yaml`. The Blueprint uses `./render` as the Docker context.
2. Set **TADC_CODE** to `public` for code-free access or a private 16-digit hexadecimal code. The command below generates a private code.
3. When deployed, visit `https://YOUR-SERVICE.onrender.com/health`. A healthy service returns `ok`.
4. In the game, enter the service hostname without a path under **Multiplayer → Direct Connect**. Only private servers prompt for the code. Public hostname connections use HTTPS.

```sh
node -e "console.log(require('node:crypto').randomBytes(8).toString('hex'))"
```

For manual setup choose a Docker web service, set the Dockerfile path to `./render/Dockerfile`, the context to `./render`, the health check to `/health`, and set TADC_CODE. Run one instance. The web service binds to 0.0.0.0 and reads Render's PORT. A service restart resets the world.

If you set the service Root Directory to `render`, use `./Dockerfile` and context `.`. Existing services with the repository root as context and `./render/Dockerfile` also work.

## Server admin

In Render, open your service's **Environment** settings and add **TADC_AP** with a strong, unique admin password. Save and deploy, then visit the base HTTPS address of the service without `/health`. Sign in with that password. Leave TADC_AP unset to disable admin access. Never put the password in the repository, the address bar or the public server list.

## Local check

From the repository root with Docker installed and TADC_CODE set in the environment, run

```sh
docker build -f render/Dockerfile -t tadc-ss ./render
docker run --rm -e TADC_CODE -p 127.0.0.1:10000:10000 tadc-ss
```

For a native Linux test, run `g++ -std=c++17 -Os -flto -s render/world.cpp -o render/tadc-world` and `node smoke.cjs render`.

See [Render web services](https://render.com/docs/web-services) and the [Blueprint reference](https://render.com/docs/blueprint-spec).
