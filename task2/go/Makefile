ROOT := ../..
BIN := $(ROOT)/build/go-dbms
COVERAGE := coverage.out
BENCH_OUT := report/assets/bench_go.txt

.PHONY: all build test coverage lint bench clean

all: build

build:
	cd $(ROOT) && go build -o build/go-dbms ./task3/go

test:
	cd $(ROOT) && go test ./...

coverage:
	cd $(ROOT) && go test -coverpkg=./... -coverprofile=task2/go/$(COVERAGE) ./...
	cd $(ROOT) && go tool cover -func=task2/go/$(COVERAGE) | tail -n 1
	cd $(ROOT) && go tool cover -html=task2/go/$(COVERAGE) -o task2/go/coverage.html

lint:
	cd $(ROOT) && test -z "$$(gofmt -l $$(find task1 task2 task3 -name '*.go'))" || \
		(echo "gofmt found unformatted files" && exit 1)
	cd $(ROOT) && go vet ./...
	cd $(ROOT) && golangci-lint run ./...

bench:
	cd $(ROOT) && mkdir -p $$(dirname $(BENCH_OUT))
	cd $(ROOT) && go test -run '^$$' -bench=. -benchmem ./task2/go | tee $(BENCH_OUT)

clean:
	rm -f $(BIN) $(COVERAGE) coverage.html
