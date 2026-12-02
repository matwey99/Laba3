package structures

import (
	"encoding/json"
	"fmt"
	"strings"

	serialization "lab3/task3/go/serialization"
)

// Stack is a LIFO container on a linked list.
type Stack[T comparable] struct {
	data *SinglyLinkedList[T]
}

func NewStack[T comparable]() *Stack[T] {
	return &Stack[T]{data: NewSinglyLinkedList[T]()}
}

func (s *Stack[T]) ensure() {
	if s.data == nil {
		s.data = NewSinglyLinkedList[T]()
	}
}

func (s *Stack[T]) Push(value T) {
	s.ensure()
	s.data.PushFront(value)
}

func (s *Stack[T]) Pop() (T, error) {
	s.ensure()
	return s.data.PopFront()
}

func (s *Stack[T]) Top() (T, error) {
	s.ensure()
	return s.data.Front()
}

func (s *Stack[T]) Peek() (T, error) { return s.Top() }

func (s *Stack[T]) Len() int {
	if s.data == nil {
		return 0
	}
	return s.data.Len()
}

func (s *Stack[T]) Empty() bool { return s.Len() == 0 }

func (s *Stack[T]) Clear() {
	s.ensure()
	s.data.Clear()
}

func (s *Stack[T]) TypeName() string { return "Stack" }

func (s *Stack[T]) String() string {
	s.ensure()
	return "top -> " + s.data.String()
}

// bottomToTop returns values in insertion order.
func (s *Stack[T]) bottomToTop() []T {
	values := s.data.Slice()
	for left, right := 0, len(values)-1; left < right; left, right = left+1, right-1 {
		values[left], values[right] = values[right], values[left]
	}
	return values
}

type stackJSON[T comparable] struct {
	Items []T `json:"items"` // bottom to top
}

func (s *Stack[T]) MarshalJSON() ([]byte, error) {
	s.ensure()
	return json.Marshal(stackJSON[T]{Items: s.bottomToTop()})
}

func (s *Stack[T]) UnmarshalJSON(data []byte) error {
	var payload stackJSON[T]
	if err := serialization.UnmarshalJSON(data, &payload); err != nil {
		return err
	}
	restored := NewStack[T]()
	for _, item := range payload.Items {
		restored.Push(item)
	}
	*s = *restored
	return nil
}

func (s *Stack[T]) WriteBinary(w *serialization.BinaryWriter) {
	s.ensure()
	values := s.bottomToTop()
	w.WriteU64(uint64(len(values)))
	for _, value := range values {
		writeValue(w, value)
	}
}

func (s *Stack[T]) ReadBinary(r *serialization.BinaryReader) error {
	count := r.U64()
	if r.Err() != nil {
		return r.Err()
	}
	if count > 100_000_000 {
		return ErrInvalidData
	}
	restored := NewStack[T]()
	for i := uint64(0); i < count; i++ {
		value, err := readValue[T](r)
		if err != nil {
			return err
		}
		restored.Push(value)
	}
	*s = *restored
	return nil
}

func (s *Stack[T]) StringReverse() string {
	s.ensure()
	return strings.TrimSpace(fmt.Sprint(s.data.StringReverse()))
}

var _ Container = (*Stack[string])(nil)
var _ BinarySerializable = (*Stack[string])(nil)
