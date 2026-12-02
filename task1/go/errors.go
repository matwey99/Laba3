package structures

import "errors"

var (
	ErrEmpty       = errors.New("container is empty")
	ErrIndex       = errors.New("index out of range")
	ErrInvalidData = errors.New("invalid serialized data")
)
