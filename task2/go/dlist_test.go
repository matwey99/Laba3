package structures_test

import (
	"testing"

	"github.com/stretchr/testify/require"

	structures "lab3/task1/go"
)

func TestDoublyLinkedListOperations(t *testing.T) {
	list := structures.NewDoublyLinkedList[string]()
	require.True(t, list.Empty())
	_, err := list.Front()
	require.ErrorIs(t, err, structures.ErrEmpty)
	_, err = list.Back()
	require.ErrorIs(t, err, structures.ErrEmpty)
	require.Equal(t, "[]", list.String())
	_, err = list.PopFront()
	require.ErrorIs(t, err, structures.ErrEmpty)
	_, err = list.PopBack()
	require.ErrorIs(t, err, structures.ErrEmpty)
	_, err = list.RemoveBefore("x")
	require.ErrorIs(t, err, structures.ErrEmpty)
	_, err = list.RemoveAfter("x")
	require.ErrorIs(t, err, structures.ErrEmpty)

	list.PushBack("b")
	list.PushFront("a")
	list.PushBack("c")
	require.Equal(t, []string{"a", "b", "c"}, list.Slice())
	require.Equal(t, []string{"c", "b", "a"}, list.SliceReverse())
	front, err := list.Front()
	require.NoError(t, err)
	require.Equal(t, "a", front)
	back, err := list.Back()
	require.NoError(t, err)
	require.Equal(t, "c", back)

	require.True(t, list.InsertBefore("b", "before-b"))
	require.True(t, list.InsertBefore("a", "new-head"))
	require.True(t, list.InsertAfter("b", "after-b"))
	require.True(t, list.InsertAfter("c", "after-c"))
	require.False(t, list.InsertBefore("missing", "x"))
	require.False(t, list.InsertAfter("missing", "x"))
	require.Equal(t,
		[]string{"new-head", "a", "before-b", "b", "after-b", "c", "after-c"},
		list.Slice())

	value, ok := list.Find("b")
	require.True(t, ok)
	require.Equal(t, "b", *value)
	_, ok = list.Find("missing")
	require.False(t, ok)
	value, ok = list.FindIf(func(item string) bool { return item == "c" })
	require.True(t, ok)
	require.Equal(t, "c", *value)
	_, ok = list.FindIf(func(item string) bool { return item == "none" })
	require.False(t, ok)
	got, ok := list.Get(1)
	require.True(t, ok)
	require.Equal(t, "a", got)
	_, ok = list.Get(99)
	require.False(t, ok)

	removed, err := list.RemoveBefore("b")
	require.NoError(t, err)
	require.Equal(t, "before-b", removed)
	_, err = list.RemoveBefore("new-head")
	require.ErrorIs(t, err, structures.ErrEmpty)
	removed, err = list.RemoveAfter("b")
	require.NoError(t, err)
	require.Equal(t, "after-b", removed)
	_, err = list.RemoveAfter("after-c")
	require.ErrorIs(t, err, structures.ErrEmpty)
	_, err = list.RemoveAfter("missing")
	require.ErrorIs(t, err, structures.ErrEmpty)
	removed, err = list.RemoveValue("a")
	require.NoError(t, err)
	require.Equal(t, "a", removed)
	_, err = list.RemoveValue("a")
	require.ErrorIs(t, err, structures.ErrEmpty)
	removed, err = list.RemoveValue("b")
	require.NoError(t, err)
	require.Equal(t, "b", removed)
	removed, err = list.RemoveIf(func(item string) bool { return item == "c" })
	require.NoError(t, err)
	require.Equal(t, "c", removed)
	require.Equal(t, []string{"new-head", "after-c"}, list.Slice())

	list.Reverse()
	require.Equal(t, []string{"after-c", "new-head"}, list.Slice())
	require.Equal(t, []string{"new-head", "after-c"}, list.SliceReverse())
	require.Equal(t, "[after-c <-> new-head]", list.String())
	require.Equal(t, "[new-head <-> after-c]", list.StringReverse())

	first, err := list.PopFront()
	require.NoError(t, err)
	require.Equal(t, "after-c", first)
	last, err := list.PopBack()
	require.NoError(t, err)
	require.Equal(t, "new-head", last)
	require.True(t, list.Empty())

	list.Clear()
	require.True(t, list.Empty())
	require.Equal(t, "DoublyLinkedList", list.TypeName())
}

func TestDoublyLinkedListSerialization(t *testing.T) {
	source := structures.NewDoublyLinkedList[string]()
	source.PushBack("one")
	source.PushBack("two")
	source.PushBack("three")

	target := structures.NewDoublyLinkedList[string]()
	binaryRoundTrip(t, source, target)
	require.Equal(t, source.Slice(), target.Slice())
	require.Equal(t, source.SliceReverse(), target.SliceReverse())

	var fromJSON structures.DoublyLinkedList[string]
	jsonRoundTrip(t, source, &fromJSON)
	require.Equal(t, source.Slice(), fromJSON.Slice())

	var zero structures.DoublyLinkedList[int]
	zero.PushBack(7)
	require.Equal(t, []int{7}, zero.Slice())
}
