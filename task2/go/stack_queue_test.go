package structures_test

import (
	"testing"

	"github.com/stretchr/testify/require"

	structures "lab3/task1/go"
)

func TestStackOperations(t *testing.T) {
	stack := structures.NewStack[string]()
	require.True(t, stack.Empty())
	_, err := stack.Pop()
	require.ErrorIs(t, err, structures.ErrEmpty)
	_, err = stack.Top()
	require.ErrorIs(t, err, structures.ErrEmpty)

	stack.Push("one")
	stack.Push("two")
	require.Equal(t, 2, stack.Len())
	value, err := stack.Top()
	require.NoError(t, err)
	require.Equal(t, "two", value)
	value, err = stack.Peek()
	require.NoError(t, err)
	require.Equal(t, "two", value)
	require.Equal(t, "top -> [two -> one]", stack.String())

	value, err = stack.Pop()
	require.NoError(t, err)
	require.Equal(t, "two", value)
	value, err = stack.Pop()
	require.NoError(t, err)
	require.Equal(t, "one", value)
	require.True(t, stack.Empty())

	stack.Push("a")
	stack.Push("b")
	stack.Push("c")
	var fromJSON structures.Stack[string]
	jsonRoundTrip(t, stack, &fromJSON)
	require.Equal(t, 3, fromJSON.Len())
	value, err = fromJSON.Pop()
	require.NoError(t, err)
	require.Equal(t, "c", value)

	target := structures.NewStack[string]()
	binaryRoundTrip(t, stack, target)
	require.Equal(t, 3, target.Len())
	value, err = target.Pop()
	require.NoError(t, err)
	require.Equal(t, "c", value)

	stack.Clear()
	require.True(t, stack.Empty())
	require.Equal(t, "Stack", stack.TypeName())

	var zero structures.Stack[int]
	zero.Push(1)
	zero.Push(2)
	valueInt, err := zero.Pop()
	require.NoError(t, err)
	require.Equal(t, 2, valueInt)
}

func TestQueueOperations(t *testing.T) {
	queue := structures.NewQueue[string]()
	require.True(t, queue.Empty())
	_, err := queue.Pop()
	require.ErrorIs(t, err, structures.ErrEmpty)
	_, err = queue.Front()
	require.ErrorIs(t, err, structures.ErrEmpty)

	queue.Push("one")
	queue.Push("two")
	require.Equal(t, 2, queue.Len())
	value, err := queue.Front()
	require.NoError(t, err)
	require.Equal(t, "one", value)
	value, err = queue.Back()
	require.NoError(t, err)
	require.Equal(t, "two", value)
	value, err = queue.Peek()
	require.NoError(t, err)
	require.Equal(t, "one", value)
	require.Equal(t, "front -> [one -> two] -> back", queue.String())

	value, err = queue.Pop()
	require.NoError(t, err)
	require.Equal(t, "one", value)
	value, err = queue.Pop()
	require.NoError(t, err)
	require.Equal(t, "two", value)
	require.True(t, queue.Empty())

	queue.Push("a")
	queue.Push("b")
	queue.Push("c")
	var fromJSON structures.Queue[string]
	jsonRoundTrip(t, queue, &fromJSON)
	require.Equal(t, 3, fromJSON.Len())
	value, err = fromJSON.Pop()
	require.NoError(t, err)
	require.Equal(t, "a", value)

	target := structures.NewQueue[string]()
	binaryRoundTrip(t, queue, target)
	require.Equal(t, 3, target.Len())
	value, err = target.Pop()
	require.NoError(t, err)
	require.Equal(t, "a", value)

	queue.Clear()
	require.True(t, queue.Empty())
	require.Equal(t, "Queue", queue.TypeName())

	var zero structures.Queue[int]
	zero.Push(1)
	zero.Push(2)
	valueInt, err := zero.Pop()
	require.NoError(t, err)
	require.Equal(t, 1, valueInt)
}
