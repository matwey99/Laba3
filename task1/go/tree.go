package structures

import (
	"encoding/json"
	"fmt"
	"strings"

	serialization "lab3/task3/go/serialization"
)

// CompleteBinaryTree stores nodes in level order.
type CompleteBinaryTree[T comparable] struct {
	nodes []*T
	size  int
}

func NewCompleteBinaryTree[T comparable]() *CompleteBinaryTree[T] {
	return &CompleteBinaryTree[T]{}
}

func (t *CompleteBinaryTree[T]) Insert(value T) {
	copyValue := value
	t.nodes = append(t.nodes, &copyValue)
	t.size++
}

func (t *CompleteBinaryTree[T]) BuildFromLevelOrder(nodes []*T) {
	t.nodes = append([]*T(nil), nodes...)
	for len(t.nodes) > 0 && t.nodes[len(t.nodes)-1] == nil {
		t.nodes = t.nodes[:len(t.nodes)-1]
	}
	t.size = 0
	for _, node := range t.nodes {
		if node != nil {
			t.size++
		}
	}
}

func (t *CompleteBinaryTree[T]) Search(value T) bool {
	for _, node := range t.nodes {
		if node != nil && *node == value {
			return true
		}
	}
	return false
}

func (t *CompleteBinaryTree[T]) Get(index int) (T, bool) {
	var zero T
	if index < 0 || index >= len(t.nodes) || t.nodes[index] == nil {
		return zero, false
	}
	return *t.nodes[index], true
}

func (t *CompleteBinaryTree[T]) At(index int) *T {
	if index < 0 || index >= len(t.nodes) {
		return nil
	}
	return t.nodes[index]
}

func (t *CompleteBinaryTree[T]) LastIndex() int {
	for i := len(t.nodes); i > 0; i-- {
		if t.nodes[i-1] != nil {
			return i - 1
		}
	}
	return 0
}

func (t *CompleteBinaryTree[T]) IsComplete() bool {
	if t.size == 0 {
		return true
	}
	last := t.LastIndex()
	for i := 0; i <= last && i < len(t.nodes); i++ {
		if t.nodes[i] == nil {
			return false
		}
		if i > 0 && t.nodes[(i-1)/2] == nil {
			return false
		}
	}
	return true
}

func (t *CompleteBinaryTree[T]) IsFull() bool {
	for i, node := range t.nodes {
		left := 2*i + 1
		right := 2*i + 2
		hasLeft := left < len(t.nodes) && t.nodes[left] != nil
		hasRight := right < len(t.nodes) && t.nodes[right] != nil
		if node == nil {
			if hasLeft || hasRight {
				return false
			}
			continue
		}
		if hasLeft != hasRight {
			return false
		}
	}
	return true
}

func (t *CompleteBinaryTree[T]) Height() int { return t.heightAt(0) }

func (t *CompleteBinaryTree[T]) heightAt(index int) int {
	if index < 0 || index >= len(t.nodes) || t.nodes[index] == nil {
		return 0
	}
	left := t.heightAt(2*index + 1)
	right := t.heightAt(2*index + 2)
	if left > right {
		return left + 1
	}
	return right + 1
}

func (t *CompleteBinaryTree[T]) inorderAt(index int, result *[]T) {
	if index < 0 || index >= len(t.nodes) || t.nodes[index] == nil {
		return
	}
	t.inorderAt(2*index+1, result)
	*result = append(*result, *t.nodes[index])
	t.inorderAt(2*index+2, result)
}

func (t *CompleteBinaryTree[T]) preorderAt(index int, result *[]T) {
	if index < 0 || index >= len(t.nodes) || t.nodes[index] == nil {
		return
	}
	*result = append(*result, *t.nodes[index])
	t.preorderAt(2*index+1, result)
	t.preorderAt(2*index+2, result)
}

func (t *CompleteBinaryTree[T]) postorderAt(index int, result *[]T) {
	if index < 0 || index >= len(t.nodes) || t.nodes[index] == nil {
		return
	}
	t.postorderAt(2*index+1, result)
	t.postorderAt(2*index+2, result)
	*result = append(*result, *t.nodes[index])
}

func (t *CompleteBinaryTree[T]) Inorder() []T {
	result := make([]T, 0, t.size)
	t.inorderAt(0, &result)
	return result
}

func (t *CompleteBinaryTree[T]) Preorder() []T {
	result := make([]T, 0, t.size)
	t.preorderAt(0, &result)
	return result
}

func (t *CompleteBinaryTree[T]) Postorder() []T {
	result := make([]T, 0, t.size)
	t.postorderAt(0, &result)
	return result
}

func (t *CompleteBinaryTree[T]) BFS() []T {
	result := make([]T, 0, t.size)
	for _, node := range t.nodes {
		if node != nil {
			result = append(result, *node)
		}
	}
	return result
}

func (t *CompleteBinaryTree[T]) LevelOrder() []*T {
	return append([]*T(nil), t.nodes...)
}

func (t *CompleteBinaryTree[T]) Len() int { return t.size }

func (t *CompleteBinaryTree[T]) Empty() bool { return t.size == 0 }

func (t *CompleteBinaryTree[T]) Clear() {
	t.nodes = nil
	t.size = 0
}

func (t *CompleteBinaryTree[T]) TypeName() string { return "CompleteBinaryTree" }

func (t *CompleteBinaryTree[T]) String() string {
	parts := make([]string, 0, len(t.nodes))
	for _, node := range t.nodes {
		if node == nil {
			parts = append(parts, "#")
		} else {
			parts = append(parts, fmt.Sprint(*node))
		}
	}
	return "[" + strings.Join(parts, ", ") + "]"
}

type treeJSON[T comparable] struct {
	Nodes []*T `json:"nodes"`
}

func (t *CompleteBinaryTree[T]) MarshalJSON() ([]byte, error) {
	return json.Marshal(treeJSON[T]{Nodes: t.nodes})
}

func (t *CompleteBinaryTree[T]) UnmarshalJSON(data []byte) error {
	var payload treeJSON[T]
	if err := serialization.UnmarshalJSON(data, &payload); err != nil {
		return err
	}
	restored := NewCompleteBinaryTree[T]()
	restored.BuildFromLevelOrder(payload.Nodes)
	*t = *restored
	return nil
}

func (t *CompleteBinaryTree[T]) WriteBinary(w *serialization.BinaryWriter) {
	w.WriteU64(uint64(len(t.nodes)))
	for _, node := range t.nodes {
		w.WriteBool(node != nil)
		if node != nil {
			writeValue(w, *node)
		}
	}
}

func (t *CompleteBinaryTree[T]) ReadBinary(r *serialization.BinaryReader) error {
	count := r.U64()
	if r.Err() != nil {
		return r.Err()
	}
	if count > 100_000_000 {
		return ErrInvalidData
	}
	restored := NewCompleteBinaryTree[T]()
	nodes := make([]*T, 0, int(count))
	for i := uint64(0); i < count; i++ {
		if !r.Bool() {
			if r.Err() != nil {
				return r.Err()
			}
			nodes = append(nodes, nil)
			continue
		}
		value, err := readValue[T](r)
		if err != nil {
			return err
		}
		copyValue := value
		nodes = append(nodes, &copyValue)
	}
	restored.BuildFromLevelOrder(nodes)
	*t = *restored
	return nil
}

var _ Container = (*CompleteBinaryTree[string])(nil)
var _ BinarySerializable = (*CompleteBinaryTree[string])(nil)
