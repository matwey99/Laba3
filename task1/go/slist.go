package structures

import (
	"encoding/json"
	"fmt"
	"strings"

	serialization "lab3/task3/go/serialization"
)

type slNode[T comparable] struct {
	value T
	next  *slNode[T]
}

// SinglyLinkedList is a forward-linked list.
type SinglyLinkedList[T comparable] struct {
	head *slNode[T]
	tail *slNode[T]
	size int
}

func NewSinglyLinkedList[T comparable]() *SinglyLinkedList[T] {
	return &SinglyLinkedList[T]{}
}

func (l *SinglyLinkedList[T]) Len() int { return l.size }

func (l *SinglyLinkedList[T]) Empty() bool { return l.head == nil }

func (l *SinglyLinkedList[T]) TypeName() string { return "SinglyLinkedList" }

func (l *SinglyLinkedList[T]) PushFront(value T) {
	node := &slNode[T]{value: value, next: l.head}
	l.head = node
	if l.tail == nil {
		l.tail = node
	}
	l.size++
}

func (l *SinglyLinkedList[T]) PushBack(value T) {
	node := &slNode[T]{value: value}
	if l.tail == nil {
		l.head = node
	} else {
		l.tail.next = node
	}
	l.tail = node
	l.size++
}

func (l *SinglyLinkedList[T]) findNode(value T) *slNode[T] {
	for node := l.head; node != nil; node = node.next {
		if node.value == value {
			return node
		}
	}
	return nil
}

func (l *SinglyLinkedList[T]) Find(value T) (*T, bool) {
	node := l.findNode(value)
	if node == nil {
		return nil, false
	}
	return &node.value, true
}

func (l *SinglyLinkedList[T]) FindIf(predicate func(T) bool) (*T, bool) {
	for node := l.head; node != nil; node = node.next {
		if predicate(node.value) {
			return &node.value, true
		}
	}
	return nil, false
}

func (l *SinglyLinkedList[T]) InsertBefore(reference, value T) bool {
	if l.head == nil {
		return false
	}
	if l.head.value == reference {
		l.PushFront(value)
		return true
	}
	for node := l.head; node.next != nil; node = node.next {
		if node.next.value == reference {
			node.next = &slNode[T]{value: value, next: node.next}
			l.size++
			return true
		}
	}
	return false
}

func (l *SinglyLinkedList[T]) InsertAfter(reference, value T) bool {
	node := l.findNode(reference)
	if node == nil {
		return false
	}
	node.next = &slNode[T]{value: value, next: node.next}
	if node == l.tail {
		l.tail = node.next
	}
	l.size++
	return true
}

func (l *SinglyLinkedList[T]) PopFront() (T, error) {
	var zero T
	if l.head == nil {
		return zero, ErrEmpty
	}
	value := l.head.value
	l.head = l.head.next
	if l.head == nil {
		l.tail = nil
	}
	l.size--
	return value, nil
}

func (l *SinglyLinkedList[T]) PopBack() (T, error) {
	var zero T
	if l.head == nil {
		return zero, ErrEmpty
	}
	if l.head == l.tail {
		return l.PopFront()
	}
	previous := l.head
	for previous.next != l.tail {
		previous = previous.next
	}
	value := l.tail.value
	previous.next = nil
	l.tail = previous
	l.size--
	return value, nil
}

func (l *SinglyLinkedList[T]) RemoveBefore(reference T) (T, error) {
	var zero T
	if l.head == nil || l.head.value == reference {
		return zero, ErrEmpty
	}
	previous := l.head
	for previous.next != nil && previous.next.value != reference {
		previous = previous.next
	}
	if previous.next == nil {
		return zero, ErrEmpty
	}
	if previous == l.head {
		value := l.head.value
		l.head = l.head.next
		l.size--
		return value, nil
	}
	before := l.head
	for before.next != previous {
		before = before.next
	}
	value := previous.value
	before.next = previous.next
	l.size--
	return value, nil
}

func (l *SinglyLinkedList[T]) RemoveAfter(reference T) (T, error) {
	var zero T
	node := l.findNode(reference)
	if node == nil || node.next == nil {
		return zero, ErrEmpty
	}
	removed := node.next
	value := removed.value
	node.next = removed.next
	if removed == l.tail {
		l.tail = node
	}
	l.size--
	return value, nil
}

