// Package db implements the file-backed database and command language.
package db

import (
	"bytes"
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"sort"
	"strconv"
	"strings"

	ds "lab3/task1/go"
	codec "lab3/task3/go/serialization"
)

const (
	magic   = "LR3DB"
	version = 1
)

// Format selects the on-disk representation.
type Format int

const (
	FormatAuto Format = iota
	FormatBinary
	FormatText
)

func ParseFormat(value string) (Format, error) {
	switch strings.ToLower(value) {
	case "", "auto":
		return FormatAuto, nil
	case "binary", "bin":
		return FormatBinary, nil
	case "text", "json":
		return FormatText, nil
	default:
		return FormatAuto, fmt.Errorf("unknown format %q (expected auto, binary or text)", value)
	}
}

func (f Format) String() string {
	switch f {
	case FormatBinary:
		return "binary"
	case FormatText:
		return "text"
	default:
		return "auto"
	}
}

type container interface {
	ds.Container
	ds.BinarySerializable
	json.Marshaler
	json.Unmarshaler
}

type listContainer interface {
	container
	PushFront(string)
	PushBack(string)
	InsertBefore(string, string) bool
	InsertAfter(string, string) bool
	PopFront() (string, error)
	PopBack() (string, error)
	RemoveBefore(string) (string, error)
	RemoveAfter(string) (string, error)
	RemoveValue(string) (string, error)
	Find(string) (*string, bool)
	Get(int) (string, bool)
	Slice() []string
	SliceReverse() []string
	Reverse()
	StringReverse() string
}

type hashContainer interface {
	container
	Set(string, string)
	Insert(string, string) bool
	Get(string) (string, bool)
	Remove(string) bool
	Contains(string) bool
	BucketCount() int
	LoadFactor() float64
}

type record struct {
	Type      byte
	Name      string
	Container container
}

// Database stores named containers.
type Database struct {
	records map[string]*record
	changed bool
}

func New() *Database {
	return &Database{records: make(map[string]*record)}
}

func (d *Database) ensure() {
	if d.records == nil {
		d.records = make(map[string]*record)
	}
}

func makeContainer(typeChar byte) (container, error) {
	return makeContainerWithCapacity(typeChar, 0)
}

func makeContainerWithCapacity(typeChar byte, capacity int) (container, error) {
	switch typeChar {
	case 'M':
		if capacity <= 0 {
			capacity = 4
		}
		return ds.NewArray[string](capacity), nil
	case 'F':
		return ds.NewSinglyLinkedList[string](), nil
	case 'L':
		return ds.NewDoublyLinkedList[string](), nil
	case 'S':
		return ds.NewStack[string](), nil
	case 'Q':
		return ds.NewQueue[string](), nil
	case 'H':
		if capacity <= 0 {
			capacity = 16
		}
		return ds.NewChainedHashTable[string](capacity), nil
	case 'C':
		if capacity <= 0 {
			capacity = 16
		}
		return ds.NewCuckooHashTable[string](capacity), nil
	case 'T':
		return ds.NewCompleteBinaryTree[string](), nil
	default:
		return nil, fmt.Errorf("unknown container type %q", string(typeChar))
	}
}

func (d *Database) find(name string) *record {
	d.ensure()
	return d.records[name]
}

func (d *Database) create(name string, typeChar byte, capacity int) (container, error) {
	if existing := d.find(name); existing != nil {
		if existing.Type != typeChar {
			return nil, fmt.Errorf("container %q has another type", name)
		}
		return existing.Container, nil
	}
	created, err := makeContainerWithCapacity(typeChar, capacity)
	if err != nil {
		return nil, err
	}
	d.records[name] = &record{Type: typeChar, Name: name, Container: created}
	d.changed = true
	return created, nil
}

func (d *Database) getOrCreate(name string, typeChar byte) (container, error) {
	return d.create(name, typeChar, 0)
}

func (d *Database) getExisting(name string, typeChar byte) (container, error) {
	existing := d.find(name)
	if existing == nil {
		return nil, fmt.Errorf("container %q not found", name)
	}
	if existing.Type != typeChar {
		return nil, fmt.Errorf("container %q has another type", name)
	}
	return existing.Container, nil
}

