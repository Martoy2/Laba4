package second

import (
	"bufio"
	"fmt"
	"os"
	"slices"
	"strconv"
	"strings"
	"time"
)

const (
	maxValueLimit = 100
	show          = 20
)

func tilesString(tiles []Domino) string {
	parts := make([]string, len(tiles))
	for i, d := range tiles {
		parts[i] = d.String()
	}
	return strings.Join(parts, " ")
}

func readInput() ([]Domino, int, int, bool) {
	in := bufio.NewReader(os.Stdin)
	var n, threads, maxValue int
	if _, err := fmt.Fscan(in, &n, &threads, &maxValue); err != nil || n < 0 {
		fmt.Fprintln(os.Stderr, "error: expected <size> <threads> <max value>")
		return nil, 0, 0, false
	}
	if maxValue < 0 || maxValue > maxValueLimit {
		fmt.Fprintf(os.Stderr, "error: max value must be in 0..%d\n", maxValueLimit)
		return nil, 0, 0, false
	}
	data := make([]Domino, n)
	for i := range data {
		d := &data[i]
		if _, err := fmt.Fscan(in, &d.Left, &d.Right); err != nil {
			fmt.Fprintf(os.Stderr, "error: expected %d dominoes\n", n)
			return nil, 0, 0, false
		}
		if d.Left < 0 || d.Left > maxValue || d.Right < 0 || d.Right > maxValue {
			fmt.Fprintf(os.Stderr, "error: bad domino %s, values must be in 0..%d\n", d, maxValue)
			return nil, 0, 0, false
		}
	}
	return data, threads, maxValue, true
}

func Run(args []string) int {
	var data []Domino
	threads, maxValue := 0, 6

	if len(args) <= 2 {
		var ok bool
		if data, threads, maxValue, ok = readInput(); !ok {
			return 1
		}
	} else {
		size, _ := strconv.Atoi(args[2])
		threads = 4
		exclude := 3
		if len(args) > 3 {
			threads, _ = strconv.Atoi(args[3])
		}
		if len(args) > 4 {
			maxValue, _ = strconv.Atoi(args[4])
		}
		if len(args) > 5 {
			exclude, _ = strconv.Atoi(args[5])
		}
		tiles := (maxValue + 1) * (maxValue + 2) / 2
		if size <= 0 || maxValue < 0 || maxValue > maxValueLimit || exclude < 0 || exclude >= tiles {
			fmt.Fprintf(os.Stderr, "error: usage: 2 <size > 0> <threads> [max 0..%d] [exclude 0..%d]\n",
				maxValueLimit, tiles-1)
			return 1
		}
		data = RandomDominoes(size, maxValue, exclude, time.Now().UnixNano())
	}
	if threads <= 0 {
		fmt.Fprintln(os.Stderr, "error: threads must be positive")
		return 1
	}

	fmt.Printf("size: %d, threads: %d, values: 0..%d, full set: %d tiles\n",
		len(data), threads, maxValue, len(FullSet(maxValue)))
	if len(data) <= show {
		fmt.Println("data:", tilesString(data))
	}

	begin := time.Now()
	single := FindMissing(data, maxValue)
	singleMs := float64(time.Since(begin).Nanoseconds()) / 1e6

	begin = time.Now()
	parallel := FindMissingParallel(data, maxValue, threads)
	parallelMs := float64(time.Since(begin).Nanoseconds()) / 1e6

	fmt.Printf("single thread: %.3f ms\n", singleMs)
	fmt.Printf("%d threads: %.3f ms (speedup x%.2f)\n", threads, parallelMs, singleMs/parallelMs)

	if !slices.Equal(single, parallel) {
		fmt.Fprintln(os.Stderr, "error: results differ")
		return 1
	}
	if len(single) == 0 {
		fmt.Println("missing tiles: none, the set is complete")
	} else {
		fmt.Printf("missing tiles (%d): %s\n", len(single), tilesString(single))
	}
	return 0
}
