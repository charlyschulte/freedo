package tado

import (
	"bufio"
	"encoding/hex"
	"errors"
	"fmt"
	"os"
	"strings"
	"testing"
)

// TestCoreGolden writes the expected parse of every fixture frame for the C++ port in
// firmware/cc1101_bridge/tado_core.h, when CORE_GOLDEN names the output file.
func TestCoreGolden(t *testing.T) {
	out := os.Getenv("CORE_GOLDEN")
	if out == "" {
		t.Skip("CORE_GOLDEN not set")
	}
	f, err := os.Create(out)
	if err != nil {
		t.Fatal(err)
	}
	defer f.Close()
	w := bufio.NewWriter(f)
	defer w.Flush()
	for _, name := range []string{"frames_69ec.txt", "frames_frag.txt", "frames_frag_uplink.txt", "frames_zone_config.txt", "frames_corrupt.txt"} {
		in, err := os.Open("testdata/" + name)
		if err != nil {
			t.Fatal(err)
		}
		sc := bufio.NewScanner(in)
		sc.Buffer(make([]byte, 0, 4096), 1<<16)
		for sc.Scan() {
			line := strings.TrimSpace(sc.Text())
			fr, err := hex.DecodeString(line)
			if err != nil || line == "" {
				continue
			}
			fmt.Fprintf(w, "%s %s\n", line, coreSummary(fr))
		}
		in.Close()
	}
}

func coreSummary(fr []byte) string {
	if len(fr) < headerLen+micLen+1 {
		return "TOO_SHORT"
	}
	p, err := ParseData(NetworkKey, fr)
	switch {
	case errors.Is(err, ErrMICFail):
		return "MIC_FAIL"
	case errors.Is(err, ErrMACFCS):
		return "MAC_FCS"
	case err != nil:
		return "NOT_DATA"
	}
	if IsFragment(p.Plaintext) {
		return "FRAGMENT"
	}
	if len(p.Plaintext) < 10 {
		return "NO_COAP"
	}
	c, err := ParseCoAP(p.Plaintext[8:])
	if err != nil {
		return "NO_COAP"
	}
	return fmt.Sprintf("OK seq=%02x ctr=%d %s %s mid=%04x tok=%s path=%s query=%s pay=%s", p.Seq,
		uint32(p.Plaintext[4])|uint32(p.Plaintext[5])<<8|uint32(p.Plaintext[6])<<16|uint32(p.Plaintext[7])<<24,
		c.Type, c.Code, c.MID, hex.EncodeToString(c.Token), c.Path, c.Query, hex.EncodeToString(c.Payload))
}
