package structures_test

import (
	"testing"

	"github.com/stretchr/testify/assert"
	"github.com/stretchr/testify/require"

	structures "lab3/task1/go"
)

func TestArrayOperations(t *testing.T) {
	array := structures.NewArray[string](1)
	require.True(t, array.Empty())
	require.Equal(t, 0, array.Len())
	require.Equal(t, 1, array.Capacity())

	array.PushBack("a")
	array.PushBack("b")
	require.Equal(t, 2, array.Len())
	require.GreaterOrEqual(t, array.Capacity(), 2)

	require.True(t, array.InsertAt(0, "z"))
	require.True(t, array.InsertAt(array.Len(), "tail"))
	require.False(t, array.InsertAt(99, "bad"))
	require.Equal(t, []string{"z", "a", "b", "tail"}, array.Slice())

	value, ok := array.GetAt(1)
	require.True(t, ok)
	require.Equal(t, "a", value)
	_, ok = array.GetAt(99)
	require.False(t, ok)
	value, err := array.At(2)
	require.NoError(t, err)
	require.Equal(t, "b", value)
	_, err = array.At(99)
	require.ErrorIs(t, err, structures.ErrIndex)

	require.True(t, array.SetAt(2, "B"))
	require.False(t, array.SetAt(99, "bad"))
	require.Equal(t, []string{"z", "a", "B", "tail"}, array.Slice())

	removed, ok := array.RemoveAt(1)
	require.True(t, ok)
	require.Equal(t, "a", removed)
	_, ok = array.RemoveAt(99)
	require.False(t, ok)
	require.Equal(t, []string{"z", "B", "tail"}, array.Slice())
	require.Equal(t, "[z, B, tail]", array.String())

	array.Clear()
	require.True(t, array.Empty())
	require.Equal(t, 0, array.Len())
	require.Equal(t, []string{}, array.Slice())
	require.Equal(t, "[]", array.String())
}

func TestArrayZeroValue(t *testing.T) {
	var array structures.Array[int]
	require.Equal(t, 0, array.Capacity())
	array.PushBack(1)
	array.PushBack(2)
	require.Equal(t, []int{1, 2}, array.Slice())
	require.Equal(t, 2, array.Len())
}

func TestArraySerialization(t *testing.T) {
	source := structures.NewArray[string](2)
	source.PushBack("one")
	source.PushBack("two")
	source.InsertAt(1, "middle")

	target := structures.NewArray[string](1)
	binaryRoundTrip(t, source, target)
	require.Equal(t, source.Slice(), target.Slice())

	var fromJSON structures.Array[string]
	jsonRoundTrip(t, source, &fromJSON)
	require.Equal(t, source.Slice(), fromJSON.Slice())

	var emptyJSON structures.Array[string]
	jsonRoundTrip(t, structures.NewArray[string](4), &emptyJSON)
	require.True(t, emptyJSON.Empty())

	intSource := structures.NewArray[int](2)
	intSource.PushBack(-10)
	intSource.PushBack(20)
	intTarget := structures.NewArray[int](1)
	binaryRoundTrip(t, intSource, intTarget)
	require.Equal(t, intSource.Slice(), intTarget.Slice())

	require.Equal(t, "Array", source.TypeName())
	var _ structures.Container = source
	assert.NotNil(t, any(source))
}
