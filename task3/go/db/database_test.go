package db_test

import (
	"bytes"
	"os"
	"path/filepath"
	"strings"
	"testing"

	"github.com/stretchr/testify/require"

	"lab3/task3/go/db"
)

func exec(t *testing.T, database *db.Database, query, expected string) {
	t.Helper()
	actual, err := database.Execute(query)
	require.NoError(t, err, "query %q", query)
	require.Equal(t, expected, actual, "query %q", query)
}

func TestDatabaseCommands(t *testing.T) {
	database := db.New()
	require.Contains(t, mustExec(t, database, "HELP"), "commands:")

	_, err := database.Execute("")
	require.Error(t, err)
	_, err = database.Execute("UNKNOWN")
	require.Error(t, err)
	_, err = database.Execute("MGET absent 0")
	require.Error(t, err)

	exec(t, database, "MCREATE arr 2", "OK")
	exec(t, database, "MPUSH arr a", "a")
	exec(t, database, "MPUSH arr b", "b")
	exec(t, database, "MINSERT arr 1 x", "x")
	exec(t, database, "MGET arr 1", "x")
	exec(t, database, "MSET arr 1 y", "y")
	exec(t, database, "MLEN arr", "3")
	exec(t, database, "MPRINT arr", "[a, y, b]")
	exec(t, database, "PRINT arr", "[a, y, b]")
	exec(t, database, "MDEL arr 1", "y")
	exec(t, database, "MPRINT arr", "[a, b]")
	_, err = database.Execute("MDEL arr 9")
	require.Error(t, err)
	_, err = database.Execute("MPUSH arr")
	require.Error(t, err)
	_, err = database.Execute("FPUSHHEAD arr x")
	require.Error(t, err)
	require.True(t, database.Changed())
	require.Equal(t, 1, database.RecordCount())
	require.Equal(t, []string{"arr"}, database.Names())

	exec(t, database, "FCREATE fl", "OK")
	exec(t, database, "FPUSHHEAD fl b", "b")
	exec(t, database, "FPUSHHEAD fl a", "a")
	exec(t, database, "FPUSHTAIL fl c", "c")
	exec(t, database, "FPUSHBEFORE fl b x", "x")
	exec(t, database, "FPUSHAFTER fl b y", "y")
	exec(t, database, "FGET fl 2", "b")
	exec(t, database, "FFIND fl y", "TRUE")
	exec(t, database, "FFIND fl z", "FALSE")
	exec(t, database, "FDELBEFORE fl b", "x")
	exec(t, database, "FDELAFTER fl b", "y")
	exec(t, database, "FDELVAL fl b", "b")
	exec(t, database, "FREVERSE fl", "OK")
	exec(t, database, "FPRINT fl", "[c -> a]")
	exec(t, database, "FDELHEAD fl", "c")
	exec(t, database, "FDELTAIL fl", "a")
	exec(t, database, "FPRINT fl", "[]")
	_, err = database.Execute("FDELHEAD fl")
	require.Error(t, err)
	_, err = database.Execute("FGET fl 0")
	require.Error(t, err)
	_, err = database.Execute("FPUSHBEFORE fl missing x")
	require.Error(t, err)

	exec(t, database, "LCREATE ll", "OK")
	exec(t, database, "LPUSHTAIL ll a", "a")
	exec(t, database, "LPUSHTAIL ll b", "b")
	exec(t, database, "LPUSHBEFORE ll b x", "x")
	exec(t, database, "LPUSHAFTER ll b y", "y")
	exec(t, database, "LGET ll 2", "b")
	exec(t, database, "LPRINTREV ll", "[y <-> b <-> x <-> a]")
	exec(t, database, "LDELBEFORE ll b", "x")
	exec(t, database, "LDELAFTER ll b", "y")
	exec(t, database, "LDELVAL ll b", "b")
	exec(t, database, "LPRINT ll", "[a]")
	exec(t, database, "LREVERSE ll", "OK")
	exec(t, database, "LPRINT ll", "[a]")
	exec(t, database, "LDELHEAD ll", "a")
	_, err = database.Execute("LDELTAIL ll")
	require.Error(t, err)
	_, err = database.Execute("LGET ll 5")
	require.Error(t, err)
	exec(t, database, "LPRINTREV ll", "[]")

	exec(t, database, "SPUSH st one", "one")
	exec(t, database, "SPUSH st two", "two")
	exec(t, database, "SPEEK st", "two")
	exec(t, database, "SPOP st", "two")
	exec(t, database, "SPRINT st", "top -> [one]")
	exec(t, database, "SPOP st", "one")
	_, err = database.Execute("SPOP st")
	require.Error(t, err)
	_, err = database.Execute("SPEEK st")
	require.Error(t, err)

	exec(t, database, "QPUSH qu one", "one")
	exec(t, database, "QPUSH qu two", "two")
	exec(t, database, "QPEEK qu", "one")
	exec(t, database, "QPOP qu", "one")
	exec(t, database, "QPRINT qu", "front -> [two] -> back")
	exec(t, database, "QPOP qu", "two")
	_, err = database.Execute("QPOP qu")
	require.Error(t, err)
	_, err = database.Execute("QPEEK qu")
	require.Error(t, err)

	exec(t, database, "HCREATE ht 4", "OK")
	exec(t, database, "HSET ht key value", "value")
	exec(t, database, "HSET ht key updated", "updated")
	exec(t, database, "HGET ht key", "updated")
	exec(t, database, "HCONTAINS ht key", "TRUE")
	exec(t, database, "HCONTAINS ht missing", "FALSE")
	exec(t, database, "HLEN ht", "1")
	require.Contains(t, mustExec(t, database, "HSTAT ht"), "buckets=4")
	require.Contains(t, mustExec(t, database, "HPRINT ht"), "key: updated")
	exec(t, database, "HDEL ht key", "TRUE")
	_, err = database.Execute("HGET ht key")
	require.Error(t, err)
	_, err = database.Execute("HDEL ht key")
	require.Error(t, err)
	exec(t, database, "HSET ht persist value", "value")

	exec(t, database, "CCREATE ct 4", "OK")
	exec(t, database, "CSET ct key value", "value")
	exec(t, database, "CGET ct key", "value")
	exec(t, database, "CCONTAINS ct key", "TRUE")
	exec(t, database, "CLEN ct", "1")
	require.Contains(t, mustExec(t, database, "CSTAT ct"), "capacity=4")
	require.Contains(t, mustExec(t, database, "CPRINT ct"), "key: value")
	exec(t, database, "CDEL ct key", "TRUE")
	_, err = database.Execute("CDEL ct key")
	require.Error(t, err)
	_, err = database.Execute("CGET ct key")
	require.Error(t, err)

	exec(t, database, "TINSERT tree a", "a")
	exec(t, database, "TINSERT tree b", "b")
	exec(t, database, "TINSERT tree c", "c")
	exec(t, database, "TFIND tree b", "TRUE")
	exec(t, database, "TFIND tree z", "FALSE")
	exec(t, database, "TGET tree 1", "b")
	exec(t, database, "TISCOMPLETE tree", "TRUE")
	exec(t, database, "TISFULL tree", "TRUE")
	exec(t, database, "TINORDER tree", "b a c")
	exec(t, database, "TPREORDER tree", "a b c")
	exec(t, database, "TPOSTORDER tree", "b c a")
	exec(t, database, "TBFS tree", "a b c")
	exec(t, database, "TPRINT tree", "[a, b, c]")
	exec(t, database, "TBUILD tree2 1 2 3 # 5", "OK")
	exec(t, database, "TISCOMPLETE tree2", "FALSE")
	exec(t, database, "TISFULL tree2", "FALSE")
	exec(t, database, "TGET tree2 1", "2")
	exec(t, database, "TINORDER tree2", "2 5 1 3")
	_, err = database.Execute("TGET tree2 3")
	require.Error(t, err)
	_, err = database.Execute("TGET tree 99")
	require.Error(t, err)
	_, err = database.Execute("TINSERT tree")
	require.Error(t, err)

	exec(t, database, "MCREATE arr 2", "OK")
	_, err = database.Execute("HCREATE ht0 0")
	require.Error(t, err)
	exec(t, database, "FCREATE fl2", "OK")
	exec(t, database, "FPUSHTAIL fl2 x", "x")
	exec(t, database, "FPUSHTAIL fl2 y", "y")
}

