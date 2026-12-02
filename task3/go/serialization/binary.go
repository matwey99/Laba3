// Package serialization implements binary and text encoding.
package serialization

import (
	"encoding/binary"
	"errors"
	"fmt"
	"io"
	"math"
)

const MaxStringLength = 64 << 20

const (
	tagString  byte = 1
	tagInt     byte = 2
	tagInt64   byte = 3
	tagUint64  byte = 4
	tagBool    byte = 5
	tagFloat64 byte = 6
)

// BinaryWriter writes big-endian values.
type BinaryWriter struct {
	w       io.Writer
	err     error
	written int64
}

func NewBinaryWriter(w io.Writer) *BinaryWriter {
	return &BinaryWriter{w: w}
}

func (w *BinaryWriter) Err() error { return w.err }

func (w *BinaryWriter) Written() int64 { return w.written }

func (w *BinaryWriter) setErr(err error) {
	if w.err == nil {
		w.err = err
	}
}

func (w *BinaryWriter) write(data []byte) {
	if w.err != nil {
		return
	}
	n, err := w.w.Write(data)
	w.written += int64(n)
	if err != nil {
		w.setErr(err)
	}
}

func (w *BinaryWriter) WriteU8(value byte) { w.write([]byte{value}) }

func (w *BinaryWriter) WriteU32(value uint32) {
	var buffer [4]byte
	binary.BigEndian.PutUint32(buffer[:], value)
	w.write(buffer[:])
}

func (w *BinaryWriter) WriteU64(value uint64) {
	var buffer [8]byte
	binary.BigEndian.PutUint64(buffer[:], value)
	w.write(buffer[:])
}

func (w *BinaryWriter) WriteI64(value int64) { w.WriteU64(uint64(value)) }

func (w *BinaryWriter) WriteF64(value float64) {
	w.WriteU64(math.Float64bits(value))
}

func (w *BinaryWriter) WriteBool(value bool) {
	if value {
		w.WriteU8(1)
		return
	}
	w.WriteU8(0)
}

func (w *BinaryWriter) WriteString(value string) {
	if len(value) > MaxStringLength {
		w.setErr(errors.New("codec: string is too long"))
		return
	}
	w.WriteU32(uint32(len(value)))
	w.write([]byte(value))
}

func (w *BinaryWriter) WriteBytes(data []byte) { w.write(data) }

// BinaryReader reads values written by BinaryWriter.
type BinaryReader struct {
	r     io.Reader
	err   error
	read  int64
	limit int64
}

func NewBinaryReader(r io.Reader) *BinaryReader {
	return &BinaryReader{r: r, limit: -1}
}

func (r *BinaryReader) Err() error { return r.err }

func (r *BinaryReader) Read() int64 { return r.read }

func (r *BinaryReader) setErr(err error) {
	if r.err == nil {
		r.err = err
	}
}

func (r *BinaryReader) readBytes(size int) []byte {
	if r.err != nil {
		return nil
	}
	if size < 0 {
		r.setErr(errors.New("codec: negative read size"))
		return nil
	}
	if r.limit >= 0 && r.read+int64(size) > r.limit {
		r.setErr(errors.New("codec: read exceeds payload boundary"))
		return nil
	}
	buffer := make([]byte, size)
	if _, err := io.ReadFull(r.r, buffer); err != nil {
		r.setErr(err)
		return nil
	}
	r.read += int64(size)
	return buffer
}

func (r *BinaryReader) ReadBytes(size int) []byte {
	return r.readBytes(size)
}

func (r *BinaryReader) U8() byte {
	buffer := r.readBytes(1)
	if buffer == nil {
		return 0
	}
	return buffer[0]
}

func (r *BinaryReader) U32() uint32 {
	buffer := r.readBytes(4)
	if buffer == nil {
		return 0
	}
	return binary.BigEndian.Uint32(buffer)
}

func (r *BinaryReader) U64() uint64 {
	buffer := r.readBytes(8)
	if buffer == nil {
		return 0
	}
	return binary.BigEndian.Uint64(buffer)
}

func (r *BinaryReader) I64() int64 { return int64(r.U64()) }

func (r *BinaryReader) F64() float64 { return math.Float64frombits(r.U64()) }

func (r *BinaryReader) Bool() bool {
	value := r.U8()
	if value > 1 {
		r.setErr(errors.New("codec: invalid boolean value"))
		return false
	}
	return value == 1
}

func (r *BinaryReader) String() string {
	length := r.U32()
	if r.err != nil {
		return ""
	}
	if length > MaxStringLength {
		r.setErr(errors.New("codec: string length exceeds limit"))
		return ""
	}
	buffer := r.readBytes(int(length))
	if buffer == nil {
		return ""
	}
	return string(buffer)
}

func WriteAny(w *BinaryWriter, value any) {
	switch typed := value.(type) {
	case string:
		w.WriteU8(tagString)
		w.WriteString(typed)
	case int:
		w.WriteU8(tagInt)
		w.WriteI64(int64(typed))
	case int64:
		w.WriteU8(tagInt64)
		w.WriteI64(typed)
	case uint64:
		w.WriteU8(tagUint64)
		w.WriteU64(typed)
	case bool:
		w.WriteU8(tagBool)
		w.WriteBool(typed)
	case float64:
		w.WriteU8(tagFloat64)
		w.WriteF64(typed)
	default:
		w.setErr(fmt.Errorf("codec: unsupported value type %T", value))
	}
}

func ReadAny(r *BinaryReader) (any, error) {
	tag := r.U8()
	if r.err != nil {
		return nil, r.err
	}
	switch tag {
	case tagString:
		return r.String(), r.err
	case tagInt:
		return int(r.I64()), r.err
	case tagInt64:
		return r.I64(), r.err
	case tagUint64:
		return r.U64(), r.err
	case tagBool:
		return r.Bool(), r.err
	case tagFloat64:
		return r.F64(), r.err
	default:
		return nil, fmt.Errorf("codec: unknown value tag %d", tag)
	}
}
