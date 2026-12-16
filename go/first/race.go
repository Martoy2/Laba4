package first

import (
	"math/rand"
	"sync"
	"sync/atomic"
	"time"
)

type Primitive int

const (
	Mutex Primitive = iota
	Semaphore
	Barrier
	SpinLock
	SpinWait
	Monitor
)

var AllPrimitives = []Primitive{Mutex, Semaphore, Barrier, SpinLock, SpinWait, Monitor}

func (p Primitive) String() string {
	return [...]string{"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"}[p]
}

type RaceResult struct {
	Chars       []byte
	Writers     []int
	FinishOrder []int
	Elapsed     time.Duration
}

func randomChar(rng *rand.Rand) byte {
	return byte(33 + rng.Intn(94))
}

func lockRace(threads, perThread int, seed int64, acquire, release func()) RaceResult {
	total := threads * perThread
	res := RaceResult{
		Chars:       make([]byte, 0, total),
		Writers:     make([]int, 0, total),
		FinishOrder: make([]int, threads),
	}
	var place atomic.Int32
	var ready, done sync.WaitGroup
	ready.Add(threads)
	done.Add(threads)
	start := make(chan struct{})

	begin := time.Now()
	for id := 0; id < threads; id++ {
		go func(id int) {
			defer done.Done()
			rng := rand.New(rand.NewSource(seed + int64(id)))
			ready.Done()
			<-start
			for i := 0; i < perThread; i++ {
				c := randomChar(rng)
				acquire()
				res.Chars = append(res.Chars, c)
				res.Writers = append(res.Writers, id)
				release()
			}
			res.FinishOrder[place.Add(1)-1] = id
		}(id)
	}
	ready.Wait()
	close(start)
	done.Wait()
	res.Elapsed = time.Since(begin)
	return res
}

func barrierRace(threads, perThread int, seed int64) RaceResult {
	total := threads * perThread
	res := RaceResult{
		Chars:       make([]byte, total),
		Writers:     make([]int, total),
		FinishOrder: make([]int, threads),
	}
	var place atomic.Int32
	var done sync.WaitGroup
	done.Add(threads)
	bar := newBarrier(threads)

	begin := time.Now()
	for id := 0; id < threads; id++ {
		go func(id int) {
			defer done.Done()
			rng := rand.New(rand.NewSource(seed + int64(id)))
			for i := 0; i < perThread; i++ {
				pos := i*threads + id
				res.Chars[pos] = randomChar(rng)
				res.Writers[pos] = id
				bar.Wait()
			}
			res.FinishOrder[place.Add(1)-1] = id
		}(id)
	}
	done.Wait()
	res.Elapsed = time.Since(begin)
	return res
}

func RunRace(p Primitive, threads, perThread int, seed int64) RaceResult {
	switch p {
	case Mutex:
		var m sync.Mutex
		return lockRace(threads, perThread, seed, m.Lock, m.Unlock)
	case Semaphore:
		s := newSemaphore(1)
		return lockRace(threads, perThread, seed, s.Acquire, s.Release)
	case Barrier:
		return barrierRace(threads, perThread, seed)
	case SpinLock:
		var s spinLock
		return lockRace(threads, perThread, seed, s.Lock, s.Unlock)
	case SpinWait:
		var s spinWait
		return lockRace(threads, perThread, seed, s.Lock, s.Unlock)
	default:
		m := newMonitor()
		return lockRace(threads, perThread, seed, m.Enter, m.Exit)
	}
}
