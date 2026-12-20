package main

import (
	"archive/zip"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"path/filepath"
	"regexp"
	"sort"
	"strconv"
	"strings"
	"time"
)

var versionRE = regexp.MustCompile(`^v?([0-9]+)\.([0-9]+)\.([0-9]+)$`)
var digestRE = regexp.MustCompile(`^sha256:[a-f0-9]{64}$`)

func version(s string) ([3]uint64, bool) {
	var v [3]uint64
	m := versionRE.FindStringSubmatch(s)
	if m == nil {
		return v, false
	}
	for i := range v {
		n, e := strconv.ParseUint(m[i+1], 10, 32)
		if e != nil {
			return v, false
		}
		v[i] = n
	}
	return v, true
}
func newer(a, b string) bool {
	x, ok := version(a)
	y, ok2 := version(b)
	if !ok || !ok2 {
		return false
	}
	for i := range x {
		if x[i] != y[i] {
			return x[i] > y[i]
		}
	}
	return false
}

type asset struct {
	Name   string
	Size   int64
	Digest string
	URL    string `json:"browser_download_url"`
}
type release struct {
	Tag        string `json:"tag_name"`
	Draft      bool
	Prerelease bool
	Assets     []asset
}

func selectAsset(list []release, repo, product, current string) (string, asset, error) {
	var best asset
	if _, ok := version(current); !ok {
		return "", best, errors.New("invalid installed version")
	}
	v := current
	for _, r := range list {
		if r.Draft || r.Prerelease || !newer(r.Tag, v) {
			continue
		}
		n := strings.TrimPrefix(r.Tag, "v")
		name := product + "-" + n + "-Update-x64.zip"
		for _, a := range r.Assets {
			if a.Name == name && a.URL == "https://github.com/sanderstripa/"+repo+"/releases/download/"+r.Tag+"/"+name && a.Size > 0 && a.Size <= 1<<30 && digestRE.MatchString(a.Digest) {
				v = n
				best = a
				break
			}
		}
	}
	return v, best, nil
}
func client(timeout time.Duration) *http.Client {
	return &http.Client{Timeout: timeout, CheckRedirect: func(r *http.Request, via []*http.Request) error {
		h := r.URL.Hostname()
		if len(via) > 4 || r.URL.Scheme != "https" || (h != "github.com" && h != "api.github.com" && !strings.HasSuffix(h, ".githubusercontent.com")) {
			return errors.New("untrusted redirect")
		}
		return nil
	}}
}
func get(c *http.Client, url string) (*http.Response, error) {
	req, e := http.NewRequest("GET", url, nil)
	if e != nil {
		return nil, e
	}
	req.Header.Set("User-Agent", "SanderStripa-UpdateCore/1")
	req.Header.Set("Accept", "application/vnd.github+json")
	r, e := c.Do(req)
	if e != nil {
		return nil, e
	}
	if r.StatusCode != 200 {
		r.Body.Close()
		return nil, fmt.Errorf("GitHub HTTP %d; try again later", r.StatusCode)
	}
	return r, nil
}
func check(repo, product, current string) (string, asset, error) {
	r, e := get(client(30*time.Second), "https://api.github.com/repos/sanderstripa/"+repo+"/releases?per_page=30")
	if e != nil {
		return "", asset{}, e
	}
	defer r.Body.Close()
	var list []release
	if e = json.NewDecoder(io.LimitReader(r.Body, 8<<20)).Decode(&list); e != nil {
		return "", asset{}, e
	}
	return selectAsset(list, repo, product, current)
}

type progressWriter struct {
	n        int64
	callback func(int64)
}

func (w *progressWriter) Write(b []byte) (int, error) {
	w.n += int64(len(b))
	if w.callback != nil {
		w.callback(w.n)
	}
	return len(b), nil
}
func download(a asset, path string, progress func(int64)) error {
	r, e := get(client(15*time.Minute), a.URL)
	if e != nil {
		return e
	}
	defer r.Body.Close()
	f, e := os.OpenFile(path, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0600)
	if e != nil {
		return e
	}
	h := sha256.New()
	n, e := io.Copy(io.MultiWriter(f, h, &progressWriter{callback: progress}), io.LimitReader(r.Body, a.Size+1))
	ce := f.Close()
	if e != nil {
		return e
	}
	if ce != nil {
		return ce
	}
	if n != a.Size || "sha256:"+hex.EncodeToString(h.Sum(nil)) != a.Digest {
		return errors.New("update integrity verification failed")
	}
	return nil
}

// Payloads are restricted to executable and known application-owned resource directories.
func allowed(product, name string) bool {
	if name == product+".exe" || name == "UpdateCore.exe" {
		return true
	}
	switch product {
	case "Torrent":
		return strings.HasPrefix(name, "licenses/") || strings.HasPrefix(name, "vpn/")
	case "Screencast":
		return strings.HasPrefix(name, "assets/") || strings.HasPrefix(name, "scripts/") || name == "README.md" || name == "THIRD_PARTY.md"
	}
	return false
}
func safeName(name string) bool {
	if name == "" || strings.ContainsAny(name, `\:<>"|?*`) {
		return false
	}
	for _, p := range strings.Split(name, "/") {
		if p == "" || p == "." || p == ".." || strings.TrimRight(p, ". ") != p {
			return false
		}
		stem := strings.ToUpper(strings.Split(p, ".")[0])
		if stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" || regexp.MustCompile(`^(COM|LPT)[1-9]$`).MatchString(stem) {
			return false
		}
	}
	return true
}
func unpack(product, archive, stage string) ([]string, error) {
	z, e := zip.OpenReader(archive)
	if e != nil {
		return nil, e
	}
	defer z.Close()
	seen := map[string]bool{}
	var names []string
	var total uint64
	for _, f := range z.File {
		if f.FileInfo().IsDir() {
			continue
		}
		n := f.Name
		k := strings.ToLower(n)
		if !safeName(n) || !allowed(product, n) || seen[k] || !f.Mode().IsRegular() {
			return nil, fmt.Errorf("invalid payload path: %s", n)
		}
		seen[k] = true
		if f.UncompressedSize64 > 1<<30 || total > 1<<30-f.UncompressedSize64 {
			return nil, errors.New("payload too large")
		}
		total += f.UncompressedSize64
		path := filepath.Join(stage, filepath.FromSlash(n))
		if e = os.MkdirAll(filepath.Dir(path), 0700); e != nil {
			return nil, e
		}
		in, e := f.Open()
		if e != nil {
			return nil, e
		}
		out, e := os.OpenFile(path, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0600)
		if e != nil {
			in.Close()
			return nil, e
		}
		count, copyErr := io.Copy(out, io.LimitReader(in, int64(f.UncompressedSize64)+1))
		in.Close()
		closeErr := out.Close()
		if copyErr != nil || closeErr != nil || count != int64(f.UncompressedSize64) {
			return nil, errors.New("invalid archive entry")
		}
		names = append(names, n)
	}
	if !seen[strings.ToLower(product+".exe")] || !seen["updatecore.exe"] {
		return nil, errors.New("missing application or updater")
	}
	sort.SliceStable(names, func(i, j int) bool { return names[i] != product+".exe" && names[j] == product+".exe" })
	return names, nil
}
