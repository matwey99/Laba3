package main

import (
	"bytes"
	"os"
	"path/filepath"
	"strings"
	"testing"

	"github.com/stretchr/testify/require"
)

func TestRunHelp(t *testing.T) {
	var stdout, stderr bytes.Buffer
	code := run([]string{"--help"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 0, code)
	require.Contains(t, stdout.String(), "Usage:")
	require.Empty(t, stderr.String())
}

func TestRunUnknownArgument(t *testing.T) {
	var stdout, stderr bytes.Buffer
	code := run([]string{"--unknown"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 1, code)
	require.Contains(t, stderr.String(), "Unknown argument")
	require.Contains(t, stderr.String(), "Usage:")
}

func TestRunInvalidFormat(t *testing.T) {
	var stdout, stderr bytes.Buffer
	code := run([]string{"--format", "xml"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 1, code)
	require.Contains(t, stderr.String(), "unknown format")
}

func TestRunOneShotText(t *testing.T) {
	path := filepath.Join(t.TempDir(), "db.json")
	var stdout, stderr bytes.Buffer
	code := run([]string{"--file", path, "--query", "MCREATE arr"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 0, code)
	require.Equal(t, "-> OK\n", stdout.String())
	require.Empty(t, stderr.String())

	stdout.Reset()
	stderr.Reset()
	code = run([]string{"--file=" + path, "--query=MPUSH arr value"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 0, code)
	require.Equal(t, "-> value\n", stdout.String())

	stdout.Reset()
	code = run([]string{"--file", path, "--query", "MGET arr 0"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 0, code)
	require.Equal(t, "-> value\n", stdout.String())

	data, err := os.ReadFile(path)
	require.NoError(t, err)
	require.True(t, strings.HasPrefix(string(data), "{"))
}

func TestRunOneShotBinary(t *testing.T) {
	path := filepath.Join(t.TempDir(), "db.bin")
	var stdout, stderr bytes.Buffer
	code := run([]string{"--file", path, "--format", "binary", "--query", "MCREATE arr"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 0, code)
	code = run([]string{"--file", path, "--format=binary", "--query", "MPUSH arr value"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 0, code)

	data, err := os.ReadFile(path)
	require.NoError(t, err)
	require.True(t, bytes.HasPrefix(data, []byte("LR3DB")))

	stdout.Reset()
	code = run([]string{"--file", path, "--query", "MGET arr 0"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 0, code)
	require.Equal(t, "-> value\n", stdout.String())
}

func TestRunError(t *testing.T) {
	path := filepath.Join(t.TempDir(), "db.json")
	var stdout, stderr bytes.Buffer
	code := run([]string{"--file", path, "--query", "MGET absent 0"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 1, code)
	require.Contains(t, stdout.String(), "-> ERROR:")
}

func TestRunInteractive(t *testing.T) {
	path := filepath.Join(t.TempDir(), "db.json")
	var stdout, stderr bytes.Buffer
	input := strings.NewReader("MPUSH arr one\nMPUSH arr two\nMPRINT arr\nMGET arr 9\nEXIT\n")
	code := run([]string{"--file", path}, input, &stdout, &stderr)
	require.Equal(t, 0, code)
	require.Contains(t, stdout.String(), "-> one")
	require.Contains(t, stdout.String(), "-> two")
	require.Contains(t, stdout.String(), "-> [one, two]")
	require.Contains(t, stdout.String(), "-> ERROR:")
	require.Empty(t, stderr.String())

	stdout.Reset()
	code = run([]string{"--file", path, "--query", "MPRINT arr"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 0, code)
	require.Equal(t, "-> [one, two]\n", stdout.String())
}

func TestRunBadDatabase(t *testing.T) {
	path := filepath.Join(t.TempDir(), "bad.bin")
	require.NoError(t, os.WriteFile(path, []byte("garbage"), 0o644))
	var stdout, stderr bytes.Buffer
	code := run([]string{"--file", path, "--query", "MCREATE arr"}, strings.NewReader(""), &stdout, &stderr)
	require.Equal(t, 1, code)
	require.Contains(t, stderr.String(), "-> ERROR:")
}
