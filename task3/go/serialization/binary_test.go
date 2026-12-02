package serialization_test

import (
	"bytes"
	"errors"
	"testing"

	"github.com/stretchr/testify/require"

	"lab3/task3/go/serialization"
)

type failingWriter struct{}

func (failingWriter) Write([]byte) (int, error) { return 0, errors.New("write failed") }

func TestBinaryRoundTrip(t *testing.T) {
	var buffer bytes.Buffer
	writer := serialization.NewBinaryWriter(&buffer)
	writer.WriteBytes([]byte("MAGIC"))
	writer.WriteU8(7)
	writer.WriteU32(42)
	writer.WriteU64(1234567890123)
	writer.WriteI64(-55)
	writer.WriteF64(3.25)
	writer.WriteBool(true)
	writer.WriteString("hello")
	require.NoError(t, writer.Err())
	require.Greater(t, writer.Written(), int64(25))

	reader := serialization.NewBinaryReader(bytes.NewReader(buffer.Bytes()))
	require.Equal(t, []byte("MAGIC"), reader.ReadBytes(5))
	require.Equal(t, byte(7), reader.U8())
	require.Equal(t, uint32(42), reader.U32())
	require.Equal(t, uint64(1234567890123), reader.U64())
	require.Equal(t, int64(-55), reader.I64())
	require.Equal(t, 3.25, reader.F64())
	require.True(t, reader.Bool())
	require.Equal(t, "hello", reader.String())
	require.NoError(t, reader.Err())
	require.Equal(t, writer.Written(), reader.Read())
}

func TestAnyRoundTrip(t *testing.T) {
	values := []any{"text", int(7), int64(-8), uint64(9), true, 1.5}
	for _, value := range values {
		var buffer bytes.Buffer
		writer := serialization.NewBinaryWriter(&buffer)
		serialization.WriteAny(writer, value)
		require.NoError(t, writer.Err())

		reader := serialization.NewBinaryReader(bytes.NewReader(buffer.Bytes()))
		decoded, err := serialization.ReadAny(reader)
		require.NoError(t, err)
		require.NoError(t, reader.Err())
		require.Equal(t, value, decoded)
	}

	var buffer bytes.Buffer
	writer := serialization.NewBinaryWriter(&buffer)
	serialization.WriteAny(writer, struct{}{})
	require.Error(t, writer.Err())
}

func TestReaderErrors(t *testing.T) {
	reader := serialization.NewBinaryReader(bytes.NewReader(nil))
	require.Equal(t, byte(0), reader.U8())
	require.Error(t, reader.Err())

	reader = serialization.NewBinaryReader(bytes.NewReader([]byte{2}))
	require.False(t, reader.Bool())
	require.Error(t, reader.Err())

	reader = serialization.NewBinaryReader(bytes.NewReader([]byte{0, 0, 0, 5, 'a'}))
	require.Equal(t, "", reader.String())
	require.Error(t, reader.Err())

	reader = serialization.NewBinaryReader(bytes.NewReader([]byte{0, 0, 0, 100}))
	require.Equal(t, "", reader.String())
	require.Error(t, reader.Err())

	reader = serialization.NewBinaryReader(bytes.NewReader([]byte{0, 0, 0, 0, 99}))
	_, err := serialization.ReadAny(reader)
	require.Error(t, err)
}

func TestWriterError(t *testing.T) {
	writer := serialization.NewBinaryWriter(failingWriter{})
	writer.WriteString("value")
	require.Error(t, writer.Err())
	require.Equal(t, int64(0), writer.Written())
}

func TestStringLengthLimit(t *testing.T) {
	var buffer bytes.Buffer
	writer := serialization.NewBinaryWriter(&buffer)
	writer.WriteU32(serialization.MaxStringLength + 1)
	require.NoError(t, writer.Err())

	reader := serialization.NewBinaryReader(bytes.NewReader(buffer.Bytes()))
	require.Equal(t, "", reader.String())
	require.Error(t, reader.Err())
}

func TestJSONStrictness(t *testing.T) {
	data, err := serialization.MarshalJSON(map[string]int{"x": 1})
	require.NoError(t, err)
	var decoded struct {
		X int `json:"x"`
	}
	require.NoError(t, serialization.UnmarshalJSON(data, &decoded))
	require.Equal(t, 1, decoded.X)

	require.Error(t, serialization.UnmarshalJSON([]byte(`{"unknown":1}`), &decoded))
}
