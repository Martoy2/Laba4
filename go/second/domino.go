package second

import (
	"fmt"
	"math/rand"
	"sync"
)

type Domino struct {
	Left  int
	Right int
}

func (d Domino) String() string {
	return fmt.Sprintf("[%d|%d]", d.Left, d.Right)
}

func FullSet(maxValue int) []Domino {
	var set []Domino
	for a := 0; a <= maxValue; a++ {
		for b := a; b <= maxValue; b++ {
			set = append(set, Domino{a, b})
		}
	}
	return set
}

func RandomDominoes(size, maxValue, exclude int, seed int64) []Domino {
	rng := rand.New(rand.NewSource(seed))
	pool := FullSet(maxValue)
	rng.Shuffle(len(pool), func(i, j int) { pool[i], pool[j] = pool[j], pool[i] })
	pool = pool[:len(pool)-exclude]

	data := make([]Domino, size)
	for i := range data {
		d := pool[rng.Intn(len(pool))]
		if rng.Intn(2) == 1 {
			d.Left, d.Right = d.Right, d.Left
		}
		data[i] = d
	}
	return data
}

func markSeen(data []Domino, maxValue int, seen []bool) {
	for _, d := range data {
		lo, hi := min(d.Left, d.Right), max(d.Left, d.Right)
		seen[lo*(maxValue+1)+hi] = true
	}
}

func collectMissing(seen []bool, maxValue int) []Domino {
	var missing []Domino
	for a := 0; a <= maxValue; a++ {
		for b := a; b <= maxValue; b++ {
			if !seen[a*(maxValue+1)+b] {
				missing = append(missing, Domino{a, b})
			}
		}
	}
	return missing
}

func FindMissing(data []Domino, maxValue int) []Domino {
	seen := make([]bool, (maxValue+1)*(maxValue+1))
	markSeen(data, maxValue, seen)
	return collectMissing(seen, maxValue)
}

func FindMissingParallel(data []Domino, maxValue, threads int) []Domino {
	threads = max(threads, 1)
	chunk := (len(data) + threads - 1) / threads
	size := (maxValue + 1) * (maxValue + 1)
	local := make([][]bool, threads)

	var wg sync.WaitGroup
	for t := 0; t < threads; t++ {
		from := min(t*chunk, len(data))
		to := min(from+chunk, len(data))
		local[t] = make([]bool, size)
		wg.Add(1)
		go func(t int) {
			defer wg.Done()
			markSeen(data[from:to], maxValue, local[t])
		}(t)
	}
	wg.Wait()

	seen := make([]bool, size)
	for _, table := range local {
		for i, v := range table {
			seen[i] = seen[i] || v
		}
	}
	return collectMissing(seen, maxValue)
}