func parseIndex(token string) (int, error) {
	value, err := strconv.Atoi(token)
	if err != nil || value < 0 {
		return 0, fmt.Errorf("invalid index %q", token)
	}
	return value, nil
}

func parseCapacity(token string, fallback int) (int, error) {
	value, err := strconv.Atoi(token)
	if err != nil || value <= 0 {
		return 0, fmt.Errorf("capacity must be a positive integer")
	}
	if value == 0 {
		return fallback, nil
	}
	return value, nil
}

func need(fields []string, minCount, maxCount int, usage string) error {
	if len(fields) < minCount || (maxCount > 0 && len(fields) > maxCount) {
		return fmt.Errorf("usage: %s", usage)
	}
	return nil
}

func boolText(value bool) string {
	if value {
		return "TRUE"
	}
	return "FALSE"
}

func (d *Database) Execute(query string) (string, error) {
	fields := strings.Fields(query)
	if len(fields) == 0 {
		return "", errors.New("empty query")
	}
	command := strings.ToUpper(fields[0])
	if command == "HELP" {
		return helpText, nil
	}
	if command == "PRINT" {
		if err := need(fields, 2, 2, "PRINT name"); err != nil {
			return "", err
		}
		record := d.find(fields[1])
		if record == nil {
			return "", fmt.Errorf("container %q not found", fields[1])
		}
		return record.Container.String(), nil
	}
	typeChar := command[0]
	if !strings.ContainsRune("MFLSQHCT", rune(typeChar)) {
		return "", fmt.Errorf("unknown command: %s", fields[0])
	}

	switch typeChar {
	case 'M':
		return d.executeArray(fields, command)
	case 'F', 'L':
		return d.executeList(fields, command, typeChar)
	case 'S':
		return d.executeStack(fields, command)
	case 'Q':
		return d.executeQueue(fields, command)
	case 'H', 'C':
		return d.executeHash(fields, command, typeChar)
	case 'T':
		return d.executeTree(fields, command)
	}
	return "", fmt.Errorf("unknown command: %s", fields[0])
}

