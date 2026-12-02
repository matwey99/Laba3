package structures

import (
	"encoding/json"
	"fmt"
	"math/bits"
	"strings"

	serialization "lab3/task3/go/serialization"
)

func KeyToInt(key string) uint64 {
	var hash uint64
	for i := 0; i < len(key); i++ {
		hash = hash*131 + uint64(key[i])
	}
	return hash
}

func HashDivision(key string, buckets int) int {
	if buckets <= 0 {
		panic("ds: bucket count must be positive")
	}
	return int(KeyToInt(key) % uint64(buckets))
}

func HashMultiplication(key string, buckets int) int {
	if buckets <= 0 {
		panic("ds: bucket count must be positive")
	}
	const knuthA uint64 = 0x9E3779B97F4A7C15
	high, _ := bits.Mul64(KeyToInt(key)*knuthA, uint64(buckets))
	return int(high)
}

// HashEntry is a key-value pair.
type HashEntry[V comparable] struct {
	Key   string `json:"key"`
	Value V      `json:"value"`
}

// ChainedHashTable uses separate chaining.
type ChainedHashTable[V comparable] struct {
	buckets [][]HashEntry[V]
	count   int
	maxLoad float64
}

func NewChainedHashTable[V comparable](capacity int) *ChainedHashTable[V] {
	table, _ := NewChainedHashTableWithLoad[V](capacity, 1.0)
	return table
}

func NewChainedHashTableWithLoad[V comparable](capacity int, maxLoad float64) (*ChainedHashTable[V], error) {
	if capacity < 1 {
		capacity = 16
	}
	if maxLoad <= 0 || maxLoad > 1 {
		return nil, fmt.Errorf("%w: max load must be in (0, 1]", ErrInvalidData)
	}
	buckets := make([][]HashEntry[V], capacity)
	return &ChainedHashTable[V]{buckets: buckets, maxLoad: maxLoad}, nil
}

func (t *ChainedHashTable[V]) ensure() {
	if t.buckets == nil {
		t.buckets = make([][]HashEntry[V], 16)
	}
	if t.maxLoad <= 0 {
		t.maxLoad = 1.0
	}
}

func (t *ChainedHashTable[V]) bucketIndex(key string) int {
	return HashDivision(key, len(t.buckets))
}

func (t *ChainedHashTable[V]) find(key string) (int, int, bool) {
	index := t.bucketIndex(key)
	for position, entry := range t.buckets[index] {
		if entry.Key == key {
			return index, position, true
		}
	}
	return index, -1, false
}

func (t *ChainedHashTable[V]) Set(key string, value V) {
	t.ensure()
	if bucket, position, ok := t.find(key); ok {
		t.buckets[bucket][position].Value = value
		return
	}
	if float64(t.count+1) > float64(len(t.buckets))*t.maxLoad {
		t.rehash(len(t.buckets) * 2)
	}
	index := t.bucketIndex(key)
	t.buckets[index] = append(t.buckets[index], HashEntry[V]{Key: key, Value: value})
	t.count++
}

func (t *ChainedHashTable[V]) Insert(key string, value V) bool {
	if t.Contains(key) {
		return false
	}
	t.Set(key, value)
	return true
}

func (t *ChainedHashTable[V]) Get(key string) (V, bool) {
	var zero V
	t.ensure()
	bucket, position, ok := t.find(key)
	if !ok {
		return zero, false
	}
	return t.buckets[bucket][position].Value, true
}

func (t *ChainedHashTable[V]) GetPtr(key string) (*V, bool) {
	t.ensure()
	bucket, position, ok := t.find(key)
	if !ok {
		return nil, false
	}
	return &t.buckets[bucket][position].Value, true
}

func (t *ChainedHashTable[V]) Remove(key string) bool {
	t.ensure()
	bucket, position, ok := t.find(key)
	if !ok {
		return false
	}
	t.buckets[bucket] = append(t.buckets[bucket][:position], t.buckets[bucket][position+1:]...)
	t.count--
	return true
}

func (t *ChainedHashTable[V]) Contains(key string) bool {
	t.ensure()
	_, _, ok := t.find(key)
	return ok
}

