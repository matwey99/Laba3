// Package structures implements the LR3 data structures.
package structures

import serialization "lab3/task3/go/serialization"

// Container is the common container interface.
type Container interface {
	Len() int
	Empty() bool
	Clear()
	TypeName() string
	String() string
}

// BinarySerializable supports the binary format.
type BinarySerializable interface {
	WriteBinary(w *serialization.BinaryWriter)
	ReadBinary(r *serialization.BinaryReader) error
}
