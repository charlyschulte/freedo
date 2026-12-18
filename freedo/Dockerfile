# Built by the Supervisor. The daemon is a release asset of this fork: CappyT/freedo with the
# pull requests for the SX1276, the Wi-Fi bridge and the zone id.
FROM alpine:3.24
RUN apk add --no-cache jq curl
ARG BUILD_ARCH=amd64
ARG BUILD_VERSION=0.12.0-wifi.9
RUN case "$BUILD_ARCH" in \
      amd64) bin=freedo-amd64 sum=40ef28d8e151d72d7748c2b3fe018178d300a2f556ada7ab2c8676b0b3240b20 ;; \
      aarch64) bin=freedo-arm64 sum=308beca5faf1aec2fdbbe19e97a2f9b2e87445dc19e47b94811e6bf3da2dea6f ;; \
      *) echo "no build for $BUILD_ARCH"; exit 1 ;; \
    esac \
 && curl -fsSL -o /usr/local/bin/freedo "https://github.com/charlyschulte/freedo/releases/download/v$BUILD_VERSION/$bin" \
 && echo "$sum  /usr/local/bin/freedo" | sha256sum -c - \
 && chmod 755 /usr/local/bin/freedo \
 && mkdir -p /usr/local/share/freedo \
 && curl -fsSL -o /usr/local/share/freedo/bridge.bin "https://github.com/charlyschulte/freedo/releases/download/v$BUILD_VERSION/bridge.bin" \
 && echo "a90d71cc45c512524742ebedeb47dbf8cdf618b3e8d84fe5c7812074dc9d658d  /usr/local/share/freedo/bridge.bin" | sha256sum -c -
COPY run.sh /run.sh
RUN chmod 755 /run.sh
LABEL io.hass.type="app" io.hass.version="${BUILD_VERSION}" io.hass.arch="${BUILD_ARCH}"
CMD ["/run.sh"]
