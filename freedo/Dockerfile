# Built by the Supervisor. The daemon is a release asset of this fork: CappyT/freedo with the
# pull requests for the SX1276, the Wi-Fi bridge and the zone id.
FROM alpine:3.24
RUN apk add --no-cache jq curl
ARG BUILD_ARCH=amd64
ARG BUILD_VERSION=0.12.0-wifi.1
RUN case "$BUILD_ARCH" in \
      amd64) bin=freedo-amd64 sum=7c69e1204f906053a7b26290c15168ae239f0f4f2cff14982de350c8d6a63e8c ;; \
      aarch64) bin=freedo-arm64 sum=37d95db6b0bcf31bb14c1ea44af440b7f7b87a913f8aef4f5bc7de5408182c68 ;; \
      *) echo "no build for $BUILD_ARCH"; exit 1 ;; \
    esac \
 && curl -fsSL -o /usr/local/bin/freedo "https://github.com/charlyschulte/freedo/releases/download/v$BUILD_VERSION/$bin" \
 && echo "$sum  /usr/local/bin/freedo" | sha256sum -c - \
 && chmod 755 /usr/local/bin/freedo
COPY run.sh /run.sh
RUN chmod 755 /run.sh
LABEL io.hass.type="app" io.hass.version="${BUILD_VERSION}" io.hass.arch="${BUILD_ARCH}"
CMD ["/run.sh"]
