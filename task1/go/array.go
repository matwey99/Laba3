package structures

import (
	"encoding/json"
	"fmt"
	"strings"

	serialization "lab3/task3/go/serialization"
)

// Array is a dynamic array with amortized O(1) append.
type Array[T any] struct {
	data []T
	size int
}

func NewArray[T any](capacity int) *Array[T] {
	if capacity < 1 {
		capacity = 4
	}
	return &Array[T]{data: make([]T, capacity)}
}

func (a *Array[T]) Len() int { return a.size }

func (a *Array[T]) Empty() bool { return a.size == 0 }

func (a *Array[T]) Capacity() int {
	if a.data == nil {
		return 0
	}
	return len(a.data)
}

func (a *Array[T]) TypeName() string { return "Array" }

func (a *Array[T]) grow() {
	capacity := len(a.data) * 2
	if capacity < 1 {
		capacity = 1
	}
	a.ensureCapacity(capacity)
}

func (a *Array[T]) ensureCapacity(required int) {
	if required <= len(a.data) {
		return
	}
	capacity := len(a.data)
	if capacity == 0 {
		capacity = 1
	}
	for capacity < required {
		capacity *= 2
	}
	grown := make([]T, capacity)
	copy(grown, a.data[:a.size])
	a.data = grown
}

func (a *Array[T]) PushBack(value T) {
	if a.size == len(a.data) {
		a.grow()
	}
	a.data[a.size] = value
	a.size++
}

func (a *Array[T]) InsertAt(index int, value T) bool {
	if index < 0 || index > a.size {
		return false
	}
	if a.size == len(a.data) {
		a.grow()
	}
	copy(a.data[index+1:a.size+1], a.data[index:a.size])
	a.data[index] = value
	a.size++
	return true
}

func (a *Array[T]) GetAt(index int) (T, bool) {
	var zero T
	if index < 0 || index >= a.size {
		return zero, false
	}
	return a.data[index], true
}

func (a *Array[T]) At(index int) (T, error) {
	value, ok := a.GetAt(index)
	if !ok {
		return value, ErrIndex
	}
	return value, nil
}

func (a *Array[T]) SetAt(index int, value T) bool {
	if index < 0 || index >= a.size {
		return false
	}
	a.data[index] = value
	return true
}

func (a *Array[T]) RemoveAt(index int) (T, bool) {
	var zero T
	if index < 0 || index >= a.size {
		return zero, false
	}
	removed := a.data[index]
	copy(a.data[index:a.size-1], a.data[index+1:a.size])
	a.data[a.size-1] = zero
	a.size--
	return removed, true
}

func (a *Array[T]) Clear() {
	var zero T
	for i := 0; i < a.size; i++ {
		a.data[i] = zero
	}
	a.size = 0
}

func (a *Array[T]) Slice() []T {
	result := make([]T, a.size)
	copy(result, a.data[:a.size])
	return result
}

func (a *Array[T]) String() string {
	parts := make([]string, 0, a.size)
	for i := 0; i < a.size; i++ {
		parts = append(parts, fmt.Sprint(a.data[i]))
	}
	return "[" + strings.Join(parts, ", ") + "]"
}

type arrayJSON[T any] struct {
	Items []T `json:"items"`
}

func (a *Array[T]) MarshalJSON() ([]byte, error) {
	return json.Marshal(arrayJSON[T]{Items: a.Slice()})
}

func (a *Array[T]) UnmarshalJSON(data []byte) error {
	var payload arrayJSON[T]
	if err := serialization.UnmarshalJSON(data, &payload); err != nil {
		return err
	}
	restored := NewArray[T](len(payload.Items))
	for _, item := range payload.Items {
		restored.PushBack(item)
	}
	*a = *restored
	return nil
}

func (a *Array[T]) WriteBinary(w *serialization.BinaryWriter) {
	w.WriteU64(uint64(a.size))
	for i := 0; i < a.size; i++ {
		writeValue(w, a.data[i])
	}
}

func (a *Array[T]) ReadBinary(r *serialization.BinaryReader) error {
	count := r.U64()
	if r.Err() != nil {
		return r.Err()
	}
	if count > 100_000_000 {
		return ErrInvalidData
	}
	restored := NewArray[T](int(count))
	for i := uint64(0); i < count; i++ {
		value, err := readValue[T](r)
		if err != nil {
			return err
		}
		restored.PushBack(value)
	}
	*a = *restored
	return nil
}

var _ Container = (*Array[string])(nil)
var _ BinarySerializable = (*Array[string])(nil)
