package structures

import (
	"encoding/json"

	serialization "lab3/task3/go/serialization"
)

// Queue is a FIFO container on a linked list.
type Queue[T comparable] struct {
	data *SinglyLinkedList[T]
}

func NewQueue[T comparable]() *Queue[T] {
	return &Queue[T]{data: NewSinglyLinkedList[T]()}
}

func (q *Queue[T]) ensure() {
	if q.data == nil {
		q.data = NewSinglyLinkedList[T]()
	}
}

func (q *Queue[T]) Push(value T) {
	q.ensure()
	q.data.PushBack(value)
}

func (q *Queue[T]) Pop() (T, error) {
	q.ensure()
	return q.data.PopFront()
}

func (q *Queue[T]) Front() (T, error) {
	q.ensure()
	return q.data.Front()
}

func (q *Queue[T]) Back() (T, error) {
	q.ensure()
	return q.data.Back()
}

func (q *Queue[T]) Peek() (T, error) { return q.Front() }

func (q *Queue[T]) Len() int {
	if q.data == nil {
		return 0
	}
	return q.data.Len()
}

func (q *Queue[T]) Empty() bool { return q.Len() == 0 }

func (q *Queue[T]) Clear() {
	q.ensure()
	q.data.Clear()
}

func (q *Queue[T]) TypeName() string { return "Queue" }

func (q *Queue[T]) String() string {
	q.ensure()
	return "front -> " + q.data.String() + " -> back"
}

type queueJSON[T comparable] struct {
	Items []T `json:"items"` // front to back
}

func (q *Queue[T]) MarshalJSON() ([]byte, error) {
	q.ensure()
	return json.Marshal(queueJSON[T]{Items: q.data.Slice()})
}

func (q *Queue[T]) UnmarshalJSON(data []byte) error {
	var payload queueJSON[T]
	if err := serialization.UnmarshalJSON(data, &payload); err != nil {
		return err
	}
	restored := NewQueue[T]()
	for _, item := range payload.Items {
		restored.Push(item)
	}
	*q = *restored
	return nil
}

func (q *Queue[T]) WriteBinary(w *serialization.BinaryWriter) {
	q.ensure()
	values := q.data.Slice()
	w.WriteU64(uint64(len(values)))
	for _, value := range values {
		writeValue(w, value)
	}
}

func (q *Queue[T]) ReadBinary(r *serialization.BinaryReader) error {
	count := r.U64()
	if r.Err() != nil {
		return r.Err()
	}
	if count > 100_000_000 {
		return ErrInvalidData
	}
	restored := NewQueue[T]()
	for i := uint64(0); i < count; i++ {
		value, err := readValue[T](r)
		if err != nil {
			return err
		}
		restored.Push(value)
	}
	*q = *restored
	return nil
}

var _ Container = (*Queue[string])(nil)
var _ BinarySerializable = (*Queue[string])(nil)