//nolint:gocyclo // command dispatcher
func (d *Database) executeArray(fields []string, command string) (string, error) {
	if command == "MCREATE" {
		if err := need(fields, 2, 3, "MCREATE name [capacity]"); err != nil {
			return "", err
		}
		capacity := 4
		if len(fields) == 3 {
			parsed, err := parseCapacity(fields[2], 4)
			if err != nil {
				return "", err
			}
			capacity = parsed
		}
		if existing := d.find(fields[1]); existing != nil {
			if existing.Type != 'M' {
				return "", fmt.Errorf("container %q has another type", fields[1])
			}
			return "OK", nil
		}
		if _, err := d.create(fields[1], 'M', capacity); err != nil {
			return "", err
		}
		return "OK", nil
	}

	name := ""
	if len(fields) > 1 {
		name = fields[1]
	}
	switch command {
	case "MPUSH":
		if err := need(fields, 3, 3, "MPUSH name value"); err != nil {
			return "", err
		}
		raw, err := d.getOrCreate(name, 'M')
		if err != nil {
			return "", err
		}
		raw.(*ds.Array[string]).PushBack(fields[2])
		d.changed = true
		return fields[2], nil
	case "MINSERT":
		if err := need(fields, 4, 4, "MINSERT name index value"); err != nil {
			return "", err
		}
		raw, err := d.getOrCreate(name, 'M')
		if err != nil {
			return "", err
		}
		index, err := parseIndex(fields[2])
		if err != nil {
			return "", err
		}
		if !raw.(*ds.Array[string]).InsertAt(index, fields[3]) {
			return "", errors.New("index out of range")
		}
		d.changed = true
		return fields[3], nil
	case "MGET":
		if err := need(fields, 3, 3, "MGET name index"); err != nil {
			return "", err
		}
		raw, err := d.getExisting(name, 'M')
		if err != nil {
			return "", err
		}
		index, err := parseIndex(fields[2])
		if err != nil {
			return "", err
		}
		value, ok := raw.(*ds.Array[string]).GetAt(index)
		if !ok {
			return "", errors.New("index out of range")
		}
		return value, nil
	case "MSET":
		if err := need(fields, 4, 4, "MSET name index value"); err != nil {
			return "", err
		}
		raw, err := d.getExisting(name, 'M')
		if err != nil {
			return "", err
		}
		index, err := parseIndex(fields[2])
		if err != nil {
			return "", err
		}
		if !raw.(*ds.Array[string]).SetAt(index, fields[3]) {
			return "", errors.New("index out of range")
		}
		d.changed = true
		return fields[3], nil
	case "MDEL":
		if err := need(fields, 3, 3, "MDEL name index"); err != nil {
			return "", err
		}
		raw, err := d.getExisting(name, 'M')
		if err != nil {
			return "", err
		}
		index, err := parseIndex(fields[2])
		if err != nil {
			return "", err
		}
		value, ok := raw.(*ds.Array[string]).RemoveAt(index)
		if !ok {
			return "", errors.New("index out of range")
		}
		d.changed = true
		return value, nil
	case "MLEN":
		if err := need(fields, 2, 2, "MLEN name"); err != nil {
			return "", err
		}
		raw, err := d.getExisting(name, 'M')
		if err != nil {
			return "", err
		}
		return strconv.Itoa(raw.Len()), nil
	case "MPRINT":
		if err := need(fields, 2, 2, "MPRINT name"); err != nil {
			return "", err
		}
		raw, err := d.getExisting(name, 'M')
		if err != nil {
			return "", err
		}
		return raw.String(), nil
	default:
		return "", fmt.Errorf("unknown command: %s", fields[0])
	}
}

