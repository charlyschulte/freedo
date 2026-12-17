# Built by the Supervisor. The daemon is a release asset of this fork: CappyT/freedo with the
# pull requests for the SX1276, the Wi-Fi bridge and the zone id.
FROM alpine:3.24
RUN apk add --no-cache jq curl
ARG BUILD_ARCH=amd64
ARG BUILD_VERSION=0.12.0-wifi.5
RUN case "$BUILD_ARCH" in \
      amd64) bin=freedo-amd64 sum=de0ad0c788f6ed258d42757b79691a480282522ef99801e12e84276e556a1248 ;; \
      aarch64) bin=freedo-arm64 sum=403d70c8fcd44cf97f5066607141fd559ba4c64a3a568459dc55e57ef56ee94e ;; \
      *) echo "no build for $BUILD_ARCH"; exit 1 ;; \
    esac \
 && curl -fsSL -o /usr/local/bin/freedo "https://github.com/charlyschulte/freedo/releases/download/v$BUILD_VERSION/$bin" \
 && echo "$sum  /usr/local/bin/freedo" | sha256sum -c - \
 && chmod 755 /usr/local/bin/freedo \
 && mkdir -p /usr/local/share/freedo \
 && curl -fsSL -o /usr/local/share/freedo/bridge.bin "https://github.com/charlyschulte/freedo/releases/download/v$BUILD_VERSION/bridge.bin" \
 && echo "727d05cb3cef208e033d2f9bc5980ed16e02b1d153f09b4170d9e4724df2ec15  /usr/local/share/freedo/bridge.bin" | sha256sum -c -
COPY run.sh /run.sh
RUN chmod 755 /run.sh
LABEL io.hass.type="app" io.hass.version="${BUILD_VERSION}" io.hass.arch="${BUILD_ARCH}"
CMD ["/run.sh"]
