package first

import (
	"runtime"
	"sync"
	"sync/atomic"
)

type spinLock struct {
	busy atomic.Bool
}

func (s *spinLock) Lock() {
	for !s.busy.CompareAndSwap(false, true) {
	}
}

func (s *spinLock) Unlock() {
	s.busy.Store(false)
}

const spinLimit = 100

type spinWait struct {
	busy atomic.Bool
}

func (s *spinWait) Lock() {
	spins := 0
	for !s.busy.CompareAndSwap(false, true) {
		spins++
		if spins > spinLimit {
			runtime.Gosched()
		}
	}
}

func (s *spinWait) Unlock() {
	s.busy.Store(false)
}

type semaphore chan struct{}

func newSemaphore(n int) semaphore {
	return make(semaphore, n)
}

func (s semaphore) Acquire() {
	s <- struct{}{}
}

func (s semaphore) Release() {
	<-s
}

type barrier struct {
	mu         sync.Mutex
	cond       *sync.Cond
	parties    int
	waiting    int
	generation int
}

func newBarrier(parties int) *barrier {
	b := &barrier{parties: parties}
	b.cond = sync.NewCond(&b.mu)
	return b
}

func (b *barrier) Wait() {
	b.mu.Lock()
	defer b.mu.Unlock()
	gen := b.generation
	b.waiting++
	if b.waiting == b.parties {
		b.waiting = 0
		b.generation++
		b.cond.Broadcast()
		return
	}
	for gen == b.generation {
		b.cond.Wait()
	}
}

type monitor struct {
	mu   sync.Mutex
	cond *sync.Cond
	busy bool
}

func newMonitor() *monitor {
	m := &monitor{}
	m.cond = sync.NewCond(&m.mu)
	return m
}

func (m *monitor) Enter() {
	m.mu.Lock()
	for m.busy {
		m.cond.Wait()
	}
	m.busy = true
	m.mu.Unlock()
}

func (m *monitor) Exit() {
	m.mu.Lock()
	m.busy = false
	m.mu.Unlock()
	m.cond.Signal()
}