//nolint:gocyclo // command dispatcher
func (d *Database) executeList(fields []string, command string, typeChar byte) (string, error) {
	prefix := string(typeChar)
	if command == prefix+"CREATE" {
		if err := need(fields, 2, 2, prefix+"CREATE name"); err != nil {
			return "", err
		}
		if _, err := d.create(fields[1], typeChar, 0); err != nil {
			return "", err
		}
		return "OK", nil
	}
	if len(fields) < 2 {
		return "", fmt.Errorf("usage: %s name [arguments]", command)
	}
	name := fields[1]
	get := func(create bool) (listContainer, error) {
		var raw container
		var err error
		if create {
			raw, err = d.getOrCreate(name, typeChar)
		} else {
			raw, err = d.getExisting(name, typeChar)
		}
		if err != nil {
			return nil, err
		}
		list, ok := raw.(listContainer)
		if !ok {
			return nil, errors.New("container is not a list")
		}
		return list, nil
	}

	switch command {
	case prefix + "PUSHHEAD":
		if err := need(fields, 3, 3, command+" name value"); err != nil {
			return "", err
		}
		list, err := get(true)
		if err != nil {
			return "", err
		}
		list.PushFront(fields[2])
		d.changed = true
		return fields[2], nil
	case prefix + "PUSHTAIL":
		if err := need(fields, 3, 3, command+" name value"); err != nil {
			return "", err
		}
		list, err := get(true)
		if err != nil {
			return "", err
		}
		list.PushBack(fields[2])
		d.changed = true
		return fields[2], nil
	case prefix + "PUSHBEFORE", prefix + "PUSHAFTER":
		if err := need(fields, 4, 4, command+" name reference value"); err != nil {
			return "", err
		}
		list, err := get(true)
		if err != nil {
			return "", err
		}
		ok := false
		if command == prefix+"PUSHBEFORE" {
			ok = list.InsertBefore(fields[2], fields[3])
		} else {
			ok = list.InsertAfter(fields[2], fields[3])
		}
		if !ok {
			return "", errors.New("reference value not found")
		}
		d.changed = true
		return fields[3], nil
	case prefix + "DELHEAD", prefix + "DELTAIL":
		if err := need(fields, 2, 2, command+" name"); err != nil {
			return "", err
		}
		list, err := get(false)
		if err != nil {
			return "", err
		}
		var value string
		if command == prefix+"DELHEAD" {
			value, err = list.PopFront()
		} else {
			value, err = list.PopBack()
		}
		if err != nil {
			return "", err
		}
		d.changed = true
		return value, nil
	case prefix + "DELBEFORE", prefix + "DELAFTER":
		if err := need(fields, 3, 3, command+" name reference"); err != nil {
			return "", err
		}
		list, err := get(false)
		if err != nil {
			return "", err
		}
		var value string
		if command == prefix+"DELBEFORE" {
			value, err = list.RemoveBefore(fields[2])
		} else {
			value, err = list.RemoveAfter(fields[2])
		}
		if err != nil {
			return "", err
		}
		d.changed = true
		return value, nil
	case prefix + "DELVAL":
		if err := need(fields, 3, 3, command+" name value"); err != nil {
			return "", err
		}
		list, err := get(false)
		if err != nil {
			return "", err
		}
		value, err := list.RemoveValue(fields[2])
		if err != nil {
			return "", err
		}
		d.changed = true
		return value, nil
	case prefix + "GET":
		if err := need(fields, 3, 3, command+" name index"); err != nil {
			return "", err
		}
		list, err := get(false)
		if err != nil {
			return "", err
		}
		index, err := parseIndex(fields[2])
		if err != nil {
			return "", err
		}
		value, ok := list.Get(index)
		if !ok {
			return "", errors.New("index out of range")
		}
		return value, nil
	case prefix + "FIND":
		if err := need(fields, 3, 3, command+" name value"); err != nil {
			return "", err
		}
		list, err := get(false)
		if err != nil {
			return "", err
		}
		_, found := list.Find(fields[2])
		return boolText(found), nil
	case prefix + "REVERSE":
		if err := need(fields, 2, 2, command+" name"); err != nil {
			return "", err
		}
		list, err := get(false)
		if err != nil {
			return "", err
		}
		list.Reverse()
		d.changed = true
		return "OK", nil
	case prefix + "PRINT":
		if err := need(fields, 2, 2, command+" name"); err != nil {
			return "", err
		}
		list, err := get(false)
		if err != nil {
			return "", err
		}
		return list.String(), nil
	case prefix + "PRINTREV":
		if err := need(fields, 2, 2, command+" name"); err != nil {
			return "", err
		}
		list, err := get(false)
		if err != nil {
			return "", err
		}
		return list.StringReverse(), nil
	default:
		return "", fmt.Errorf("unknown command: %s", fields[0])
	}
}

func (d *Database) executeStack(fields []string, command string) (string, error) {
	if len(fields) < 2 {
		return "", fmt.Errorf("usage: %s name [arguments]", command)
	}
	name := fields[1]
	get := func(create bool) (*ds.Stack[string], error) {
		var raw container
		var err error
		if create {
			raw, err = d.getOrCreate(name, 'S')
		} else {
			raw, err = d.getExisting(name, 'S')
		}
		if err != nil {
			return nil, err
		}
		return raw.(*ds.Stack[string]), nil
	}
	switch command {
	case "SPUSH":
		if err := need(fields, 3, 3, "SPUSH name value"); err != nil {
			return "", err
		}
		stack, err := get(true)
		if err != nil {
			return "", err
		}
		stack.Push(fields[2])
		d.changed = true
		return fields[2], nil
	case "SPOP":
		if err := need(fields, 2, 2, "SPOP name"); err != nil {
			return "", err
		}
		stack, err := get(false)
		if err != nil {
			return "", err
		}
		value, err := stack.Pop()
		if err != nil {
			return "", err
		}
		d.changed = true
		return value, nil
	case "SPEEK":
		if err := need(fields, 2, 2, "SPEEK name"); err != nil {
			return "", err
		}
		stack, err := get(false)
		if err != nil {
			return "", err
		}
		return stack.Top()
	case "SPRINT":
		if err := need(fields, 2, 2, "SPRINT name"); err != nil {
			return "", err
		}
		stack, err := get(false)
		if err != nil {
			return "", err
		}
		return stack.String(), nil
	default:
		return "", fmt.Errorf("unknown command: %s", fields[0])
	}
}

