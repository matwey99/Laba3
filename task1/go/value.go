package structures

import (
	"fmt"

	serialization "lab3/task3/go/serialization"
)

func writeValue[T any](w *serialization.BinaryWriter, value T) {
	serialization.WriteAny(w, any(value))
}

func readValue[T any](r *serialization.BinaryReader) (T, error) {
	var zero T
	raw, err := serialization.ReadAny(r)
	if err != nil {
		return zero, err
	}
	value, ok := raw.(T)
	if !ok {
		return zero, fmt.Errorf("%w: expected %T, got %T", ErrInvalidData, zero, raw)
	}
	return value, nil
}