func mustExec(t *testing.T, database *db.Database, query string) string {
	t.Helper()
	value, err := database.Execute(query)
	require.NoError(t, err)
	return value
}

func TestDatabaseFormats(t *testing.T) {
	directory := t.TempDir()
	database := db.New()
	exec(t, database, "MCREATE arr", "OK")
	exec(t, database, "MPUSH arr a", "a")
	exec(t, database, "MPUSH arr b", "b")
	exec(t, database, "FCREATE list", "OK")
	exec(t, database, "FPUSHTAIL list x", "x")
	exec(t, database, "FPUSHTAIL list y", "y")
	exec(t, database, "HCREATE hash 4", "OK")
	exec(t, database, "HSET hash key value", "value")
	exec(t, database, "TINSERT tree root", "root")
	exec(t, database, "TINSERT tree left", "left")

	binaryPath := filepath.Join(directory, "nested", "data.bin")
	require.NoError(t, database.Save(binaryPath, db.FormatBinary))
	binaryData, err := os.ReadFile(binaryPath)
	require.NoError(t, err)
	require.True(t, bytes.HasPrefix(binaryData, []byte("LR3DB")))
	require.False(t, database.Changed())

	loaded := db.New()
	require.NoError(t, loaded.Load(binaryPath, db.FormatBinary))
	require.Equal(t, database.RecordCount(), loaded.RecordCount())
	require.False(t, loaded.Changed())
	exec(t, loaded, "MGET arr 0", "a")
	exec(t, loaded, "FPRINT list", "[x -> y]")
	exec(t, loaded, "HGET hash key", "value")
	exec(t, loaded, "TINORDER tree", "left root")

	textPath := filepath.Join(directory, "data.json")
	require.NoError(t, database.Save(textPath, db.FormatText))
	textData, err := os.ReadFile(textPath)
	require.NoError(t, err)
	require.Contains(t, string(textData), `"format": "lr3-db"`)
	require.Contains(t, string(textData), `"type": "M"`)

	textLoaded := db.New()
	require.NoError(t, textLoaded.Load(textPath, db.FormatText))
	exec(t, textLoaded, "MPRINT arr", "[a, b]")
	exec(t, textLoaded, "TINORDER tree", "left root")

	autoJSON := filepath.Join(directory, "auto.json")
	require.NoError(t, database.Save(autoJSON, db.FormatAuto))
	autoData, err := os.ReadFile(autoJSON)
	require.NoError(t, err)
	require.True(t, len(autoData) > 0)
	require.Equal(t, byte('{'), autoData[0])

	autoBinary := filepath.Join(directory, "auto.bin")
	require.NoError(t, database.Save(autoBinary, db.FormatAuto))
	autoBinaryData, err := os.ReadFile(autoBinary)
	require.NoError(t, err)
	require.True(t, bytes.HasPrefix(autoBinaryData, []byte("LR3DB")))

	autoLoaded := db.New()
	require.NoError(t, autoLoaded.Load(autoJSON, db.FormatAuto))
	exec(t, autoLoaded, "MGET arr 1", "b")
	require.NoError(t, autoLoaded.Load(autoBinary, db.FormatAuto))
	exec(t, autoLoaded, "MGET arr 1", "b")

	emptyPath := filepath.Join(directory, "empty.bin")
	require.NoError(t, os.WriteFile(emptyPath, nil, 0o644))
	empty := db.New()
	require.NoError(t, empty.Load(emptyPath, db.FormatAuto))
	require.Equal(t, 0, empty.RecordCount())

	missing := db.New()
	exec(t, missing, "MCREATE gone", "OK")
	require.NoError(t, missing.Load(filepath.Join(directory, "missing.bin"), db.FormatAuto))
	require.Equal(t, 0, missing.RecordCount())
	require.False(t, missing.Changed())

	brokenPath := filepath.Join(directory, "broken.bin")
	require.NoError(t, os.WriteFile(brokenPath, []byte("not a database"), 0o644))
	broken := db.New()
	require.Error(t, broken.Load(brokenPath, db.FormatAuto))

	require.Error(t, broken.Load(binaryPath, db.FormatText))
	require.Error(t, broken.Load(textPath, db.FormatBinary))

	names := database.Names()
	require.Equal(t, []string{"arr", "hash", "list", "tree"}, names)
	database.Clear()
	require.Equal(t, 0, database.RecordCount())
	require.False(t, database.Changed())
}