func (d *Database) executeQueue(fields []string, command string) (string, error) {
	if len(fields) < 2 {
		return "", fmt.Errorf("usage: %s name [arguments]", command)
	}
	name := fields[1]
	get := func(create bool) (*ds.Queue[string], error) {
		var raw container
		var err error
		if create {
			raw, err = d.getOrCreate(name, 'Q')
		} else {
			raw, err = d.getExisting(name, 'Q')
		}
		if err != nil {
			return nil, err
		}
		return raw.(*ds.Queue[string]), nil
	}
	switch command {
	case "QPUSH":
		if err := need(fields, 3, 3, "QPUSH name value"); err != nil {
			return "", err
		}
		queue, err := get(true)
		if err != nil {
			return "", err
		}
		queue.Push(fields[2])
		d.changed = true
		return fields[2], nil
	case "QPOP":
		if err := need(fields, 2, 2, "QPOP name"); err != nil {
			return "", err
		}
		queue, err := get(false)
		if err != nil {
			return "", err
		}
		value, err := queue.Pop()
		if err != nil {
			return "", err
		}
		d.changed = true
		return value, nil
	case "QPEEK":
		if err := need(fields, 2, 2, "QPEEK name"); err != nil {
			return "", err
		}
		queue, err := get(false)
		if err != nil {
			return "", err
		}
		return queue.Front()
	case "QPRINT":
		if err := need(fields, 2, 2, "QPRINT name"); err != nil {
			return "", err
		}
		queue, err := get(false)
		if err != nil {
			return "", err
		}
		return queue.String(), nil
	default:
		return "", fmt.Errorf("unknown command: %s", fields[0])
	}
}

//nolint:gocyclo // command dispatcher
func (d *Database) executeHash(fields []string, command string, typeChar byte) (string, error) {
	prefix := string(typeChar)
	if command == prefix+"CREATE" {
		if err := need(fields, 2, 3, command+" name [capacity]"); err != nil {
			return "", err
		}
		capacity := 16
		if len(fields) == 3 {
			parsed, err := parseCapacity(fields[2], 16)
			if err != nil {
				return "", err
			}
			capacity = parsed
		}
		if existing := d.find(fields[1]); existing != nil {
			if existing.Type != typeChar {
				return "", fmt.Errorf("container %q has another type", fields[1])
			}
			return "OK", nil
		}
		if _, err := d.create(fields[1], typeChar, capacity); err != nil {
			return "", err
		}
		return "OK", nil
	}
	if len(fields) < 2 {
		return "", fmt.Errorf("usage: %s name [arguments]", command)
	}
	name := fields[1]
	get := func(create bool) (hashContainer, error) {
		var raw container
		var err error
		if create {
			raw, err = d.getOrCreate(name, typeChar)
		} else {
			raw, err = d.getExisting(name, typeChar)
		}
		if err != nil {
			return nil, err
		}
		table, ok := raw.(hashContainer)
		if !ok {
			return nil, errors.New("container is not a hash table")
		}
		return table, nil
	}
	switch command {
	case prefix + "SET":
		if err := need(fields, 4, 4, command+" name key value"); err != nil {
			return "", err
		}
		table, err := get(true)
		if err != nil {
			return "", err
		}
		table.Set(fields[2], fields[3])
		d.changed = true
		return fields[3], nil
	case prefix + "GET":
		if err := need(fields, 3, 3, command+" name key"); err != nil {
			return "", err
		}
		table, err := get(false)
		if err != nil {
			return "", err
		}
		value, ok := table.Get(fields[2])
		if !ok {
			return "", errors.New("key not found")
		}
		return value, nil
	case prefix + "DEL":
		if err := need(fields, 3, 3, command+" name key"); err != nil {
			return "", err
		}
		table, err := get(false)
		if err != nil {
			return "", err
		}
		if !table.Remove(fields[2]) {
			return "", errors.New("key not found")
		}
		d.changed = true
		return "TRUE", nil
	case prefix + "CONTAINS":
		if err := need(fields, 3, 3, command+" name key"); err != nil {
			return "", err
		}
		table, err := get(false)
		if err != nil {
			return "", err
		}
		return boolText(table.Contains(fields[2])), nil
	case prefix + "LEN":
		if err := need(fields, 2, 2, command+" name"); err != nil {
			return "", err
		}
		table, err := get(false)
		if err != nil {
			return "", err
		}
		return strconv.Itoa(table.Len()), nil
	case prefix + "PRINT":
		if err := need(fields, 2, 2, command+" name"); err != nil {
			return "", err
		}
		table, err := get(false)
		if err != nil {
			return "", err
		}
		return table.String(), nil
	case prefix + "STAT":
		if err := need(fields, 2, 2, command+" name"); err != nil {
			return "", err
		}
		table, err := get(false)
		if err != nil {
			return "", err
		}
		label := "buckets"
		if typeChar == 'C' {
			label = "capacity"
		}
		return fmt.Sprintf("%s=%d, size=%d, load=%.3f",
			label, table.BucketCount(), table.Len(), table.LoadFactor()), nil
	default:
		return "", fmt.Errorf("unknown command: %s", fields[0])
	}
}