func (t *ChainedHashTable[V]) entries() []HashEntry[V] {
	result := make([]HashEntry[V], 0, t.count)
	for _, bucket := range t.buckets {
		result = append(result, bucket...)
	}
	return result
}

func (t *ChainedHashTable[V]) rehash(newCapacity int) {
	if newCapacity < 1 {
		newCapacity = 1
	}
	items := t.entries()
	t.buckets = make([][]HashEntry[V], newCapacity)
	t.count = 0
	for _, entry := range items {
		t.Set(entry.Key, entry.Value)
	}
}

func (t *ChainedHashTable[V]) Len() int { return t.count }

func (t *ChainedHashTable[V]) Empty() bool { return t.count == 0 }

func (t *ChainedHashTable[V]) Clear() {
	t.ensure()
	t.buckets = make([][]HashEntry[V], len(t.buckets))
	t.count = 0
}

func (t *ChainedHashTable[V]) BucketCount() int {
	t.ensure()
	return len(t.buckets)
}

func (t *ChainedHashTable[V]) LoadFactor() float64 {
	t.ensure()
	if len(t.buckets) == 0 {
		return 0
	}
	return float64(t.count) / float64(len(t.buckets))
}

func (t *ChainedHashTable[V]) TypeName() string { return "ChainedHashTable" }

func (t *ChainedHashTable[V]) String() string {
	parts := make([]string, 0, t.count)
	for _, entry := range t.entries() {
		parts = append(parts, fmt.Sprintf("%s: %v", entry.Key, entry.Value))
	}
	return "{" + strings.Join(parts, ", ") + "}"
}

type chainedJSON[V comparable] struct {
	Capacity int            `json:"capacity"`
	MaxLoad  float64        `json:"max_load"`
	Entries  []HashEntry[V] `json:"entries"`
}

func (t *ChainedHashTable[V]) MarshalJSON() ([]byte, error) {
	t.ensure()
	return json.Marshal(chainedJSON[V]{
		Capacity: len(t.buckets),
		MaxLoad:  t.maxLoad,
		Entries:  t.entries(),
	})
}

func (t *ChainedHashTable[V]) UnmarshalJSON(data []byte) error {
	var payload chainedJSON[V]
	if err := serialization.UnmarshalJSON(data, &payload); err != nil {
		return err
	}
	restored, err := NewChainedHashTableWithLoad[V](payload.Capacity, payload.MaxLoad)
	if err != nil {
		return err
	}
	for _, entry := range payload.Entries {
		restored.Set(entry.Key, entry.Value)
	}
	*t = *restored
	return nil
}

func (t *ChainedHashTable[V]) WriteBinary(w *serialization.BinaryWriter) {
	t.ensure()
	w.WriteU64(uint64(len(t.buckets)))
	w.WriteF64(t.maxLoad)
	w.WriteU64(uint64(t.count))
	for _, entry := range t.entries() {
		w.WriteString(entry.Key)
		writeValue(w, entry.Value)
	}
}

func (t *ChainedHashTable[V]) ReadBinary(r *serialization.BinaryReader) error {
	capacity := r.U64()
	maxLoad := r.F64()
	count := r.U64()
	if r.Err() != nil {
		return r.Err()
	}
	if capacity == 0 || capacity > 10_000_000 || count > 100_000_000 {
		return ErrInvalidData
	}
	restored, err := NewChainedHashTableWithLoad[V](int(capacity), maxLoad)
	if err != nil {
		return err
	}
	for i := uint64(0); i < count; i++ {
		key := r.String()
		value, err := readValue[V](r)
		if err != nil {
			return err
		}
		restored.Set(key, value)
	}
	*t = *restored
	return nil
}

type cuckooSlot[V comparable] struct {
	used  bool
	entry HashEntry[V]
}

// CuckooHashTable uses two candidate slots per key.
type CuckooHashTable[V comparable] struct {
	t1      []cuckooSlot[V]
	t2      []cuckooSlot[V]
	count   int
	maxLoad float64
}

func NewCuckooHashTable[V comparable](capacity int) *CuckooHashTable[V] {
	table, _ := NewCuckooHashTableWithLoad[V](capacity, 0.5)
	return table
}

