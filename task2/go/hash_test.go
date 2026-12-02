package structures_test

import (
	"fmt"
	"strings"
	"testing"

	"github.com/stretchr/testify/require"

	structures "lab3/task1/go"
)

func TestHashFunctions(t *testing.T) {
	require.Equal(t, structures.KeyToInt("abc"), structures.KeyToInt("abc"))
	require.Less(t, structures.HashDivision("abc", 7), 7)
	require.GreaterOrEqual(t, structures.HashDivision("abc", 7), 0)
	require.Less(t, structures.HashMultiplication("abc", 7), 7)
	require.Panics(t, func() { structures.HashDivision("abc", 0) })
	require.Panics(t, func() { structures.HashMultiplication("abc", 0) })
}

func TestChainedHashTableOperations(t *testing.T) {
	_, err := structures.NewChainedHashTableWithLoad[string](4, 0)
	require.Error(t, err)
	_, err = structures.NewChainedHashTableWithLoad[string](4, 1.5)
	require.Error(t, err)

	table := structures.NewChainedHashTable[string](2)
	require.True(t, table.Empty())
	require.Equal(t, 0, table.Len())
	require.Equal(t, 2, table.BucketCount())
	require.True(t, table.Insert("one", "1"))
	require.True(t, table.Insert("two", "2"))
	require.False(t, table.Insert("one", "duplicate"))
	require.True(t, table.Contains("one"))
	require.False(t, table.Contains("three"))

	value, ok := table.Get("one")
	require.True(t, ok)
	require.Equal(t, "1", value)
	_, ok = table.Get("three")
	require.False(t, ok)
	pointer, ok := table.GetPtr("two")
	require.True(t, ok)
	require.Equal(t, "2", *pointer)
	_, ok = table.GetPtr("three")
	require.False(t, ok)

	table.Set("one", "11")
	table.Set("three", "3")
	require.Equal(t, 3, table.Len())
	require.Equal(t, 4, table.BucketCount())
	require.Greater(t, table.LoadFactor(), 0.0)
	require.True(t, table.Remove("two"))
	require.False(t, table.Remove("two"))
	require.Equal(t, 2, table.Len())
	require.Contains(t, table.String(), "one: 11")

	for i := 0; i < 30; i++ {
		table.Set(fmt.Sprintf("key%d", i), fmt.Sprintf("value%d", i))
	}
	require.Equal(t, 32, table.Len())
	require.GreaterOrEqual(t, table.BucketCount(), 16)
	for i := 0; i < 30; i++ {
		value, ok := table.Get(fmt.Sprintf("key%d", i))
		require.True(t, ok)
		require.Equal(t, fmt.Sprintf("value%d", i), value)
	}

	var fromJSON structures.ChainedHashTable[string]
	jsonRoundTrip(t, table, &fromJSON)
	require.Equal(t, table.Len(), fromJSON.Len())
	value, ok = fromJSON.Get("key7")
	require.True(t, ok)
	require.Equal(t, "value7", value)

	target := structures.NewChainedHashTable[string](1)
	binaryRoundTrip(t, table, target)
	require.Equal(t, table.Len(), target.Len())
	require.True(t, target.Contains("key7"))

	var zero structures.ChainedHashTable[int]
	zero.Set("x", 1)
	valueInt, ok := zero.Get("x")
	require.True(t, ok)
	require.Equal(t, 1, valueInt)

	table.Clear()
	require.True(t, table.Empty())
	require.Equal(t, 0, table.Len())
	require.Equal(t, "ChainedHashTable", table.TypeName())
}

func TestCuckooHashTableOperations(t *testing.T) {
	_, err := structures.NewCuckooHashTableWithLoad[string](4, 0)
	require.Error(t, err)
	_, err = structures.NewCuckooHashTableWithLoad[string](4, 1.0)
	require.Error(t, err)

	table := structures.NewCuckooHashTable[string](4)
	require.True(t, table.Empty())
	require.True(t, table.Insert("a", "1"))
	require.True(t, table.Insert("b", "2"))
	require.False(t, table.Insert("a", "duplicate"))
	require.True(t, table.Contains("a"))
	require.False(t, table.Contains("missing"))
	value, ok := table.Get("a")
	require.True(t, ok)
	require.Equal(t, "1", value)
	_, ok = table.Get("missing")
	require.False(t, ok)
	pointer, ok := table.GetPtr("b")
	require.True(t, ok)
	require.Equal(t, "2", *pointer)
	_, ok = table.GetPtr("missing")
	require.False(t, ok)
	table.Set("a", "11")
	value, ok = table.Get("a")
	require.True(t, ok)
	require.Equal(t, "11", value)

	for i := 0; i < 60; i++ {
		table.Set(fmt.Sprintf("k%d", i), fmt.Sprintf("v%d", i))
	}
	require.Equal(t, 62, table.Len())
	require.GreaterOrEqual(t, table.BucketCount(), 4)
	require.LessOrEqual(t, table.LoadFactor(), 1.0)
	for i := 0; i < 60; i++ {
		value, ok := table.Get(fmt.Sprintf("k%d", i))
		require.True(t, ok)
		require.Equal(t, fmt.Sprintf("v%d", i), value)
	}
	require.True(t, table.Remove("k0"))
	require.False(t, table.Remove("k0"))
	require.Equal(t, 61, table.Len())
	require.False(t, table.Contains("k0"))
	require.True(t, strings.HasPrefix(table.String(), "{"))

	var fromJSON structures.CuckooHashTable[string]
	jsonRoundTrip(t, table, &fromJSON)
	require.Equal(t, table.Len(), fromJSON.Len())
	value, ok = fromJSON.Get("k1")
	require.True(t, ok)
	require.Equal(t, "v1", value)

	target := structures.NewCuckooHashTable[string](2)
	binaryRoundTrip(t, table, target)
	require.Equal(t, table.Len(), target.Len())
	require.True(t, target.Contains("k1"))

	var zero structures.CuckooHashTable[int]
	zero.Set("x", 1)
	valueInt, ok := zero.Get("x")
	require.True(t, ok)
	require.Equal(t, 1, valueInt)

	table.Clear()
	require.True(t, table.Empty())
	require.Equal(t, "CuckooHashTable", table.TypeName())
}