//nolint:gocyclo // command dispatcher
func (d *Database) executeTree(fields []string, command string) (string, error) {
	if len(fields) < 2 {
		return "", fmt.Errorf("usage: %s name [arguments]", command)
	}
	name := fields[1]
	get := func(create bool) (*ds.CompleteBinaryTree[string], error) {
		var raw container
		var err error
		if create {
			raw, err = d.getOrCreate(name, 'T')
		} else {
			raw, err = d.getExisting(name, 'T')
		}
		if err != nil {
			return nil, err
		}
		tree, ok := raw.(*ds.CompleteBinaryTree[string])
		if !ok {
			return nil, errors.New("container is not a tree")
		}
		return tree, nil
	}
	switch command {
	case "TINSERT":
		if err := need(fields, 3, 3, "TINSERT name value"); err != nil {
			return "", err
		}
		tree, err := get(true)
		if err != nil {
			return "", err
		}
		tree.Insert(fields[2])
		d.changed = true
		return fields[2], nil
	case "TBUILD":
		if err := need(fields, 3, 0, "TBUILD name value..."); err != nil {
			return "", err
		}
		tree, err := get(true)
		if err != nil {
			return "", err
		}
		nodes := make([]*string, 0, len(fields)-2)
		for _, token := range fields[2:] {
			if token == "#" {
				nodes = append(nodes, nil)
				continue
			}
			value := token
			nodes = append(nodes, &value)
		}
		tree.BuildFromLevelOrder(nodes)
		d.changed = true
		return "OK", nil
	case "TFIND":
		if err := need(fields, 3, 3, "TFIND name value"); err != nil {
			return "", err
		}
		tree, err := get(false)
		if err != nil {
			return "", err
		}
		return boolText(tree.Search(fields[2])), nil
	case "TGET":
		if err := need(fields, 3, 3, "TGET name index"); err != nil {
			return "", err
		}
		tree, err := get(false)
		if err != nil {
			return "", err
		}
		index, err := parseIndex(fields[2])
		if err != nil {
			return "", err
		}
		value, ok := tree.Get(index)
		if !ok {
			return "", errors.New("index is empty or out of range")
		}
		return value, nil
	case "TISCOMPLETE", "TISFULL":
		if err := need(fields, 2, 2, command+" name"); err != nil {
			return "", err
		}
		tree, err := get(false)
		if err != nil {
			return "", err
		}
		if command == "TISCOMPLETE" {
			return boolText(tree.IsComplete()), nil
		}
		return boolText(tree.IsFull()), nil
	case "TINORDER", "TPREORDER", "TPOSTORDER", "TBFS":
		if err := need(fields, 2, 2, command+" name"); err != nil {
			return "", err
		}
		tree, err := get(false)
		if err != nil {
			return "", err
		}
		var values []string
		switch command {
		case "TINORDER":
			values = tree.Inorder()
		case "TPREORDER":
			values = tree.Preorder()
		case "TPOSTORDER":
			values = tree.Postorder()
		default:
			values = tree.BFS()
		}
		return strings.Join(values, " "), nil
	case "TPRINT":
		if err := need(fields, 2, 2, "TPRINT name"); err != nil {
			return "", err
		}
		tree, err := get(false)
		if err != nil {
			return "", err
		}
		return tree.String(), nil
	default:
		return "", fmt.Errorf("unknown command: %s", fields[0])
	}
}