func NewCuckooHashTableWithLoad[V comparable](capacity int, maxLoad float64) (*CuckooHashTable[V], error) {
	if capacity < 2 {
		capacity = 16
	}
	if maxLoad <= 0 || maxLoad >= 1 {
		return nil, fmt.Errorf("%w: max load must be in (0, 1)", ErrInvalidData)
	}
	return &CuckooHashTable[V]{
		t1:      make([]cuckooSlot[V], capacity),
		t2:      make([]cuckooSlot[V], capacity),
		maxLoad: maxLoad,
	}, nil
}

func (t *CuckooHashTable[V]) ensure() {
	if t.t1 == nil {
		t.t1 = make([]cuckooSlot[V], 16)
		t.t2 = make([]cuckooSlot[V], 16)
	}
	if t.maxLoad <= 0 {
		t.maxLoad = 0.5
	}
}

func (t *CuckooHashTable[V]) findEntry(key string) (*HashEntry[V], bool) {
	capacity := len(t.t1)
	index1 := HashDivision(key, capacity)
	if t.t1[index1].used && t.t1[index1].entry.Key == key {
		return &t.t1[index1].entry, true
	}
	index2 := HashMultiplication(key, capacity)
	if t.t2[index2].used && t.t2[index2].entry.Key == key {
		return &t.t2[index2].entry, true
	}
	return nil, false
}

// place inserts an entry, evicting another if needed.
func (t *CuckooHashTable[V]) place(entry HashEntry[V]) bool {
	capacity := len(t.t1)
	side := 0
	current := entry
	for step := 0; step < 2*capacity+1; step++ {
		table := t.t1
		index := HashDivision(current.Key, capacity)
		if side == 1 {
			table = t.t2
			index = HashMultiplication(current.Key, capacity)
		}
		if !table[index].used {
			table[index] = cuckooSlot[V]{used: true, entry: current}
			return true
		}
		table[index].entry, current = current, table[index].entry
		side ^= 1
	}
	return false
}

func (t *CuckooHashTable[V]) entries() []HashEntry[V] {
	result := make([]HashEntry[V], 0, t.count)
	for _, slot := range t.t1 {
		if slot.used {
			result = append(result, slot.entry)
		}
	}
	for _, slot := range t.t2 {
		if slot.used {
			result = append(result, slot.entry)
		}
	}
	return result
}

// rebuild rehashes all entries.
func (t *CuckooHashTable[V]) rebuild(newCapacity int, pending *HashEntry[V]) {
	items := t.entries()
	if pending != nil {
		items = append(items, *pending)
	}
	original := append([]HashEntry[V](nil), items...)
	capacity := newCapacity
	if capacity < 2 {
		capacity = 2
	}
	for {
		t.t1 = make([]cuckooSlot[V], capacity)
		t.t2 = make([]cuckooSlot[V], capacity)
		t.count = 0
		items = append([]HashEntry[V](nil), original...)
		ok := true
		for _, item := range items {
			if !t.place(item) {
				ok = false
				break
			}
			t.count++
		}
		if ok {
			return
		}
		capacity *= 2
	}
}

func (t *CuckooHashTable[V]) Set(key string, value V) {
	t.ensure()
	if existing, ok := t.findEntry(key); ok {
		existing.Value = value
		return
	}
	if float64(t.count+1) > float64(len(t.t1))*t.maxLoad {
		t.rebuild(len(t.t1)*2, nil)
	}
	entry := HashEntry[V]{Key: key, Value: value}
	if !t.place(entry) {
		t.rebuild(len(t.t1)*2, &entry)
		return
	}
	t.count++
}

func (t *CuckooHashTable[V]) Insert(key string, value V) bool {
	if t.Contains(key) {
		return false
	}
	t.Set(key, value)
	return true
}

func (t *CuckooHashTable[V]) Get(key string) (V, bool) {
	var zero V
	t.ensure()
	entry, ok := t.findEntry(key)
	if !ok {
		return zero, false
	}
	return entry.Value, true
}

func (t *CuckooHashTable[V]) GetPtr(key string) (*V, bool) {
	t.ensure()
	entry, ok := t.findEntry(key)
	if !ok {
		return nil, false
	}
	return &entry.Value, true
}

