package structures_test

import (
	"testing"

	"github.com/stretchr/testify/require"

	structures "lab3/task1/go"
)

func strPtr(value string) *string { return &value }

func TestCompleteBinaryTreeOperations(t *testing.T) {
	tree := structures.NewCompleteBinaryTree[string]()
	require.True(t, tree.Empty())
	require.True(t, tree.IsComplete())
	require.True(t, tree.IsFull())
	require.Equal(t, 0, tree.Height())
	require.Equal(t, 0, tree.LastIndex())
	require.False(t, tree.Search("x"))
	require.Nil(t, tree.At(0))

	tree.Insert("a")
	tree.Insert("b")
	tree.Insert("c")
	require.Equal(t, 3, tree.Len())
	require.True(t, tree.IsComplete())
	require.True(t, tree.IsFull())
	require.Equal(t, 2, tree.Height())
	require.Equal(t, 2, tree.LastIndex())
	require.True(t, tree.Search("b"))
	require.False(t, tree.Search("z"))
	value, ok := tree.Get(1)
	require.True(t, ok)
	require.Equal(t, "b", value)
	_, ok = tree.Get(99)
	require.False(t, ok)
	require.NotNil(t, tree.At(2))
	require.Nil(t, tree.At(99))
	require.Equal(t, []string{"b", "a", "c"}, tree.Inorder())
	require.Equal(t, []string{"a", "b", "c"}, tree.Preorder())
	require.Equal(t, []string{"b", "c", "a"}, tree.Postorder())
	require.Equal(t, []string{"a", "b", "c"}, tree.BFS())
	require.Equal(t, "[a, b, c]", tree.String())

	tree.Insert("d")
	require.True(t, tree.IsComplete())
	require.False(t, tree.IsFull())
	require.Equal(t, 3, tree.Height())

	incomplete := structures.NewCompleteBinaryTree[string]()
	incomplete.BuildFromLevelOrder([]*string{
		strPtr("a"), strPtr("b"), strPtr("c"), nil, strPtr("e"),
	})
	require.False(t, incomplete.IsComplete())
	require.False(t, incomplete.IsFull())
	require.Equal(t, 4, incomplete.Len())
	require.Equal(t, 3, incomplete.Height())
	require.Equal(t, 4, incomplete.LastIndex())
	require.Equal(t, []string{"a", "b", "c", "e"}, incomplete.BFS())
	require.Equal(t, []string{"b", "e", "a", "c"}, incomplete.Inorder())
	require.Equal(t, []string{"a", "b", "e", "c"}, incomplete.Preorder())
	require.Equal(t, []string{"e", "b", "c", "a"}, incomplete.Postorder())
	require.Equal(t, "[a, b, c, #, e]", incomplete.String())

	broken := structures.NewCompleteBinaryTree[string]()
	broken.BuildFromLevelOrder([]*string{strPtr("a"), nil, strPtr("c")})
	require.False(t, broken.IsComplete())
	require.False(t, broken.IsFull())
	require.Equal(t, 2, broken.Len())

	trailing := structures.NewCompleteBinaryTree[string]()
	trailing.BuildFromLevelOrder([]*string{strPtr("a"), nil, nil})
	require.True(t, trailing.IsComplete())
	require.True(t, trailing.IsFull())
	require.Equal(t, 1, trailing.Len())
	require.Equal(t, 1, len(trailing.LevelOrder()))

	var fromJSON structures.CompleteBinaryTree[string]
	jsonRoundTrip(t, incomplete, &fromJSON)
	require.Equal(t, incomplete.Len(), fromJSON.Len())
	require.Equal(t, incomplete.Inorder(), fromJSON.Inorder())
	require.Equal(t, incomplete.LevelOrder(), fromJSON.LevelOrder())

	target := structures.NewCompleteBinaryTree[string]()
	binaryRoundTrip(t, incomplete, target)
	require.Equal(t, incomplete.Len(), target.Len())
	require.Equal(t, incomplete.Inorder(), target.Inorder())

	tree.Clear()
	require.True(t, tree.Empty())
	require.Equal(t, "CompleteBinaryTree", tree.TypeName())

	var zero structures.CompleteBinaryTree[int]
	zero.Insert(1)
	zero.Insert(2)
	require.Equal(t, []int{1, 2}, zero.BFS())
}