func TestFormatParsing(t *testing.T) {
	formats := map[string]db.Format{
		"":       db.FormatAuto,
		"auto":   db.FormatAuto,
		"binary": db.FormatBinary,
		"bin":    db.FormatBinary,
		"text":   db.FormatText,
		"json":   db.FormatText,
	}
	for name, expected := range formats {
		actual, err := db.ParseFormat(name)
		require.NoError(t, err)
		require.Equal(t, expected, actual)
	}
	_, err := db.ParseFormat("xml")
	require.Error(t, err)
	require.Equal(t, "auto", db.FormatAuto.String())
	require.Equal(t, "binary", db.FormatBinary.String())
	require.Equal(t, "text", db.FormatText.String())
}

func TestMalformedText(t *testing.T) {
	directory := t.TempDir()
	path := filepath.Join(directory, "bad.json")
	require.NoError(t, os.WriteFile(path, []byte(`{"format":"wrong","version":1,"records":[]}`), 0o644))
	require.Error(t, db.New().Load(path, db.FormatText))

	path = filepath.Join(directory, "unknown.json")
	require.NoError(t, os.WriteFile(path, []byte(`{"format":"lr3-db","version":1,"records":[],"extra":1}`), 0o644))
	require.Error(t, db.New().Load(path, db.FormatText))

	path = filepath.Join(directory, "bad-type.json")
	require.NoError(t, os.WriteFile(path, []byte(`{"format":"lr3-db","version":1,"records":[{"type":"X","name":"x","data":{}}]}`), 0o644))
	require.Error(t, db.New().Load(path, db.FormatText))
}

func TestDatabaseSaveRoundTripText(t *testing.T) {
	path := filepath.Join(t.TempDir(), "db.txt")
	database := db.New()
	exec(t, database, "MCREATE arr", "OK")
	exec(t, database, "MPUSH arr value", "value")
	require.NoError(t, database.Save(path, db.FormatText))
	raw, err := os.ReadFile(path)
	require.NoError(t, err)
	require.True(t, strings.Contains(string(raw), `"name": "arr"`))
	loaded := db.New()
	require.NoError(t, loaded.Load(path, db.FormatText))
	exec(t, loaded, "MGET arr 0", "value")
}
