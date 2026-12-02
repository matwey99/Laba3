package db_test

import (
	"testing"

	"github.com/stretchr/testify/require"

	"lab3/task3/go/db"
)

func TestZeroDatabase(t *testing.T) {
	var database db.Database
	require.Equal(t, 0, database.RecordCount())
	require.Empty(t, database.Names())
	require.False(t, database.Changed())
	exec(t, &database, "MCREATE arr", "OK")
	exec(t, &database, "MPUSH arr x", "x")
	require.Equal(t, 1, database.RecordCount())
	database.Clear()
	require.Equal(t, 0, database.RecordCount())
}

func TestDatabaseCommandErrors(t *testing.T) {
	database := db.New()
	exec(t, database, "MCREATE arr 2", "OK")

	errorQueries := []string{
		"MPUSH", "MINSERT arr", "MINSERT arr 0", "MGET arr", "MSET arr",
		"MDEL arr", "MLEN", "MPRINT", "MCREATE arr x", "MCREATE arr 0",
		"MGET arr x", "MGET arr -1", "MINSERT arr -1 v", "MSET arr x v",
		"MDEL arr 99", "MSET arr 99 v", "MFOO arr",
	}
	for _, query := range errorQueries {
		_, err := database.Execute(query)
		require.Error(t, err, "query %q", query)
	}

	exec(t, database, "FCREATE fl", "OK")
	exec(t, database, "FPUSHHEAD fl x", "x")
	exec(t, database, "FPRINTREV fl", "[x]")
	listErrors := []string{
		"LCREATE fl", "HCREATE fl", "CCREATE fl",
		"FPUSHHEAD", "FPUSHBEFORE fl", "FPUSHBEFORE fl x", "FDELBEFORE fl x",
		"FDELAFTER fl x", "FDELVAL fl missing", "FGET fl x", "FGET fl 9",
		"FFIND fl", "FDELHEAD", "FFOO fl",
	}
	for _, query := range listErrors {
		_, err := database.Execute(query)
		require.Error(t, err, "query %q", query)
	}
	exec(t, database, "FDELHEAD fl", "x")

	stackErrors := []string{"SPUSH st", "SPOP st", "SPEEK st", "SPRINT st", "SFOO st"}
	for _, query := range stackErrors {
		_, err := database.Execute(query)
		require.Error(t, err, "query %q", query)
	}
	queueErrors := []string{"QPUSH qu", "QPOP qu", "QPEEK qu", "QPRINT qu", "QFOO qu"}
	for _, query := range queueErrors {
		_, err := database.Execute(query)
		require.Error(t, err, "query %q", query)
	}

	exec(t, database, "HCREATE ht 4", "OK")
	exec(t, database, "HSET ht key value", "value")
	hashErrors := []string{
		"HCREATE hx 0", "HCREATE hx -1", "HSET ht key", "HGET ht", "HDEL ht",
		"HCONTAINS ht", "HLEN", "HPRINT", "HSTAT", "HGET ht missing",
		"HDEL ht missing", "HFOO ht",
	}
	for _, query := range hashErrors {
		_, err := database.Execute(query)
		require.Error(t, err, "query %q", query)
	}
	exec(t, database, "CCREATE ct 4", "OK")
	exec(t, database, "CSET ct key value", "value")
	cuckooErrors := []string{
		"CCREATE cx 0", "CSET ct key", "CGET ct", "CDEL ct", "CCONTAINS ct",
		"CLEN", "CPRINT", "CSTAT", "CGET ct missing", "CDEL ct missing", "CFOO ct",
	}
	for _, query := range cuckooErrors {
		_, err := database.Execute(query)
		require.Error(t, err, "query %q", query)
	}

	exec(t, database, "TINSERT tree a", "a")
	treeErrors := []string{
		"TINSERT tree", "TBUILD tree", "TFIND tree", "TGET tree", "TGET tree x",
		"TGET tree 9", "TISCOMPLETE", "TISFULL", "TINORDER", "TPREORDER",
		"TPOSTORDER", "TBFS", "TPRINT", "TFOO tree",
	}
	for _, query := range treeErrors {
		_, err := database.Execute(query)
		require.Error(t, err, "query %q", query)
	}
	_, err := database.Execute("PRINT missing")
	require.Error(t, err)
	_, err = database.Execute("PRINT")
	require.Error(t, err)
	_, err = database.Execute("MFOO arr")
	require.Error(t, err)
	_, err = database.Execute("XCOMMAND")
	require.Error(t, err)

	exec(t, database, "TBUILD empty # #", "OK")
	exec(t, database, "TISCOMPLETE empty", "TRUE")
	exec(t, database, "TISFULL empty", "TRUE")
	exec(t, database, "TPRINT empty", "[]")
	exec(t, database, "TINORDER empty", "")
	exec(t, database, "TINORDER empty", "")
}
