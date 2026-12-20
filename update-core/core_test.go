package main

import (
	"archive/zip"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func TestVersion(t *testing.T) {
	if !newer("v1.10.0", "1.9.9") || newer("1.9.9", "1.10.0") || newer("1.0.0-rc", "1.0.0") {
		t.Fatal("version")
	}
}
func TestRelease(t *testing.T) {
	a := asset{Name: "Screenshot-2.0.2-Update-x64.zip", Size: 12, Digest: "sha256:" + strings.Repeat("a", 64), URL: "https://github.com/sanderstripa/screenshot/releases/download/v2.0.2/Screenshot-2.0.2-Update-x64.zip"}
	v, got, e := selectAsset([]release{{Tag: "v2.0.2", Assets: []asset{a}}}, "screenshot", "Screenshot", "2.0.1")
	if e != nil || v != "2.0.2" || got != a {
		t.Fatal(v, got, e)
	}
	a.Digest = ""
	_, got, _ = selectAsset([]release{{Tag: "v2.0.2", Assets: []asset{a}}}, "screenshot", "Screenshot", "2.0.1")
	if got.Name != "" {
		t.Fatal("unverified asset")
	}
}
func TestPayload(t *testing.T) {
	for _, bad := range []string{"../outside", "C:/outside", "assets/../file", "assets/CON.txt", "assets/name. "} {
		if safeName(bad) {
			t.Fatal(bad)
		}
	}
	d := t.TempDir()
	p := filepath.Join(d, "p.zip")
	f, _ := os.Create(p)
	z := zip.NewWriter(f)
	for _, n := range []string{"Screenshot.exe", "UpdateCore.exe", "../wrong"} {
		w, _ := z.Create(n)
		w.Write([]byte("test"))
	}
	z.Close()
	f.Close()
	if _, e := unpack("Screenshot", p, filepath.Join(d, "stage")); e == nil {
		t.Fatal("unsafe payload")
	}
}
