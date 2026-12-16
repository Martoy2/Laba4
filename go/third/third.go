package third

import (
	"bufio"
	"fmt"
	"io"
	"math/rand"
	"os"
	"sync"
	"time"
)

func readVector(in io.Reader, size int) ([]int, bool) {
	v := make([]int, size)
	for i := range v {
		if _, err := fmt.Fscan(in, &v[i]); err != nil {
			return nil, false
		}
	}
	return v, true
}

func readMatrix(in io.Reader, rows, cols int) ([][]int, bool) {
	m := make([][]int, rows)
	for i := range m {
		row, ok := readVector(in, cols)
		if !ok {
			return nil, false
		}
		m[i] = row
	}
	return m, true
}

func safetyString(b *Banker) string {
	safe, order := b.IsSafe()
	if !safe {
		return "UNSAFE"
	}
	s := "SAFE, sequence:"
	for _, p := range order {
		s += fmt.Sprintf(" P%d", p)
	}
	return s
}

func processThread(b *Banker, p int, seed int64, log io.Writer) error {
	rng := rand.New(rand.NewSource(seed))
	pause := func() { time.Sleep(time.Duration(1+rng.Intn(5)) * time.Millisecond) }
	for {
		need, err := b.Need(p)
		if err != nil {
			return err
		}
		part := make([]int, len(need))
		any, empty := false, true
		for j, n := range need {
			part[j] = rng.Intn(n + 1)
			any = any || n > 0
			empty = empty && part[j] == 0
		}
		if !any {
			break
		}
		if empty {
			part = need
		}
		if err := b.RequestBlocking(p, part, log); err != nil {
			return err
		}
		pause()
	}
	pause()
	return b.Release(p, log)
}

func simulate(b *Banker) {
	fmt.Println("simulation:")
	var wg sync.WaitGroup
	for p := 0; p < b.Processes(); p++ {
		wg.Add(1)
		go func(p int) {
			defer wg.Done()
			if err := processThread(b, p, time.Now().UnixNano()+int64(p), os.Stdout); err != nil {
				fmt.Fprintln(os.Stderr, "error:", err)
			}
		}(p)
	}
	wg.Wait()
	fmt.Println("all processes finished, available:", vecString(b.Available()))
}

func Run(args []string) int {
	in := bufio.NewReader(os.Stdin)
	var n, m int
	if _, err := fmt.Fscan(in, &n, &m); err != nil || n <= 0 || m <= 0 {
		fmt.Fprintln(os.Stderr, "error: expected <n> <m>, available, max and allocation matrices")
		return 1
	}
	available, ok1 := readVector(in, m)
	maximum, ok2 := readMatrix(in, n, m)
	allocation, ok3 := readMatrix(in, n, m)
	if !ok1 || !ok2 || !ok3 {
		fmt.Fprintln(os.Stderr, "error: expected <n> <m>, available, max and allocation matrices")
		return 1
	}

	b, err := NewBanker(available, maximum, allocation)
	if err != nil {
		fmt.Fprintln(os.Stderr, "error:", err)
		return 1
	}
	fmt.Println("need:")
	for p := 0; p < n; p++ {
		need, _ := b.Need(p)
		fmt.Printf("P%d: %s\n", p, vecString(need))
	}
	fmt.Println("state:", safetyString(b))

	for {
		var command string
		if _, err := fmt.Fscan(in, &command); err != nil {
			break
		}
		if command != "REQUEST" {
			fmt.Fprintln(os.Stderr, "error: unknown query:", command)
			return 1
		}
		var p int
		_, err := fmt.Fscan(in, &p)
		req, ok := readVector(in, m)
		if err != nil || !ok {
			fmt.Fprintf(os.Stderr, "error: REQUEST needs process and %d numbers\n", m)
			return 1
		}
		status, err := b.Request(p, req)
		if err != nil {
			fmt.Fprintln(os.Stderr, "error:", err)
			return 1
		}
		fmt.Printf("REQUEST P%d: %s -> %s", p, vecString(req), status)
		if status == Granted {
			fmt.Print(", state: ", safetyString(b))
		}
		fmt.Println()
	}

	if len(args) > 2 && args[2] == "sim" {
		if safe, _ := b.IsSafe(); !safe {
			fmt.Fprintln(os.Stderr, "error: state is unsafe, simulation could deadlock")
			return 1
		}
		simulate(b)
	}
	return 0
}