const helpText = "commands: MCREATE MPUSH MINSERT MGET MSET MDEL MLEN | " +
	"FCREATE FPUSHHEAD FPUSHTAIL FPUSHBEFORE FPUSHAFTER FDELHEAD FDELTAIL " +
	"FDELBEFORE FDELAFTER FDELVAL FGET FFIND FREVERSE | L... | " +
	"SPUSH SPOP SPEEK | QPUSH QPOP QPEEK | " +
	"HCREATE HSET HGET HDEL HCONTAINS HLEN HSTAT | " +
	"CCREATE CSET CGET CDEL CCONTAINS CLEN CSTAT | " +
	"TINSERT TBUILD TFIND TGET TISCOMPLETE TISFULL TINORDER TPREORDER " +
	"TPOSTORDER TBFS | PRINT"

func (d *Database) Changed() bool { return d.changed }

func (d *Database) RecordCount() int {
	d.ensure()
	return len(d.records)
}

func (d *Database) Names() []string {
	d.ensure()
	names := make([]string, 0, len(d.records))
	for name := range d.records {
		names = append(names, name)
	}
	sort.Strings(names)
	return names
}

func (d *Database) Clear() {
	d.records = make(map[string]*record)
	d.changed = false
}

func (d *Database) sortedRecords() []*record {
	names := d.Names()
	result := make([]*record, 0, len(names))
	for _, name := range names {
		result = append(result, d.records[name])
	}
	return result
}

func (d *Database) resolveSaveFormat(path string, format Format) Format {
	if format != FormatAuto {
		return format
	}
	switch strings.ToLower(filepath.Ext(path)) {
	case ".bin", ".dat", ".lr3":
		return FormatBinary
	default:
		return FormatText
	}
}

func detectFormat(data []byte) Format {
	if bytes.HasPrefix(data, []byte(magic)) {
		return FormatBinary
	}
	return FormatText
}

func (d *Database) loadBinary(data []byte) error {
	reader := codec.NewBinaryReader(bytes.NewReader(data))
	if got := string(reader.ReadBytes(len(magic))); got != magic {
		return fmt.Errorf("invalid database magic %q", got)
	}
	if got := reader.U32(); got != version {
		return fmt.Errorf("unsupported database version %d", got)
	}
	count := reader.U32()
	if reader.Err() != nil {
		return reader.Err()
	}
	if count > 1_000_000 {
		return errors.New("database has too many records")
	}
	loaded := New()
	for i := uint32(0); i < count; i++ {
		typeChar := reader.U8()
		name := reader.String()
		payloadSize := reader.U32()
		if reader.Err() != nil {
			return reader.Err()
		}
		if payloadSize > 512<<20 {
			return errors.New("record payload is too large")
		}
		payload := reader.ReadBytes(int(payloadSize))
		if reader.Err() != nil {
			return reader.Err()
		}
		created, err := makeContainer(typeChar)
		if err != nil {
			return err
		}
		payloadReader := codec.NewBinaryReader(bytes.NewReader(payload))
		if err := created.ReadBinary(payloadReader); err != nil {
			return err
		}
		if payloadReader.Err() != nil {
			return payloadReader.Err()
		}
		if payloadReader.Read() != int64(payloadSize) {
			return errors.New("trailing bytes in record payload")
		}
		loaded.records[name] = &record{Type: typeChar, Name: name, Container: created}
	}
	if reader.Err() != nil {
		return reader.Err()
	}
	loaded.changed = false
	d.records = loaded.records
	d.changed = false
	return nil
}

