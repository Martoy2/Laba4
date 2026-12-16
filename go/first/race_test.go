package first

import (
	"fmt"
	"testing"
)

func BenchmarkRace(b *testing.B) {
	for _, p := range AllPrimitives {
		for _, threads := range []int{2, 4, 8} {
			b.Run(fmt.Sprintf("%s/%d", p, threads), func(b *testing.B) {
				for i := 0; i < b.N; i++ {
					RunRace(p, threads, 10000, 1)
				}
			})
		}
	}
}
