package main

import (
	"fmt"
	"os"
	"strconv"

	"laba4/first"
	"laba4/second"
	"laba4/third"
)

func main() {
	if len(os.Args) < 2 {
		fmt.Fprintf(os.Stderr, "Usage: %s <task number> [args...]\n", os.Args[0])
		os.Exit(1)
	}

	task, _ := strconv.Atoi(os.Args[1])
	code := 0
	switch task {
	case 1:
		code = first.Run(os.Args)
	case 2:
		code = second.Run(os.Args)
	case 3:
		code = third.Run(os.Args)
	default:
		fmt.Fprintln(os.Stderr, "unknown task:", os.Args[1])
		code = 1
	}
	os.Exit(code)
}
