# Built by the Supervisor. The daemon is a release asset of this fork: CappyT/freedo with the
# pull requests for the SX1276, the Wi-Fi bridge and the zone id.
FROM alpine:3.24
RUN apk add --no-cache jq curl
ARG BUILD_ARCH=amd64
ARG BUILD_VERSION=0.12.0-wifi.7
RUN case "$BUILD_ARCH" in \
      amd64) bin=freedo-amd64 sum=5482da4784171d9af98e2edd2080cd120be786e50a56ff200611701953a53891 ;; \
      aarch64) bin=freedo-arm64 sum=83b38297b8d99e1bf4f54e1078299ed6a1fb672d90b56d12ce86fef8d52c6a84 ;; \
      *) echo "no build for $BUILD_ARCH"; exit 1 ;; \
    esac \
 && curl -fsSL -o /usr/local/bin/freedo "https://github.com/charlyschulte/freedo/releases/download/v$BUILD_VERSION/$bin" \
 && echo "$sum  /usr/local/bin/freedo" | sha256sum -c - \
 && chmod 755 /usr/local/bin/freedo \
 && mkdir -p /usr/local/share/freedo \
 && curl -fsSL -o /usr/local/share/freedo/bridge.bin "https://github.com/charlyschulte/freedo/releases/download/v$BUILD_VERSION/bridge.bin" \
 && echo "46aa9daf20389f78f90769eb080e56982aa1dff95e288c0002d57b4b4923b177  /usr/local/share/freedo/bridge.bin" | sha256sum -c -
COPY run.sh /run.sh
RUN chmod 755 /run.sh
LABEL io.hass.type="app" io.hass.version="${BUILD_VERSION}" io.hass.arch="${BUILD_ARCH}"
CMD ["/run.sh"]
