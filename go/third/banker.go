package third

import (
	"errors"
	"fmt"
	"io"
	"strconv"
	"strings"
	"sync"
)

type RequestStatus int

const (
	Granted RequestStatus = iota
	ExceedsNeed
	NoResources
	Unsafe
)

func (s RequestStatus) String() string {
	return [...]string{"GRANTED", "DENIED: exceeds declared maximum", "WAIT: not enough resources",
		"WAIT: state would be unsafe"}[s]
}

type Banker struct {
	mu    sync.Mutex
	cond  *sync.Cond
	avail []int
	max   [][]int
	alloc [][]int
}

func vecString(v []int) string {
	parts := make([]string, len(v))
	for i, x := range v {
		parts[i] = strconv.Itoa(x)
	}
	return strings.Join(parts, " ")
}

func lessOrEqual(a, b []int) bool {
	for i := range a {
		if a[i] > b[i] {
			return false
		}
	}
	return true
}

func NewBanker(available []int, maximum, allocation [][]int) (*Banker, error) {
	if len(maximum) != len(allocation) {
		return nil, errors.New("Banker: max and allocation sizes differ")
	}
	for _, v := range available {
		if v < 0 {
			return nil, errors.New("Banker: negative available")
		}
	}
	for i := range maximum {
		if len(maximum[i]) != len(available) || len(allocation[i]) != len(available) {
			return nil, errors.New("Banker: wrong row size")
		}
		for j := range available {
			if allocation[i][j] < 0 || allocation[i][j] > maximum[i][j] {
				return nil, fmt.Errorf("Banker: P%d allocation exceeds max", i)
			}
		}
	}
	b := &Banker{avail: available, max: maximum, alloc: allocation}
	b.cond = sync.NewCond(&b.mu)
	return b, nil
}

func (b *Banker) Processes() int {
	return len(b.max)
}

func (b *Banker) Available() []int {
	b.mu.Lock()
	defer b.mu.Unlock()
	return append([]int(nil), b.avail...)
}

func (b *Banker) Need(p int) ([]int, error) {
	b.mu.Lock()
	defer b.mu.Unlock()
	if err := b.checkProcess(p); err != nil {
		return nil, err
	}
	return b.needLocked(p), nil
}

func (b *Banker) IsSafe() (bool, []int) {
	b.mu.Lock()
	defer b.mu.Unlock()
	return b.isSafeLocked()
}

func (b *Banker) Request(p int, req []int) (RequestStatus, error) {
	b.mu.Lock()
	defer b.mu.Unlock()
	if err := b.checkProcess(p); err != nil {
		return 0, err
	}
	return b.tryRequest(p, req)
}

func (b *Banker) RequestBlocking(p int, req []int, log io.Writer) error {
	b.mu.Lock()
	defer b.mu.Unlock()
	if err := b.checkProcess(p); err != nil {
		return err
	}
	waiting := false
	for {
		status, err := b.tryRequest(p, req)
		if err != nil {
			return err
		}
		switch status {
		case Granted:
			fmt.Fprintf(log, "P%d gets %s, available: %s\n", p, vecString(req), vecString(b.avail))
			return nil
		case ExceedsNeed:
			return errors.New("Banker: request exceeds need")
		}
		if !waiting {
			fmt.Fprintf(log, "P%d asks %s -> %s\n", p, vecString(req), status)
			waiting = true
		}
		b.cond.Wait()
	}
}

func (b *Banker) Release(p int, log io.Writer) error {
	b.mu.Lock()
	if err := b.checkProcess(p); err != nil {
		b.mu.Unlock()
		return err
	}
	for j := range b.avail {
		b.avail[j] += b.alloc[p][j]
		b.alloc[p][j] = 0
		b.max[p][j] = 0
	}
	fmt.Fprintf(log, "P%d finished, available: %s\n", p, vecString(b.avail))
	b.mu.Unlock()
	b.cond.Broadcast()
	return nil
}

func (b *Banker) needLocked(p int) []int {
	need := make([]int, len(b.avail))
	for j := range need {
		need[j] = b.max[p][j] - b.alloc[p][j]
	}
	return need
}

func (b *Banker) isSafeLocked() (bool, []int) {
	work := append([]int(nil), b.avail...)
	finished := make([]bool, len(b.max))
	var order []int

	for progress := true; progress; {
		progress = false
		for i := range b.max {
			if !finished[i] && lessOrEqual(b.needLocked(i), work) {
				for j := range work {
					work[j] += b.alloc[i][j]
				}
				finished[i] = true
				order = append(order, i)
				progress = true
			}
		}
	}
	return len(order) == len(b.max), order
}

func (b *Banker) tryRequest(p int, req []int) (RequestStatus, error) {
	if len(req) != len(b.avail) {
		return 0, errors.New("Banker: wrong request size")
	}
	for _, v := range req {
		if v < 0 {
			return 0, errors.New("Banker: negative request")
		}
	}
	if !lessOrEqual(req, b.needLocked(p)) {
		return ExceedsNeed, nil
	}
	if !lessOrEqual(req, b.avail) {
		return NoResources, nil
	}

	for j := range b.avail {
		b.avail[j] -= req[j]
		b.alloc[p][j] += req[j]
	}
	if safe, _ := b.isSafeLocked(); safe {
		return Granted, nil
	}
	for j := range b.avail {
		b.avail[j] += req[j]
		b.alloc[p][j] -= req[j]
	}
	return Unsafe, nil
}

func (b *Banker) checkProcess(p int) error {
	if p < 0 || p >= len(b.max) {
		return fmt.Errorf("Banker: no process P%d", p)
	}
	return nil
}
