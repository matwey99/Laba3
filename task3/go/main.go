// Package main implements the dbms command-line client.
package main

import (
	"bufio"
	"fmt"
	"io"
	"os"
	"strings"

	"lab3/task3/go/db"
)

func writef(out io.Writer, format string, args ...any) {
	_, _ = fmt.Fprintf(out, format, args...)
}

func printUsage(out io.Writer, program string) {
	writef(out, "Usage: %s [--file <path>] [--format auto|binary|text] [--query <command>]\n", program)
	writef(out, "  --file    database file (default: data.json)\n")
	writef(out, "  --format  auto, binary or text (default: auto)\n")
	writef(out, "  --query   one command; without it an interactive REPL starts\n")
	writef(out, "  --help    show this help\n")
}

//nolint:gocyclo // CLI dispatcher
func run(args []string, stdin io.Reader, stdout, stderr io.Writer) int {
	path := "data.json"
	format := db.FormatAuto
	query := ""
	hasQuery := false

	for i := 0; i < len(args); i++ {
		argument := args[i]
		switch {
		case argument == "--help" || argument == "-h":
			printUsage(stdout, "dbms")
			return 0
		case argument == "--file" && i+1 < len(args):
			i++
			path = args[i]
		case strings.HasPrefix(argument, "--file="):
			path = strings.TrimPrefix(argument, "--file=")
		case argument == "--format" && i+1 < len(args):
			i++
			parsed, err := db.ParseFormat(args[i])
			if err != nil {
				writef(stderr, "-> ERROR: %v\n", err)
				return 1
			}
			format = parsed
		case strings.HasPrefix(argument, "--format="):
			parsed, err := db.ParseFormat(strings.TrimPrefix(argument, "--format="))
			if err != nil {
				writef(stderr, "-> ERROR: %v\n", err)
				return 1
			}
			format = parsed
		case argument == "--query" && i+1 < len(args):
			i++
			query = args[i]
			hasQuery = true
		case strings.HasPrefix(argument, "--query="):
			query = strings.TrimPrefix(argument, "--query=")
			hasQuery = true
		default:
			writef(stderr, "Unknown argument: %s\n", argument)
			printUsage(stderr, "dbms")
			return 1
		}
	}

	database := db.New()
	if err := database.Load(path, format); err != nil {
		writef(stderr, "-> ERROR: %v\n", err)
		return 1
	}

	if hasQuery {
		result, err := database.Execute(query)
		if err != nil {
			writef(stdout, "-> ERROR: %v\n", err)
			return 1
		}
		writef(stdout, "-> %s\n", result)
		if database.Changed() {
			if err := database.Save(path, format); err != nil {
				writef(stderr, "-> ERROR: %v\n", err)
				return 1
			}
		}
		return 0
	}

	scanner := bufio.NewScanner(stdin)
	for {
		writef(stdout, "> ")
		if !scanner.Scan() {
			break
		}
		line := strings.TrimSpace(scanner.Text())
		if line == "" {
			continue
		}
		upper := strings.ToUpper(line)
		if upper == "EXIT" || upper == "QUIT" {
			break
		}
		result, err := database.Execute(line)
		if err != nil {
			writef(stdout, "-> ERROR: %v\n", err)
			continue
		}
		writef(stdout, "-> %s\n", result)
		if database.Changed() {
			if err := database.Save(path, format); err != nil {
				writef(stderr, "-> ERROR: %v\n", err)
				return 1
			}
		}
	}
	if err := scanner.Err(); err != nil {
		writef(stderr, "-> ERROR: %v\n", err)
		return 1
	}
	return 0
}

func main() {
	os.Exit(run(os.Args[1:], os.Stdin, os.Stdout, os.Stderr))
}