func (l *SinglyLinkedList[T]) RemoveValue(value T) (T, error) {
	return l.RemoveIf(func(item T) bool { return item == value })
}

func (l *SinglyLinkedList[T]) RemoveIf(predicate func(T) bool) (T, error) {
	var zero T
	var previous *slNode[T]
	for node := l.head; node != nil; node = node.next {
		if predicate(node.value) {
			if previous == nil {
				l.head = node.next
			} else {
				previous.next = node.next
			}
			if node == l.tail {
				l.tail = previous
			}
			l.size--
			return node.value, nil
		}
		previous = node
	}
	return zero, ErrEmpty
}

func (l *SinglyLinkedList[T]) Get(index int) (T, bool) {
	var zero T
	if index < 0 || index >= l.size {
		return zero, false
	}
	node := l.head
	for i := 0; i < index; i++ {
		node = node.next
	}
	return node.value, true
}

func (l *SinglyLinkedList[T]) Front() (T, error) {
	if l.head == nil {
		var zero T
		return zero, ErrEmpty
	}
	return l.head.value, nil
}

func (l *SinglyLinkedList[T]) Back() (T, error) {
	if l.tail == nil {
		var zero T
		return zero, ErrEmpty
	}
	return l.tail.value, nil
}

func (l *SinglyLinkedList[T]) Slice() []T {
	result := make([]T, 0, l.size)
	for node := l.head; node != nil; node = node.next {
		result = append(result, node.value)
	}
	return result
}

func (l *SinglyLinkedList[T]) SliceReverse() []T {
	values := l.Slice()
	for left, right := 0, len(values)-1; left < right; left, right = left+1, right-1 {
		values[left], values[right] = values[right], values[left]
	}
	return values
}

func (l *SinglyLinkedList[T]) Reverse() {
	if l.head == nil {
		return
	}
	oldHead := l.head
	var previous *slNode[T]
	for node := l.head; node != nil; {
		next := node.next
		node.next = previous
		previous = node
		node = next
	}
	l.head = previous
	l.tail = oldHead
}

func (l *SinglyLinkedList[T]) Clear() {
	l.head = nil
	l.tail = nil
	l.size = 0
}

func (l *SinglyLinkedList[T]) String() string {
	parts := make([]string, 0, l.size)
	for node := l.head; node != nil; node = node.next {
		parts = append(parts, fmt.Sprint(node.value))
	}
	return "[" + strings.Join(parts, " -> ") + "]"
}

func (l *SinglyLinkedList[T]) StringReverse() string {
	values := l.Slice()
	parts := make([]string, 0, len(values))
	for i := len(values) - 1; i >= 0; i-- {
		parts = append(parts, fmt.Sprint(values[i]))
	}
	return "[" + strings.Join(parts, " -> ") + "]"
}

type slistJSON[T comparable] struct {
	Items []T `json:"items"`
}

func (l *SinglyLinkedList[T]) MarshalJSON() ([]byte, error) {
	return json.Marshal(slistJSON[T]{Items: l.Slice()})
}

func (l *SinglyLinkedList[T]) UnmarshalJSON(data []byte) error {
	var payload slistJSON[T]
	if err := serialization.UnmarshalJSON(data, &payload); err != nil {
		return err
	}
	restored := NewSinglyLinkedList[T]()
	for _, item := range payload.Items {
		restored.PushBack(item)
	}
	*l = *restored
	return nil
}

func (l *SinglyLinkedList[T]) WriteBinary(w *serialization.BinaryWriter) {
	w.WriteU64(uint64(l.size))
	for node := l.head; node != nil; node = node.next {
		writeValue(w, node.value)
	}
}

func (l *SinglyLinkedList[T]) ReadBinary(r *serialization.BinaryReader) error {
	count := r.U64()
	if r.Err() != nil {
		return r.Err()
	}
	if count > 100_000_000 {
		return ErrInvalidData
	}
	restored := NewSinglyLinkedList[T]()
	for i := uint64(0); i < count; i++ {
		value, err := readValue[T](r)
		if err != nil {
			return err
		}
		restored.PushBack(value)
	}
	*l = *restored
	return nil
}

var _ Container = (*SinglyLinkedList[string])(nil)
var _ BinarySerializable = (*SinglyLinkedList[string])(nil)
