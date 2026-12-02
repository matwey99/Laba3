package structures

import (
	"encoding/json"
	"fmt"
	"strings"

	serialization "lab3/task3/go/serialization"
)

type dlNode[T comparable] struct {
	value T
	prev  *dlNode[T]
	next  *dlNode[T]
}

// DoublyLinkedList is a doubly linked list.
type DoublyLinkedList[T comparable] struct {
	head *dlNode[T]
	tail *dlNode[T]
	size int
}

func NewDoublyLinkedList[T comparable]() *DoublyLinkedList[T] {
	return &DoublyLinkedList[T]{}
}

func (l *DoublyLinkedList[T]) Len() int { return l.size }

func (l *DoublyLinkedList[T]) Empty() bool { return l.head == nil }

func (l *DoublyLinkedList[T]) TypeName() string { return "DoublyLinkedList" }

func (l *DoublyLinkedList[T]) PushFront(value T) {
	node := &dlNode[T]{value: value, next: l.head}
	if l.head != nil {
		l.head.prev = node
	} else {
		l.tail = node
	}
	l.head = node
	l.size++
}

func (l *DoublyLinkedList[T]) PushBack(value T) {
	node := &dlNode[T]{value: value, prev: l.tail}
	if l.tail != nil {
		l.tail.next = node
	} else {
		l.head = node
	}
	l.tail = node
	l.size++
}

func (l *DoublyLinkedList[T]) findNode(value T) *dlNode[T] {
	for node := l.head; node != nil; node = node.next {
		if node.value == value {
			return node
		}
	}
	return nil
}

func (l *DoublyLinkedList[T]) Find(value T) (*T, bool) {
	node := l.findNode(value)
	if node == nil {
		return nil, false
	}
	return &node.value, true
}

func (l *DoublyLinkedList[T]) FindIf(predicate func(T) bool) (*T, bool) {
	for node := l.head; node != nil; node = node.next {
		if predicate(node.value) {
			return &node.value, true
		}
	}
	return nil, false
}

func (l *DoublyLinkedList[T]) InsertBefore(reference, value T) bool {
	target := l.findNode(reference)
	if target == nil {
		return false
	}
	node := &dlNode[T]{value: value, prev: target.prev, next: target}
	if target.prev != nil {
		target.prev.next = node
	} else {
		l.head = node
	}
	target.prev = node
	l.size++
	return true
}

func (l *DoublyLinkedList[T]) InsertAfter(reference, value T) bool {
	target := l.findNode(reference)
	if target == nil {
		return false
	}
	node := &dlNode[T]{value: value, prev: target, next: target.next}
	if target.next != nil {
		target.next.prev = node
	} else {
		l.tail = node
	}
	target.next = node
	l.size++
	return true
}

func (l *DoublyLinkedList[T]) removeNode(node *dlNode[T]) (T, error) {
	var zero T
	if node == nil {
		return zero, ErrEmpty
	}
	if node.prev != nil {
		node.prev.next = node.next
	} else {
		l.head = node.next
	}
	if node.next != nil {
		node.next.prev = node.prev
	} else {
		l.tail = node.prev
	}
	l.size--
	return node.value, nil
}

func (l *DoublyLinkedList[T]) PopFront() (T, error) { return l.removeNode(l.head) }

func (l *DoublyLinkedList[T]) PopBack() (T, error) { return l.removeNode(l.tail) }

func (l *DoublyLinkedList[T]) RemoveBefore(reference T) (T, error) {
	target := l.findNode(reference)
	if target == nil || target.prev == nil {
		var zero T
		return zero, ErrEmpty
	}
	return l.removeNode(target.prev)
}

func (l *DoublyLinkedList[T]) RemoveAfter(reference T) (T, error) {
	target := l.findNode(reference)
	if target == nil || target.next == nil {
		var zero T
		return zero, ErrEmpty
	}
	return l.removeNode(target.next)
}

func (l *DoublyLinkedList[T]) RemoveValue(value T) (T, error) {
	return l.RemoveIf(func(item T) bool { return item == value })
}

func (l *DoublyLinkedList[T]) RemoveIf(predicate func(T) bool) (T, error) {
	for node := l.head; node != nil; node = node.next {
		if predicate(node.value) {
			return l.removeNode(node)
		}
	}
	var zero T
	return zero, ErrEmpty
}

func (l *DoublyLinkedList[T]) Get(index int) (T, bool) {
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

func (l *DoublyLinkedList[T]) Front() (T, error) {
	if l.head == nil {
		var zero T
		return zero, ErrEmpty
	}
	return l.head.value, nil
}

func (l *DoublyLinkedList[T]) Back() (T, error) {
	if l.tail == nil {
		var zero T
		return zero, ErrEmpty
	}
	return l.tail.value, nil
}

func (l *DoublyLinkedList[T]) Slice() []T {
	result := make([]T, 0, l.size)
	for node := l.head; node != nil; node = node.next {
		result = append(result, node.value)
	}
	return result
}

func (l *DoublyLinkedList[T]) SliceReverse() []T {
	result := make([]T, 0, l.size)
	for node := l.tail; node != nil; node = node.prev {
		result = append(result, node.value)
	}
	return result
}

func (l *DoublyLinkedList[T]) Reverse() {
	for node := l.head; node != nil; {
		next := node.next
		node.prev, node.next = node.next, node.prev
		node = next
	}
	l.head, l.tail = l.tail, l.head
}

func (l *DoublyLinkedList[T]) Clear() {
	l.head = nil
	l.tail = nil
	l.size = 0
}

func (l *DoublyLinkedList[T]) String() string {
	parts := make([]string, 0, l.size)
	for node := l.head; node != nil; node = node.next {
		parts = append(parts, fmt.Sprint(node.value))
	}
	return "[" + strings.Join(parts, " <-> ") + "]"
}

func (l *DoublyLinkedList[T]) StringReverse() string {
	parts := make([]string, 0, l.size)
	for node := l.tail; node != nil; node = node.prev {
		parts = append(parts, fmt.Sprint(node.value))
	}
	return "[" + strings.Join(parts, " <-> ") + "]"
}

type dlistJSON[T comparable] struct {
	Items []T `json:"items"`
}

func (l *DoublyLinkedList[T]) MarshalJSON() ([]byte, error) {
	return json.Marshal(dlistJSON[T]{Items: l.Slice()})
}

func (l *DoublyLinkedList[T]) UnmarshalJSON(data []byte) error {
	var payload dlistJSON[T]
	if err := serialization.UnmarshalJSON(data, &payload); err != nil {
		return err
	}
	restored := NewDoublyLinkedList[T]()
	for _, item := range payload.Items {
		restored.PushBack(item)
	}
	*l = *restored
	return nil
}

func (l *DoublyLinkedList[T]) WriteBinary(w *serialization.BinaryWriter) {
	w.WriteU64(uint64(l.size))
	for node := l.head; node != nil; node = node.next {
		writeValue(w, node.value)
	}
}

func (l *DoublyLinkedList[T]) ReadBinary(r *serialization.BinaryReader) error {
	count := r.U64()
	if r.Err() != nil {
		return r.Err()
	}
	if count > 100_000_000 {
		return ErrInvalidData
	}
	restored := NewDoublyLinkedList[T]()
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

var _ Container = (*DoublyLinkedList[string])(nil)
var _ BinarySerializable = (*DoublyLinkedList[string])(nil)
