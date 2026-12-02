package structures_test

import (
	"bytes"
	"fmt"
	"testing"

	structures "lab3/task1/go"
	codec "lab3/task3/go/serialization"
)

func key(index int) string { return fmt.Sprintf("key_%d", index) }

func BenchmarkArrayPushBack(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		array := structures.NewArray[int](4)
		for j := 0; j < 1000; j++ {
			array.PushBack(j)
		}
		if array.Len() != 1000 {
			b.Fatal("unexpected length")
		}
	}
}

func BenchmarkArrayInsertFront(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		array := structures.NewArray[int](4)
		for j := 0; j < 1000; j++ {
			array.InsertAt(0, j)
		}
		if array.Len() != 1000 {
			b.Fatal("unexpected length")
		}
	}
}

func BenchmarkSinglyPushBack(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		list := structures.NewSinglyLinkedList[int]()
		for j := 0; j < 1000; j++ {
			list.PushBack(j)
		}
		if list.Len() != 1000 {
			b.Fatal("unexpected length")
		}
	}
}

func BenchmarkSinglyPushFront(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		list := structures.NewSinglyLinkedList[int]()
		for j := 0; j < 1000; j++ {
			list.PushFront(j)
		}
		if list.Len() != 1000 {
			b.Fatal("unexpected length")
		}
	}
}

func BenchmarkDoublyPushBack(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		list := structures.NewDoublyLinkedList[int]()
		for j := 0; j < 1000; j++ {
			list.PushBack(j)
		}
		if list.Len() != 1000 {
			b.Fatal("unexpected length")
		}
	}
}

func BenchmarkDoublyPushFront(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		list := structures.NewDoublyLinkedList[int]()
		for j := 0; j < 1000; j++ {
			list.PushFront(j)
		}
		if list.Len() != 1000 {
			b.Fatal("unexpected length")
		}
	}
}

func BenchmarkStackPushPop(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		stack := structures.NewStack[int]()
		for j := 0; j < 1000; j++ {
			stack.Push(j)
		}
		for j := 0; j < 1000; j++ {
			if _, err := stack.Pop(); err != nil {
				b.Fatal(err)
			}
		}
	}
}

func BenchmarkQueuePushPop(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		queue := structures.NewQueue[int]()
		for j := 0; j < 1000; j++ {
			queue.Push(j)
		}
		for j := 0; j < 1000; j++ {
			if _, err := queue.Pop(); err != nil {
				b.Fatal(err)
			}
		}
	}
}

func BenchmarkChainedSet(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		table := structures.NewChainedHashTable[int](16)
		for j := 0; j < 1000; j++ {
			table.Set(key(j), j)
		}
		if table.Len() != 1000 {
			b.Fatal("unexpected length")
		}
	}
}

func BenchmarkChainedGet(b *testing.B) {
	table := structures.NewChainedHashTable[int](16)
	for j := 0; j < 1000; j++ {
		table.Set(key(j), j)
	}
	b.ReportAllocs()
	b.ResetTimer()
	for i := 0; i < b.N; i++ {
		for j := 0; j < 1000; j++ {
			if _, ok := table.Get(key(j)); !ok {
				b.Fatal("missing key")
			}
		}
	}
}

func BenchmarkCuckooSet(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		table := structures.NewCuckooHashTable[int](16)
		for j := 0; j < 1000; j++ {
			table.Set(key(j), j)
		}
		if table.Len() != 1000 {
			b.Fatal("unexpected length")
		}
	}
}

func BenchmarkCuckooGet(b *testing.B) {
	table := structures.NewCuckooHashTable[int](16)
	for j := 0; j < 1000; j++ {
		table.Set(key(j), j)
	}
	b.ReportAllocs()
	b.ResetTimer()
	for i := 0; i < b.N; i++ {
		for j := 0; j < 1000; j++ {
			if _, ok := table.Get(key(j)); !ok {
				b.Fatal("missing key")
			}
		}
	}
}

func BenchmarkTreeInsert(b *testing.B) {
	b.ReportAllocs()
	for i := 0; i < b.N; i++ {
		tree := structures.NewCompleteBinaryTree[int]()
		for j := 0; j < 1000; j++ {
			tree.Insert(j)
		}
		if tree.Len() != 1000 {
			b.Fatal("unexpected length")
		}
	}
}

func BenchmarkTreeSearch(b *testing.B) {
	tree := structures.NewCompleteBinaryTree[int]()
	for j := 0; j < 1000; j++ {
		tree.Insert(j)
	}
	b.ReportAllocs()
	b.ResetTimer()
	for i := 0; i < b.N; i++ {
		for j := 0; j < 1000; j++ {
			if !tree.Search(j) {
				b.Fatal("missing value")
			}
		}
	}
}

func BenchmarkBinaryRoundTrip(b *testing.B) {
	source := structures.NewArray[int](4)
	for j := 0; j < 1000; j++ {
		source.PushBack(j)
	}
	b.ReportAllocs()
	b.ResetTimer()
	for i := 0; i < b.N; i++ {
		var buffer bytes.Buffer
		writer := codec.NewBinaryWriter(&buffer)
		source.WriteBinary(writer)
		reader := codec.NewBinaryReader(bytes.NewReader(buffer.Bytes()))
		target := structures.NewArray[int](4)
		if err := target.ReadBinary(reader); err != nil {
			b.Fatal(err)
		}
		if target.Len() != source.Len() {
			b.Fatal("unexpected length")
		}
	}
}