func (t *CuckooHashTable[V]) Remove(key string) bool {
	t.ensure()
	capacity := len(t.t1)
	index1 := HashDivision(key, capacity)
	if t.t1[index1].used && t.t1[index1].entry.Key == key {
		t.t1[index1] = cuckooSlot[V]{}
		t.count--
		return true
	}
	index2 := HashMultiplication(key, capacity)
	if t.t2[index2].used && t.t2[index2].entry.Key == key {
		t.t2[index2] = cuckooSlot[V]{}
		t.count--
		return true
	}
	return false
}

func (t *CuckooHashTable[V]) Contains(key string) bool {
	t.ensure()
	_, ok := t.findEntry(key)
	return ok
}

func (t *CuckooHashTable[V]) Len() int { return t.count }

func (t *CuckooHashTable[V]) Empty() bool { return t.count == 0 }

func (t *CuckooHashTable[V]) Clear() {
	t.ensure()
	t.t1 = make([]cuckooSlot[V], len(t.t1))
	t.t2 = make([]cuckooSlot[V], len(t.t2))
	t.count = 0
}

func (t *CuckooHashTable[V]) BucketCount() int {
	t.ensure()
	return len(t.t1)
}

func (t *CuckooHashTable[V]) LoadFactor() float64 {
	t.ensure()
	if len(t.t1) == 0 {
		return 0
	}
	return float64(t.count) / float64(len(t.t1))
}

func (t *CuckooHashTable[V]) TypeName() string { return "CuckooHashTable" }

func (t *CuckooHashTable[V]) String() string {
	parts := make([]string, 0, t.count)
	for _, entry := range t.entries() {
		parts = append(parts, fmt.Sprintf("%s: %v", entry.Key, entry.Value))
	}
	return "{" + strings.Join(parts, ", ") + "}"
}

type cuckooJSON[V comparable] struct {
	Capacity int            `json:"capacity"`
	MaxLoad  float64        `json:"max_load"`
	Entries  []HashEntry[V] `json:"entries"`
}

func (t *CuckooHashTable[V]) MarshalJSON() ([]byte, error) {
	t.ensure()
	return json.Marshal(cuckooJSON[V]{
		Capacity: len(t.t1),
		MaxLoad:  t.maxLoad,
		Entries:  t.entries(),
	})
}

func (t *CuckooHashTable[V]) UnmarshalJSON(data []byte) error {
	var payload cuckooJSON[V]
	if err := serialization.UnmarshalJSON(data, &payload); err != nil {
		return err
	}
	restored, err := NewCuckooHashTableWithLoad[V](payload.Capacity, payload.MaxLoad)
	if err != nil {
		return err
	}
	for _, entry := range payload.Entries {
		restored.Set(entry.Key, entry.Value)
	}
	*t = *restored
	return nil
}

func (t *CuckooHashTable[V]) WriteBinary(w *serialization.BinaryWriter) {
	t.ensure()
	w.WriteU64(uint64(len(t.t1)))
	w.WriteF64(t.maxLoad)
	w.WriteU64(uint64(t.count))
	for _, entry := range t.entries() {
		w.WriteString(entry.Key)
		writeValue(w, entry.Value)
	}
}

func (t *CuckooHashTable[V]) ReadBinary(r *serialization.BinaryReader) error {
	capacity := r.U64()
	maxLoad := r.F64()
	count := r.U64()
	if r.Err() != nil {
		return r.Err()
	}
	if capacity == 0 || capacity > 10_000_000 || count > 100_000_000 {
		return ErrInvalidData
	}
	restored, err := NewCuckooHashTableWithLoad[V](int(capacity), maxLoad)
	if err != nil {
		return err
	}
	for i := uint64(0); i < count; i++ {
		key := r.String()
		value, err := readValue[V](r)
		if err != nil {
			return err
		}
		restored.Set(key, value)
	}
	*t = *restored
	return nil
}

var _ Container = (*ChainedHashTable[string])(nil)
var _ BinarySerializable = (*ChainedHashTable[string])(nil)
var _ Container = (*CuckooHashTable[string])(nil)
var _ BinarySerializable = (*CuckooHashTable[string])(nil)
