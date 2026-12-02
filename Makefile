.PHONY: all build test coverage lint bench clean

all: build

build:
	./scripts/build.sh
	go build -o build/go-dbms ./task3/go

test:
	./scripts/test.sh
	go test ./...

coverage:
	./scripts/coverage.sh
	$(MAKE) -C task2/go coverage

lint:
	./scripts/lint.sh
	$(MAKE) -C task2/go lint

bench:
	./scripts/bench.sh
	$(MAKE) -C task2/go bench

clean:
	rm -rf build build-coverage task2/cpp/coverage_report task2/go/coverage.out task2/go/coverage.html
