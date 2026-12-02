package structures_test

import (
	"bytes"
	"encoding/json"
	"testing"

	"github.com/stretchr/testify/require"

	structures "lab3/task1/go"
	codec "lab3/task3/go/serialization"
)

func binaryRoundTrip(t *testing.T, source, target structures.BinarySerializable) {
	t.Helper()
	var buffer bytes.Buffer
	writer := codec.NewBinaryWriter(&buffer)
	source.WriteBinary(writer)
	require.NoError(t, writer.Err())
	require.Greater(t, writer.Written(), int64(0))

	reader := codec.NewBinaryReader(bytes.NewReader(buffer.Bytes()))
	require.NoError(t, target.ReadBinary(reader))
	require.NoError(t, reader.Err())
	require.Equal(t, writer.Written(), reader.Read())
}

func jsonRoundTrip(t *testing.T, source, target any) {
	t.Helper()
	data, err := json.Marshal(source)
	require.NoError(t, err)
	require.NotEmpty(t, data)
	require.NoError(t, json.Unmarshal(data, target))
}
