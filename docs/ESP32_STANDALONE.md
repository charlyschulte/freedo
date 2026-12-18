# freedo on the bridge alone (exploration)

Could the bridge run freedo itself, so that no Home Assistant add-on and no Linux host is needed?
This branch measures the first piece and sizes the rest. It is not meant for a merge.

## What the branch adds

- `firmware/cc1101_bridge/tado_core.h`: the receive side of the radio core in C++, with no
  allocation. It decrypts a Data frame (CCM*, MIC-32), checks the inner MAC FCS, and walks
  6LoWPAN IPHC, UDP NHC and CoAP down to the type, code, message id, token, URI path, query and
  payload. It is a port of `tado/frame.go`, `ccm.go` and the parser part of `coap.go`.
- `tado/core_golden_test.go`: with `CORE_GOLDEN=<file>` it writes what the Go parser gives for
  every frame of `tado/testdata` (synthetic network key).
- `firmware/tools/core_host`: a host program that compares the C++ port with that file.
- `firmware/cc1101_bridge/core_bench.h`: with `-DCORE_BENCH` the sketch runs the port over the
  same frames 15 s after the start, on the bridge, and prints the cost as `#X` lines on the USB
  serial port.

## Results

| Check | Result |
|---|---|
| Host, C++ against Go, 381 fixture frames (371 CoAP, 8 fragments, 2 MIC failures) | 381 equal |
| ESP32 (LoRa32, mbedTLS with the AES accelerator), same frames | 381 equal |
| Time per frame on the ESP32 | about 0.2 ms (20 rounds; one round was held 1 s by the radio task) |
| Flash, port plus 60 KB of fixture frames | +62 KB, the image is 1.05 MB of the 1.25 MB app partition |
| Heap with Wi-Fi and the radio running | 152 KB free, largest block 102 KB |

The radio delivers at most a few frames a second, so the crypto and the parser cost nothing that
matters. Size and time are not what stops a port.

## What a port needs

The daemon is about 15,000 lines of Go for live operation (most of `tado`, with the coordinator
emulator `emu.go` at 6,400 lines, the CoAP resources, the zone owner, pairing and the persistence of
`internal/install`). The rest (dashboard, history, plant fit, cloud import, backups, bridge update,
the developer tools) is optional.

- **Go on the ESP32:** not possible. The Linux build of `cmd/freedo` is 15.7 MB stripped, the
  app partition is 1.25 MB. TinyGo has no usable network stack on the ESP32, and the daemon
  depends on `net/http`, reflection in `encoding/json`, `go-coap` and a SQLite translated to Go.
- **C++ port of the core:** possible, estimated at 8,000 to 12,000 lines and 200 to 350 KB of
  flash. That needs the `min_spiffs` partition table (two app slots of 1.9 MB). The state is a
  few KB and fits in NVS. The history database would be dropped. The risk is the behaviour of the
  emulator: every rule it learned from captures must come over unchanged. The fixture frames and a
  replay of captures through both versions can check that.
- **Home Assistant:** the integration only uses REST (34 calls under `/api`, polled every 30 s).
  An ESP32 HTTP server could answer the subset it needs: health, zones, home and the zone writes.

## Recommendation

A full port is weeks of work, and every change of the Go daemon would have to be made twice. A
smaller step gives most of the benefit:

1. The bridge keeps the paired devices served while the host is down: it answers their polls with
   the last zone state and acknowledges their uplinks. In the measurements for this branch, a
   restart of the bridge and the daemon cost the uplinks of about a minute.
2. A small REST status on the bridge (temperatures and demand from the decrypted uplinks), so that
   Home Assistant still sees the rooms during an outage.

Both need the network key on the bridge. It is stored on the host today and would move into the
NVS of the bridge, which the Wi-Fi link already protects with its own key.
