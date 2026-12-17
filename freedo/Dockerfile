# Built by the Supervisor. The daemon is a release asset of this fork: CappyT/freedo with the
# pull requests for the SX1276, the Wi-Fi bridge and the zone id.
FROM alpine:3.24
RUN apk add --no-cache jq curl
ARG BUILD_ARCH=amd64
ARG BUILD_VERSION=0.12.0-wifi.3
RUN case "$BUILD_ARCH" in \
      amd64) bin=freedo-amd64 sum=d506b5455483448662de11f0fbd35a7a9bd50755f9b186fa9c6b0d589b0a8800 ;; \
      aarch64) bin=freedo-arm64 sum=b3bfb07a4b4df500a1c0781aeb77da559977e2cbf80768ae1f8ddb5477007b63 ;; \
      *) echo "no build for $BUILD_ARCH"; exit 1 ;; \
    esac \
 && curl -fsSL -o /usr/local/bin/freedo "https://github.com/charlyschulte/freedo/releases/download/v$BUILD_VERSION/$bin" \
 && echo "$sum  /usr/local/bin/freedo" | sha256sum -c - \
 && chmod 755 /usr/local/bin/freedo \
 && mkdir -p /usr/local/share/freedo \
 && curl -fsSL -o /usr/local/share/freedo/bridge.bin "https://github.com/charlyschulte/freedo/releases/download/v$BUILD_VERSION/bridge.bin" \
 && echo "a0ce53c141796cbef87f8ee7557d3b140c763a274b76a926b4f7afb38d752766  /usr/local/share/freedo/bridge.bin" | sha256sum -c -
COPY run.sh /run.sh
RUN chmod 755 /run.sh
LABEL io.hass.type="app" io.hass.version="${BUILD_VERSION}" io.hass.arch="${BUILD_ARCH}"
CMD ["/run.sh"]
