FROM alpine:3.23 AS build
RUN apk add --no-cache g++
WORKDIR /src
# Support the Render subdirectory and existing services using the repo root.
COPY . .
RUN set -eu; \
    if [ -f render/world.cpp ]; then cd render; fi; \
    mkdir /out; \
    cp gateway.cjs server.cjs admin.js admin.cjs admin.html /out/; \
    g++ -std=c++17 -Os -flto -s -ffunction-sections -fdata-sections -Wl,--gc-sections world.cpp -o /out/tadc-world

FROM alpine:3.23
RUN apk add --no-cache nodejs libstdc++ && adduser -D circus
WORKDIR /app
COPY --from=build /out/ ./
ENV TADC_BIND=0.0.0.0
USER circus
EXPOSE 10000
CMD ["node","server.cjs"]
