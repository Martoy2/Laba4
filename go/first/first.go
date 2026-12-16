package first

import (
	"fmt"
	"os"
	"strconv"
	"strings"
	"time"
)

const (
	show     = 60
	maxNamed = 26
)

func threadName(id int) byte {
	return byte('A' + id)
}

func printRace(r RaceResult) {
	n := min(len(r.Chars), show)
	more := ""
	if len(r.Chars) > n {
		more = "..."
	}
	fmt.Printf("  chars:   %s%s\n", r.Chars[:n], more)
	var sb strings.Builder
	for _, w := range r.Writers[:n] {
		sb.WriteByte(threadName(w))
	}
	fmt.Printf("  threads: %s%s\n", sb.String(), more)
	names := make([]string, len(r.FinishOrder))
	for i, id := range r.FinishOrder {
		names[i] = string(threadName(id))
	}
	fmt.Printf("  finish:  %s\n", strings.Join(names, " "))
}

func Run(args []string) int {
	threads, perThread := 4, 15
	if len(args) > 2 {
		threads, _ = strconv.Atoi(args[2])
	}
	if len(args) > 3 {
		perThread, _ = strconv.Atoi(args[3])
	}
	if threads <= 0 || perThread <= 0 {
		fmt.Fprintln(os.Stderr, "error: expected positive <threads> <chars per thread>")
		return 1
	}

	total := threads * perThread
	fmt.Printf("threads: %d, chars per thread: %d, total: %d\n", threads, perThread, total)
	for _, p := range AllPrimitives {
		r := RunRace(p, threads, perThread, time.Now().UnixNano())
		ms := float64(r.Elapsed.Nanoseconds()) / 1e6
		fmt.Printf("%-10s%10.3f ms%10.3f ns/char\n", p, ms, ms*1e6/float64(total))
		if len(r.Chars) != total {
			fmt.Printf("  error: lost writes, %d of %d\n", len(r.Chars), total)
		}
		if threads <= maxNamed {
			printRace(r)
		}
	}
	return 0
}
