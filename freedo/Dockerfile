# Built by the Supervisor. The daemon is a release asset of this fork: CappyT/freedo with the
# pull requests for the SX1276, the Wi-Fi bridge and the zone id.
FROM alpine:3.24
RUN apk add --no-cache jq curl
ARG BUILD_ARCH=amd64
ARG BUILD_VERSION=0.12.0-wifi.4
RUN case "$BUILD_ARCH" in \
      amd64) bin=freedo-amd64 sum=c32f12bc8f10e0666a170b038753855724e2b8110a0c4b30dcff736eb29c2b0c ;; \
      aarch64) bin=freedo-arm64 sum=3cccfefdabf08ddd79074085ed4fdf31f780b5873a7f5ceafb01b0a7a68a7622 ;; \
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
