package main

import (
	"os"
	"path/filepath"
	"testing"
)

func TestTransaction(t *testing.T) {
	product = "Screenshot"
	root := t.TempDir()
	tx := filepath.Join(root, ".update-core-transaction")
	stage := filepath.Join(tx, "stage")
	if e := os.MkdirAll(stage, 0700); e != nil {
		t.Fatal(e)
	}
	write := func(p, s string) {
		if e := os.WriteFile(p, []byte(s), 0600); e != nil {
			t.Fatal(e)
		}
	}
	write(filepath.Join(root, "Screenshot.exe"), "before")
	write(filepath.Join(root, "user-data.txt"), "preserve")
	write(filepath.Join(stage, "Screenshot.exe"), "after")
	write(filepath.Join(stage, "UpdateCore.exe"), "added")
	j, e := prepare(root, tx, stage, []string{"Screenshot.exe", "UpdateCore.exe"}, "2.0.2")
	if e != nil {
		t.Fatal(e)
	}
	if e = apply(root, stage, j); e != nil {
		t.Fatal(e)
	}
	if b, _ := os.ReadFile(filepath.Join(root, "Screenshot.exe")); string(b) != "after" {
		t.Fatal("replace failed")
	}
	if e = restore(root, tx, j); e != nil {
		t.Fatal(e)
	}
	if b, _ := os.ReadFile(filepath.Join(root, "Screenshot.exe")); string(b) != "before" {
		t.Fatal("restore failed")
	}
	if b, _ := os.ReadFile(filepath.Join(root, "user-data.txt")); string(b) != "preserve" {
		t.Fatal("data changed")
	}
	if _, e = os.Stat(filepath.Join(root, "UpdateCore.exe")); !os.IsNotExist(e) {
		t.Fatal("new file not rolled back")
	}
}

func TestInlineProtocolVersion(t *testing.T) {
 if got:=packVersion("2.0.3"); got!=uintptr(2)<<32|3 {t.Fatalf("encoded version: %x",got)}
 if packVersion("bad")!=0 || packVersion("1.65536.0")!=0 {t.Fatal("invalid version accepted")}
 product="Screenshot"
 if actionName(123)!=`Local\SanderStripa.UpdateAction.Screenshot.123` {t.Fatal("action event name mismatch")}
}
