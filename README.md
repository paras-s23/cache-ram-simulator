# CSC325 Project 06: Cache and RAM Simulator

This project simulates a simple cache and RAM system for load and store instructions, including hit and miss behavior.

## What it does

- Loads RAM contents from an input file
- Simulates 16 registers, 64 KB of RAM, and an 8-line cache
- Processes `LDR` and `STR` instructions
- Computes tag, index, and offset values from memory addresses
- Handles cache hits and misses
- Performs write-back when a modified cache line is evicted
- Prints final register, cache, and RAM state

## Optional mode

- `-debug`: prints the initial and per-instruction cache state

## Inputs

- `-input <file>`: instruction file
- `-ram <file>`: RAM initialization file

## File

- `proj06.cpp`

## Concepts used

- cache indexing and tags
- write-back caching
- block offsets
- instruction-driven hardware simulation
