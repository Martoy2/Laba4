package second

import (
	"fmt"
	"testing"
)

var benchData = RandomDominoes(10_000_000, 6, 3, 1)

func BenchmarkDominoSingle(b *testing.B) {
	for i := 0; i < b.N; i++ {
		FindMissing(benchData, 6)
	}
}

func BenchmarkDominoParallel(b *testing.B) {
	for _, threads := range []int{2, 4, 8} {
		b.Run(fmt.Sprint(threads), func(b *testing.B) {
			for i := 0; i < b.N; i++ {
				FindMissingParallel(benchData, 6, threads)
			}
		})
	}
}