type textRecord struct {
	Type string          `json:"type"`
	Name string          `json:"name"`
	Data json.RawMessage `json:"data"`
}

type textDatabase struct {
	Format  string       `json:"format"`
	Version int          `json:"version"`
	Records []textRecord `json:"records"`
}

func (d *Database) loadText(data []byte) error {
	var payload textDatabase
	if err := codec.UnmarshalJSON(data, &payload); err != nil {
		return err
	}
	if payload.Format != "lr3-db" || payload.Version != version {
		return fmt.Errorf("unsupported text database header")
	}
	loaded := New()
	for _, item := range payload.Records {
		if len(item.Type) != 1 {
			return fmt.Errorf("invalid record type %q", item.Type)
		}
		created, err := makeContainer(item.Type[0])
		if err != nil {
			return err
		}
		if err := json.Unmarshal(item.Data, created); err != nil {
			return err
		}
		loaded.records[item.Name] = &record{
			Type:      item.Type[0],
			Name:      item.Name,
			Container: created,
		}
	}
	loaded.changed = false
	d.records = loaded.records
	d.changed = false
	return nil
}

func (d *Database) Load(path string, format Format) error {
	data, err := os.ReadFile(path)
	if err != nil {
		if errors.Is(err, os.ErrNotExist) {
			d.Clear()
			return nil
		}
		return err
	}
	if len(data) == 0 {
		d.Clear()
		return nil
	}
	if format == FormatAuto {
		format = detectFormat(data)
	}
	if format == FormatBinary {
		return d.loadBinary(data)
	}
	return d.loadText(data)
}

func (d *Database) saveBinary() ([]byte, error) {
	var buffer bytes.Buffer
	writer := codec.NewBinaryWriter(&buffer)
	writer.WriteBytes([]byte(magic))
	writer.WriteU32(version)
	records := d.sortedRecords()
	writer.WriteU32(uint32(len(records)))
	for _, item := range records {
		writer.WriteU8(item.Type)
		writer.WriteString(item.Name)
		var payload bytes.Buffer
		payloadWriter := codec.NewBinaryWriter(&payload)
		item.Container.WriteBinary(payloadWriter)
		if payloadWriter.Err() != nil {
			return nil, payloadWriter.Err()
		}
		writer.WriteU32(uint32(payload.Len()))
		writer.WriteBytes(payload.Bytes())
	}
	if writer.Err() != nil {
		return nil, writer.Err()
	}
	return buffer.Bytes(), nil
}

func (d *Database) saveText() ([]byte, error) {
	payload := textDatabase{
		Format:  "lr3-db",
		Version: version,
		Records: make([]textRecord, 0, len(d.records)),
	}
	for _, item := range d.sortedRecords() {
		data, err := json.Marshal(item.Container)
		if err != nil {
			return nil, err
		}
		payload.Records = append(payload.Records, textRecord{
			Type: string(item.Type),
			Name: item.Name,
			Data: data,
		})
	}
	return codec.MarshalJSON(payload)
}

func (d *Database) Save(path string, format Format) error {
	format = d.resolveSaveFormat(path, format)
	var (
		data []byte
		err  error
	)
	if format == FormatBinary {
		data, err = d.saveBinary()
	} else {
		data, err = d.saveText()
	}
	if err != nil {
		return err
	}
	if directory := filepath.Dir(path); directory != "." {
		if err := os.MkdirAll(directory, 0o755); err != nil {
			return err
		}
	}
	temporary := path + ".tmp"
	if err := os.WriteFile(temporary, data, 0o644); err != nil {
		return err
	}
	if err := os.Rename(temporary, path); err != nil {
		_ = os.Remove(path)
		if renameErr := os.Rename(temporary, path); renameErr != nil {
			return fmt.Errorf("replace database: %w", renameErr)
		}
	}
	d.changed = false
	return nil
}
