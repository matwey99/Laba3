package structures_test

import (
	"testing"

	"github.com/stretchr/testify/require"

	structures "lab3/task1/go"
)

func TestSinglyLinkedListOperations(t *testing.T) {
	list := structures.NewSinglyLinkedList[string]()
	require.True(t, list.Empty())
	_, err := list.Front()
	require.ErrorIs(t, err, structures.ErrEmpty)
	_, err = list.Back()
	require.ErrorIs(t, err, structures.ErrEmpty)
	require.Equal(t, 0, list.Len())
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

	removed, err := list.RemoveBefore("before-b")
	require.NoError(t, err)
	require.Equal(t, "a", removed)
	require.Equal(t, []string{"new-head", "before-b", "b", "after-b", "c", "after-c"}, list.Slice())
	_, err = list.RemoveBefore("a")
	require.ErrorIs(t, err, structures.ErrEmpty)
	removed, err = list.RemoveAfter("c")
	require.NoError(t, err)
	require.Equal(t, "after-c", removed)
	_, err = list.RemoveAfter("after-c")
	require.ErrorIs(t, err, structures.ErrEmpty)
	removed, err = list.RemoveValue("after-b")
	require.NoError(t, err)
	require.Equal(t, "after-b", removed)
	_, err = list.RemoveValue("after-b")
	require.ErrorIs(t, err, structures.ErrEmpty)
	removed, err = list.RemoveIf(func(item string) bool { return item == "before-b" })
	require.NoError(t, err)
	require.Equal(t, "before-b", removed)
	require.Equal(t, []string{"new-head", "b", "c"}, list.Slice())

	first, err := list.PopFront()
	require.NoError(t, err)
	require.Equal(t, "new-head", first)
	last, err := list.PopBack()
	require.NoError(t, err)
	require.Equal(t, "c", last)
	require.Equal(t, []string{"b"}, list.Slice())

	list.Reverse()
	require.Equal(t, []string{"b"}, list.Slice())
	require.Equal(t, "[b]", list.String())
	require.Equal(t, "[b]", list.StringReverse())
	require.Equal(t, []string{"b"}, list.SliceReverse())

	second := structures.NewSinglyLinkedList[string]()
	second.PushBack("first")
	second.PushBack("second")
	require.Equal(t, []string{"first", "second"}, second.Slice())
	removed, err = second.RemoveBefore("second")
	require.NoError(t, err)
	require.Equal(t, "first", removed)
	require.Equal(t, []string{"second"}, second.Slice())

	list.Clear()
	require.True(t, list.Empty())
	require.Equal(t, "[]", list.String())
	require.Equal(t, "SinglyLinkedList", list.TypeName())
}

func TestSinglyLinkedListSerialization(t *testing.T) {
	source := structures.NewSinglyLinkedList[string]()
	source.PushBack("one")
	source.PushBack("two")
	source.PushBack("three")

	target := structures.NewSinglyLinkedList[string]()
	binaryRoundTrip(t, source, target)
	require.Equal(t, source.Slice(), target.Slice())

	var fromJSON structures.SinglyLinkedList[string]
	jsonRoundTrip(t, source, &fromJSON)
	require.Equal(t, source.Slice(), fromJSON.Slice())

	var empty structures.SinglyLinkedList[string]
	jsonRoundTrip(t, structures.NewSinglyLinkedList[string](), &empty)
	require.True(t, empty.Empty())

	var zero structures.SinglyLinkedList[int]
	zero.PushBack(7)
	require.Equal(t, []int{7}, zero.Slice())
}
