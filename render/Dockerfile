FROM alpine:3.23 AS build
RUN apk add --no-cache g++
WORKDIR /src
COPY world.cpp Wire.h ./
RUN g++ -std=c++17 -Os -flto -s -ffunction-sections -fdata-sections -Wl,--gc-sections world.cpp -o tadc-world

FROM alpine:3.23
RUN apk add --no-cache nodejs libstdc++ && adduser -D circus
WORKDIR /app
COPY --from=build /src/tadc-world ./render/tadc-world
COPY gateway.cjs ./
COPY render/server.cjs ./render/
ENV TADC_BIND=0.0.0.0
USER circus
EXPOSE 10000
CMD ["node","render/server.cjs"]
